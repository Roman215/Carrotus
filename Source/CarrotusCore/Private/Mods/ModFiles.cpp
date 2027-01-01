#include "Mods/ModFiles.h"

#include "Foundation/AtOnce.h"
#include "Foundation/PathText.h"
#include "Foundation/WholeFiles.h"
#include "Mods/GamePicture.h"

#include <algorithm>

namespace Carrotus::Mods
{
	namespace
	{
		/** Beside the player's own files, what was put out of the game: never read. */
		constexpr std::string_view PutOut = "original";
		constexpr std::string_view OnlyChanges = ".changes";

		/** With `/` between its parts on every system. */
		std::string TextOf(const std::filesystem::path& Path)
		{
			const std::u8string Text = Path.generic_u8string();
			return std::string(Text.begin(), Text.end());
		}

		std::string Small(std::string_view Text)
		{
			std::string Out(Text);
			std::ranges::transform(Out, Out.begin(), [](char Letter) { return Letter >= 'A' && Letter <= 'Z' ? static_cast<char>(Letter - 'A' + 'a') : Letter; });
			return Out;
		}

		bool IsDigit(char Letter) { return Letter >= '0' && Letter <= '9'; }

		std::string KeyOfPart(std::string_view Part)
		{
			const auto End = std::ranges::find_if_not(Part, IsDigit);
			if (End == Part.begin() || (End != Part.end() && *End != '-' && *End != ' '))
			{
				return Small(Part);
			}
			const std::string_view Number(Part.begin(), End);
			const std::size_t First = Number.find_first_not_of('0');
			return std::string(First == std::string_view::npos ? "0" : Number.substr(First));
		}

		bool IsUnder(std::string_view Name, std::string_view Folder)
		{
			return Name.size() > Folder.size() && Name.starts_with(Folder) && Name[Folder.size()] == '/';
		}
	}

	std::string FModFiles::Key(std::string_view Name)
	{
		// A whole file of the game's keeps its name, whatever it begins with.
		if (std::string Whole = Small(Name); IsUnder(Whole, Folder::Files))
		{
			return Whole;
		}
		std::string Out;
		for (std::size_t At = 0; At <= Name.size();)
		{
			const std::size_t End = std::min(Name.find('/', At), Name.size());
			Out += (Out.empty() ? "" : "/") + KeyOfPart(Name.substr(At, End - At));
			At = End + 1;
		}
		return Out;
	}

	std::shared_ptr<const FModFiles> FModFiles::Gather(std::span<const std::filesystem::path> Folders)
	{
		const auto Gathered = std::make_shared<FModFiles>();
		for (const std::filesystem::path& Root : Folders)
		{
			Gathered->Add(Root);
		}
		return Gathered->Files.empty() ? nullptr : Gathered;
	}

	void FModFiles::Add(const std::filesystem::path& Root)
	{
		std::map<std::string, FFile> Found;
		std::error_code Error;
		for (std::filesystem::recursive_directory_iterator It(Root, std::filesystem::directory_options::skip_permission_denied, Error), End; !Error && It != End;
			 It.increment(Error))
		{
			std::error_code Unreadable;
			if (It.depth() == 0 && Small(TextOf(It->path().filename())) == PutOut)
			{
				It.disable_recursion_pending();
				continue;
			}
			if (!It->is_regular_file(Unreadable))
			{
				continue;
			}
			const std::string Path = TextOf(It->path().lexically_relative(Root));
			FFile File{It->path(), Small(TextOf(It->path().extension())), false};
			std::string Name = Key(Path);
			if (!IsUnder(Name, Folder::Files))
			{
				std::string_view WithoutEnding = std::string_view(Path).substr(0, Path.size() - File.Ending.size());
				File.bOnlyChanges = Small(WithoutEnding).ends_with(OnlyChanges);
				WithoutEnding.remove_suffix(File.bOnlyChanges ? OnlyChanges.size() : 0);
				Name = Key(WithoutEnding);
			}
			// Of two for one name in the same folder the one whose path comes last counts, whatever order the system tells them in.
			FFile& Place = Found[std::move(Name)];
			if (Place.Path < File.Path)
			{
				Place = std::move(File);
			}
		}
		for (auto& [Name, File] : Found)
		{
			Files[Name].push_back(std::move(File));
		}
	}

	bool FModFiles::HasUnder(std::string_view Folder) const
	{
		const std::string Start = Key(Folder) + "/";
		const auto First = Files.lower_bound(Start);
		return First != Files.end() && First->first.starts_with(Start);
	}

	std::span<const FModFiles::FFile> FModFiles::For(std::string_view Name) const
	{
		const auto Found = Files.find(Key(Name));
		return Found != Files.end() ? std::span<const FFile>(Found->second) : std::span<const FFile>();
	}

