"""Builds a release of the game and drafts it on GitHub.

    python Scripts/release.py 0.9.0                      # every platform's package, their files, a draft release
    python Scripts/release.py 0.9.0 --archives-only      # the files alone, to look at before drafting
    python Scripts/release.py 0.9.0 --platforms Windows  # one platform
    python Scripts/release.py 0.9.0-test1 --archives-only  # a build for testers, before 0.9.0

The release is built from HEAD, which must be clean, already pushed to GitHub (the draft points at it) and carry the
version in Config/DefaultGame.ini's ProjectVersion. Each platform's package is built, run and archived by its own script,
package.py, package_sdl.py or package_android.py; its files are then named by the version and the system in out/releases:
Carrotus-<version>-Windows-x64.zip for the version on Unreal, -Windows-SDL.zip, -Linux-SDL.zip and -Android.apk for the one on
SDL, each with ...-symbols.zip beside it, which stays with whoever builds releases (it turns a player's crash report into source
lines). Launchers that install releases from GitHub pick a player's file by those words: only the one they are to take first
names the processor. The notes go beside them as Carrotus-<version>-notes.md.

Carrotus-<version>-macOS-SDL.zip is the app GitHub's Macs built from the same commit: start that with "gh workflow run apple.yml"
once the commit is pushed, and run this when it has finished.

A test build's files are named by its version and come without notes; it is never drafted. It tells its players of the
release it was made for once that is out.

Without --archives-only a draft release is made with the GitHub CLI (gh, logged in), the players' files attached and
the notes as its text, and the commit is tagged v<version> here. Nothing is published: the draft waits on the
release page to be read, edited and published by hand, which creates the tag on GitHub. GitHub attaches the tag's
source code to the release by itself.
"""

import argparse
import json
import re
import subprocess
import sys
import tempfile
from pathlib import Path

REPO = Path(__file__).resolve().parent.parent
RELEASES = REPO / "out" / "releases"
PLATFORMS = ["Windows", "Windows-SDL", "Linux-SDL", "Android", "macOS-SDL"]
# What players download for each platform: a zip of the package, but Android's APK, which installs as it is.
PLAYERS_FILE = {"Android": ".apk"}
# Each platform's name in the release's files: its system and processor, as launchers pick a player's file by them.
RELEASE_NAME = {"Windows": "Windows-x64"}
# The workflow that builds the macOS app, what it uploads, and the app's file in that.
APPLE_WORKFLOW = "apple.yml"
APPLE_ARTIFACT = "carrotus-sdl-macos"
MACOS_FILE = "Carrotus-SDL-macOS.zip"
VERSION = re.compile(r"\d+\.\d+\.\d+(-test\d+)?")
PROJECT_VERSION = re.compile(r"^ProjectVersion=(.*)$", re.MULTILINE)

