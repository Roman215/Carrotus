package io.github.roman215.carrotus;

import android.app.Activity;
import android.app.AlertDialog;
import android.content.ContentResolver;
import android.content.Intent;
import android.database.Cursor;
import android.net.Uri;
import android.provider.DocumentsContract;
import android.provider.DocumentsContract.Document;
import android.util.Log;
import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.util.ArrayList;
import java.util.List;
import java.util.Locale;

/** Copies the folders the program looks for, out of one the player picks, into its own (Kit/FolderCopy.cpp). */
class FolderCopy {
	static final int REQUEST = 7101;
	/** So many folders below the one that was picked are looked through. */
	private static final int DEEPEST = 4;

	private static class Entry {
		String id;
		String name;
		boolean isFolder;
		long size;
	}

	private final Activity activity;
	private File into;
	private final List<String> marks = new ArrayList<>();
	private AlertDialog shown;
	private int files;
	/** How it has ended, until the program has been told; empty while it has not. */
	private volatile String end = "";

	FolderCopy(Activity activity) {
		this.activity = activity;
	}

	/** The folder to copy into, and below it the marks a line each. */
	void ask(String asked) {
		String[] lines = asked.split("\n");
		into = new File(lines[0]);
		marks.clear();
		for (int each = 1; each < lines.length; ++each) {
			marks.add(lines[each]);
		}
		end = "";
		activity.runOnUiThread(() -> {
			Intent picked = new Intent(Intent.ACTION_OPEN_DOCUMENT_TREE);
			picked.putExtra(DocumentsContract.EXTRA_INITIAL_URI, DocumentsContract.buildDocumentUri("com.android.externalstorage.documents", "primary:Download"));
			try {
				activity.startActivityForResult(picked, REQUEST);
			} catch (RuntimeException noDialog) {
				Log.w("Carrotus", "No dialog for a folder", noDialog);
				end = "failed";
			}
		});
	}

	String takeEnd() {
		String told = end;
		end = "";
		return told;
	}

	/** What the dialog has answered. */
	void answer(int result, Intent data) {
		Uri picked = result == Activity.RESULT_OK && data != null ? data.getData() : null;
		if (picked == null) {
			end = "given up";
			return;
		}
		files = 0;
		shown = new AlertDialog.Builder(activity, android.R.style.Theme_DeviceDefault_Dialog_Alert)
			.setTitle("Carrotus")
			.setMessage("Looking for your games...")
			.setCancelable(false)
			.show();
		new Thread(() -> {
			String how;
			try {
				how = lookIn(picked, DocumentsContract.getTreeDocumentId(picked), "", 0) ? "copied" : "nothing";
			} catch (IOException | RuntimeException problem) {
				Log.w("Carrotus", "Not all could be copied", problem);
				how = "failed";
			}
			String told = how;
			activity.runOnUiThread(() -> {
				shown.dismiss();
				end = told;
			});
		}, "FolderCopy").start();
	}

	private boolean lookIn(Uri tree, String folder, String name, int depth) throws IOException {
		List<Entry> entries = entriesOf(tree, folder);
		for (Entry entry : entries) {
			if (!entry.isFolder && marks.contains(entry.name.toLowerCase(Locale.ROOT))) {
				// What was picked itself is named by the system's own number for it.
				String[] path = folder.split("[:/]");
				copy(tree, entries, new File(into, name.isEmpty() ? path[path.length - 1] : name));
				return true;
			}
		}
		boolean found = false;
		for (Entry entry : entries) {
			found |= entry.isFolder && depth < DEEPEST && lookIn(tree, entry.id, entry.name, depth + 1);
		}
		return found;
	}

	private void copy(Uri tree, List<Entry> entries, File target) throws IOException {
		if (!target.isDirectory() && !target.mkdirs()) {
			throw new IOException("No folder " + target);
		}
		byte[] piece = new byte[1 << 18];
		for (Entry entry : entries) {
			File copied = new File(target, entry.name);
			if (entry.isFolder) {
				copy(tree, entriesOf(tree, entry.id), copied);
				continue;
			}
			if (copied.length() != entry.size || entry.size == 0) {
				// Whole under its name, or not at all.
				File part = new File(target, entry.name + ".part");
				try (InputStream in = activity.getContentResolver().openInputStream(DocumentsContract.buildDocumentUriUsingTree(tree, entry.id));
					FileOutputStream out = new FileOutputStream(part)) {
					if (in == null) {
						throw new IOException("Nothing in " + entry.name);
					}
					for (int read; 0 <= (read = in.read(piece)); ) {
						out.write(piece, 0, read);
					}
				}
				if (!part.renameTo(copied)) {
					throw new IOException("No file " + copied);
				}
			}
			if (++files % 10 == 0) {
				String told = "Copying your games: " + files + " files...";
				activity.runOnUiThread(() -> shown.setMessage(told));
			}
		}
	}

	private List<Entry> entriesOf(Uri tree, String folder) {
		ContentResolver resolver = activity.getContentResolver();
		String[] asked = {Document.COLUMN_DOCUMENT_ID, Document.COLUMN_DISPLAY_NAME, Document.COLUMN_MIME_TYPE, Document.COLUMN_SIZE};
		List<Entry> entries = new ArrayList<>();
		try (Cursor found = resolver.query(DocumentsContract.buildChildDocumentsUriUsingTree(tree, folder), asked, null, null, null)) {
			while (found != null && found.moveToNext()) {
				Entry entry = new Entry();
				entry.id = found.getString(0);
				entry.name = found.getString(1);
				entry.isFolder = Document.MIME_TYPE_DIR.equals(found.getString(2));
				entry.size = found.getLong(3);
				entries.add(entry);
			}
		}
		return entries;
	}
}