	std::vector<std::string> FModFiles::NamesUnder(std::string_view Folder) const
	{
		const std::string Start = Key(Folder) + "/";
		std::vector<std::string> Names;
		for (auto It = Files.lower_bound(Start); It != Files.end() && It->first.starts_with(Start); ++It)
		{
			Names.push_back(It->first);
		}
		return Names;
	}

	std::vector<uint8> FModFiles::Read(const FFile& File) const
	{
		TResult<std::optional<std::vector<uint8>>> Bytes = ReadWholeFile(File.Path);
		if (!Bytes || !Bytes.Value())
		{
			Note(File, Bytes ? std::string_view("it is gone") : std::string_view(Bytes.Error().Message));
			return {};
		}
		return std::move(*Bytes.Value());
	}

	bool FModFiles::TakeOne(std::string_view Name, const std::function<std::optional<FError>(const FFile&, std::span<const uint8>)>& Take) const
	{
		const std::span<const FFile> All = For(Name);
		return std::any_of(All.rbegin(), All.rend(), [&](const FFile& File) {
			const std::vector<uint8> Bytes = Read(File);
			const std::optional<FError> Against = Bytes.empty() ? std::nullopt : Take(File, Bytes);
			if (Against)
			{
				Note(File, Against->Message);
			}
			return !Bytes.empty() && !Against;
		});
	}

	void FModFiles::Note(const FFile& File, std::string_view Why) const
	{
		const std::string Line = PathText(File.Path) + ": " + std::string(Why);
		const std::scoped_lock Locked(NotesLock);
		if (std::ranges::find(NotesTaken, Line) == NotesTaken.end())
		{
			NotesTaken.push_back(Line);
		}
	}

	std::vector<std::string> FModFiles::Notes() const
	{
		const std::scoped_lock Locked(NotesLock);
		std::vector<std::string> InOrder = NotesTaken;
		std::ranges::sort(InOrder);
		return InOrder;
	}

	int32 FModFiles::NoteCount() const
	{
		const std::scoped_lock Locked(NotesLock);
		return static_cast<int32>(NotesTaken.size());
	}

	std::optional<FGamePicture> FModFiles::Laid(const FGamePicture& Picture) const
	{
		std::optional<FGamePicture> Changed;
		for (const FFile& File : For(std::string(Folder::Pictures) + "/" + Picture.Name))
		{
			const std::vector<uint8> Bytes = Read(File);
			if (Bytes.empty())
			{
				continue;
			}
			FGamePicture Next = File.bOnlyChanges && Changed ? *Changed : Picture;
			if (const std::optional<FError> Failed = LayOver(Next, Bytes, File.bOnlyChanges))
			{
				Note(File, Failed->Message);
				continue;
			}
			Changed = std::move(Next);
		}
		const bool bIsOther = Changed && (Changed->Width != Picture.Width || Changed->Height != Picture.Height || Changed->Pixels != Picture.Pixels);
		return bIsOther ? std::move(Changed) : std::nullopt;
	}

	std::vector<std::optional<FGamePicture>> FModFiles::Laid(std::span<const FGamePicture> Pictures) const
	{
		std::vector<std::optional<FGamePicture>> All(Pictures.size());
		std::vector<std::size_t> WithFiles;
		for (std::size_t Index = 0; Index < Pictures.size(); ++Index)
		{
			if (!For(std::string(Folder::Pictures) + "/" + Pictures[Index].Name).empty())
			{
				WithFiles.push_back(Index);
			}
		}
		ForEachAtOnce(WithFiles.size(), [&](std::size_t Number) { All[WithFiles[Number]] = Laid(Pictures[WithFiles[Number]]); });
		return All;
	}

	void FModFiles::PutOver(std::vector<FGamePicture> Pictures) const
	{
		const std::vector<std::optional<FGamePicture>> Changed = Laid(Pictures);
		for (std::size_t Index = 0; Index < Pictures.size(); ++Index)
		{
			if (Changed[Index])
			{
				Pictures[Index].Put(*Changed[Index]);
			}
		}
	}

	void FModFiles::PutOver(std::span<const FGamePalette> Palettes) const
	{
		for (const FGamePalette& Palette : Palettes)
		{
			for (const FFile& File : For(std::string(Folder::Palettes) + "/" + Palette.Name))
			{
				const std::vector<uint8> Bytes = Read(File);
				const std::optional<FError> Failed = Bytes.empty() ? std::nullopt : LayOver(Palette, Bytes);
				if (Failed)
				{
					Note(File, Failed->Message);
				}
			}
		}
	}
}