NOTES = """\
Carrotus {version} is a remaster of Epic MegaGames' *Jazz Jackrabbit* (1994) and *Jazz Jackrabbit 2* (1998), rebuilt in Unreal Engine 5
as one program. You need your own copy of at least one of the games; GOG sells both. No game data is included.

This is the first release.

## What Carrotus adds

- **Any screen up to 32:9**, with more of each level on a wide screen and smooth motion at any refresh rate.
- **Each game's heroes in the other:** *Jazz Jackrabbit* with Spaz, Lori or the Jazz of the second game, and *Jazz Jackrabbit 2* with the
  Jazz of the first.
- **Both games in either one's menus.** Each can have the other's camera and HUD, and once you've beaten both, the other's way of moving
  and weapons too.
- **Two to four players** on one screen, in *Jazz Jackrabbit* too.
- **Saves that go on exactly where you were** in *Jazz Jackrabbit*, 99 places to save in each game, and a stage select.
- **Helpers** that point to the enemies and items left in a level, and to its exit.
- **Auto fire**, dropping through platforms, unlimited time and another try at lost bonus stages in *Jazz Jackrabbit*.
- **Fixes for many of the original games' glitches.** You can pick which ones to use.
- **The original picture**, pixel by pixel, or smoothed art, a glow and light around shots and the look of a CRT monitor.
- **Controllers** from Xbox, PlayStation and Nintendo Switch and the keyboard, all of which you can remap, and controls on the screen on
  Android.
- **Mods:** your own pictures, sounds, songs and texts, characters of your own, and an episode editor that can put the enemies and things
  of either game into the other's levels.

## Which games work

One of these is enough:

- ***Jazz Jackrabbit* and *Holiday Hare 1995*:** version 1.3, as in GOG's *Jazz Jackrabbit Collection*.
- ***Jazz Jackrabbit 2: The Secret Files*:** version 1.24, as in GOG's *Jazz Jackrabbit 2 Collection*.
- ***Jazz Jackrabbit 2: The Christmas Chronicles*:** version 1.24x, as in GOG's *The Christmas Chronicles*.

## Playing

| Your system | Download |
|---|---|
| Windows 10 or 11 | `Carrotus-{version}-Windows-x64.zip` |
| Linux, Steam Deck | `Carrotus-{version}-Linux-SDL.zip` |
| Mac with macOS 13.3 or later | `Carrotus-{version}-macOS-SDL.zip` |
| Android 10 or later | `Carrotus-{version}-Android.apk` |

If the Windows one doesn't run well on your computer, try `Carrotus-{version}-Windows-SDL.zip`. It's a much smaller version of the same
program that doesn't use Unreal Engine.

1. Unzip it wherever you like.
2. On Windows, games installed by GOG are found by themselves. Put any other copy, with all of its files, in the `Games` folder, or press
   **Choose a folder** when Carrotus starts.
3. Run `Carrotus.exe`, or `CarrotusSdl` in the other versions.

On a Mac, macOS blocks the app the first time: try to open it, then click **Open Anyway** under **System Settings → Privacy & Security**.
On Android, copy your game's folder to the device, install the APK and pick the folder when Carrotus asks. The
[README](https://github.com/Roman215/Carrotus#readme) covers controls, saves, mods and everything else.

## What to expect

All four games can be played from start to ending, and automated tests compare how every level plays with the original programs. Still,
few people have played Carrotus so far, which is why this is {version} and not 1.0:

- **Windows:** the version that has been played the most.
- **Android:** I've tried it on a Galaxy S23 Ultra, where it keeps 120 frames a second.
- **Linux:** it has only run inside Windows' own Linux, not on a real Linux computer or a Steam Deck.
- **Mac:** I don't have one. It has only started on one of GitHub's Macs, without a game.

If something goes wrong, please open a [bug report](https://github.com/Roman215/Carrotus/issues/new?template=bug_report.md) or tell me on
[Discord](https://discord.gg/R33dND9Wxs). The README explains
[which files to attach](https://github.com/Roman215/Carrotus#reporting-a-problem). If you've tried Carrotus on Linux, a Steam Deck or a
Mac, I'd like to hear how it went, even if everything worked.

Carrotus is not affiliated with or endorsed by Epic Games.

## Support

If you'd like to help support Carrotus or my future ports, you can do so through
[GitHub Sponsors](https://github.com/sponsors/Roman215) or [Ko-fi](https://ko-fi.com/roman215).
"""


def unwrapped(text):
    """Text with each paragraph, list item and table row on one line: GitHub shows a release's notes with every line break kept."""
    lines = []
    for line in text.splitlines():
        joins = lines and lines[-1].strip() and line.strip() and not line.startswith("#") and not lines[-1].startswith("#")
        if joins and not re.match(r"(\d+\.|[-*]) |\|", line):
            lines[-1] += " " + line.strip()
        else:
            lines.append(line)
    return "\n".join(lines) + "\n"


def git(*arguments):
    return subprocess.run(["git", "-C", str(REPO), *arguments], capture_output=True, text=True, check=True).stdout.strip()


def refuse(message):
    sys.exit(f"release: {message}")


def check_source(version):
    """Refuses unless HEAD is clean, carries the version and has no release tag yet."""
    if git("status", "--porcelain"):
        refuse("the working tree has changes: commit them first")
    ini = (REPO / "Config" / "DefaultGame.ini").read_text(encoding="utf-8")
    found = PROJECT_VERSION.search(ini)
    if found is None or found.group(1).strip() != version:
        refuse(f"Config/DefaultGame.ini's ProjectVersion is {found.group(1).strip() if found else 'missing'}, not {version}")
    if subprocess.run(["git", "-C", str(REPO), "rev-parse", "-q", "--verify", f"refs/tags/v{version}"],
                      capture_output=True).returncode == 0:
        refuse(f"v{version} is tagged already")


def check_pushed(commit):
    """Refuses unless gh is logged in and GitHub has the commit the draft will point at."""
    try:
        found = subprocess.run(["gh", "api", f"repos/{{owner}}/{{repo}}/commits/{commit}", "--silent"], cwd=REPO,
                               capture_output=True, text=True)
    except FileNotFoundError:
        refuse("the GitHub CLI (gh) is not installed")
    if found.returncode != 0:
        refuse(f"GitHub does not have {commit[:7]} (push it first; is gh logged in?): {found.stderr.strip()}")


def build(platform, commit):
    """The platform's package of commit built, run and archived by its script; the archives' paths."""
    if platform == "macOS-SDL":
        return macos_app(commit)
    print(f"release: building the package for {platform}")
    system, _, sdl = platform.partition("-")
    on_sdl = sdl or platform == "Android"
    script = ["package_android.py"] if platform == "Android" else ["package_sdl.py", "--platform", system] if sdl else ["package.py", "Shipping"]
    status = subprocess.run([sys.executable, str(REPO / "Scripts" / script[0]), *script[1:], "--archive", "--revision", commit]).returncode
    if status != 0:
        refuse(f"the {platform} package failed (exit status {status}): see {script[0]}'s output above")
    folder = REPO / "out" / "builds" / ("Sdl" if on_sdl else "Shipping") / system
    revision = (folder / "Revision.txt").read_text(encoding="utf-8").strip()
    if revision != git("rev-parse", "--short", commit):
        refuse(f"the {platform} package is of {revision}, not of {commit[:7]}")
    name = f"Carrotus-{revision}-SDL-{system}" if sdl else f"Carrotus-{revision}-{system}"
    return RELEASES / f"{name}{players_file(platform)}", RELEASES / f"{name}-symbols.zip"


def macos_app(commit):
    """The macOS app GitHub built from commit, fetched into RELEASES; its path, and one for the symbols it has none of."""
    runs = json.loads(subprocess.run(["gh", "run", "list", "--workflow", APPLE_WORKFLOW, "--commit", commit, "--status", "success",
                                      "--json", "databaseId"], cwd=REPO, capture_output=True, text=True, check=True).stdout)
    if not runs:
        refuse(f"GitHub has built no macOS app of {commit[:7]}: run it with \"gh workflow run {APPLE_WORKFLOW}\" and wait for its end")
    RELEASES.mkdir(parents=True, exist_ok=True)
    fetched = RELEASES / f"Carrotus-{commit[:7]}-SDL-macOS.zip"
    with tempfile.TemporaryDirectory(dir=RELEASES) as folder:
        subprocess.run(["gh", "run", "download", str(runs[0]["databaseId"]), "--name", APPLE_ARTIFACT, "--dir", folder], cwd=REPO, check=True)
        (Path(folder) / MACOS_FILE).replace(fetched)
    return fetched, fetched.with_name(f"{fetched.stem}-symbols.zip")


def release_name(platform):
    return RELEASE_NAME.get(platform, platform)


def players_file(platform):
    return PLAYERS_FILE.get(platform, ".zip")


def main():
    sys.stdout.reconfigure(line_buffering=True)
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("version", help="the release's version, as ProjectVersion has it (0.8.0)")
    parser.add_argument("--platforms", nargs="+", default=PLATFORMS, choices=PLATFORMS, help="the platforms to release (default: all)")
    parser.add_argument("--archives-only", action="store_true", help="write the players' files and the notes, but tag and draft nothing")
    args = parser.parse_args()
    if not VERSION.fullmatch(args.version):
        parser.error(f"a version is three numbers, as 0.8.0, and -test1 after them for a test build: not {args.version}")
    if "-test" in args.version and not args.archives_only:
        parser.error("a test build is not drafted on GitHub: add --archives-only")

    check_source(args.version)
    commit = git("rev-parse", "HEAD")
    if not args.archives_only or "macOS-SDL" in args.platforms:
        check_pushed(commit)

    players = []
    for platform in args.platforms:
        archive, symbols = build(platform, commit)
        named = RELEASES / f"Carrotus-{args.version}-{release_name(platform)}{players_file(platform)}"
        archive.replace(named)
        if symbols.is_file():
            symbols.replace(RELEASES / f"Carrotus-{args.version}-{release_name(platform)}-symbols.zip")
        players.append(named)
        print(f"release: {named.relative_to(REPO)}")
    if "-test" in args.version:
        return 0
    notes = RELEASES / f"Carrotus-{args.version}-notes.md"
    notes.write_text(unwrapped(NOTES.format(version=args.version)), encoding="utf-8")
    print(f"release: {notes.relative_to(REPO)}")
    if args.archives_only:
        return 0

    drafted = subprocess.run(["gh", "release", "create", f"v{args.version}", *map(str, players), "--draft", "--target", commit,
                              "--title", f"Carrotus {args.version}", "--notes-file", str(notes)], cwd=REPO)
    if drafted.returncode != 0:
        refuse(f"gh could not make the draft (exit status {drafted.returncode})")
    git("tag", f"v{args.version}", commit)
    print(f"release: drafted v{args.version}: read it on the release page, then publish it there")
    return 0


if __name__ == "__main__":
    sys.exit(main())
