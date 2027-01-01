#include "Mods/PutOut.h"

#include "Foundation/WholeFiles.h"
#include "Jazz1/Mods/GameContent.h"
#include "Jazz2/Mods/GameContent.h"
#include "Library/GameLibrary.h"
#include "Mods/ModFiles.h"

#include <array>

namespace Carrotus::Mods
{
	namespace
	{
		constexpr std::string_view PictureEnding = ".png";

		constexpr std::string_view Words = "These are the pictures, colours, sounds, songs and words of the game, put out by Carrotus.\n"
										   "The game does not read this folder. To change something, copy its file into the folder above this one,\n"
										   "into the same folders as here, and change the copy there:\n"
										   "\n"
										   "    original/pictures/... is here to be copied to pictures/...\n"
										   "\n"
										   "Then choose Reload in the Mods page of the game's options, or start the game anew.\n"
										   "Files that are here already are not written again. Delete one, and Export Assets makes it anew.\n"
										   "\n"
										   "sheets.txt says how many cells each picture has that is made of several, and how it may grow.\n"
										   "\n"
										   "All of this belongs to the makers of the game. Please do not give these files to others:\n"
										   "Make Shareable, in the Mods page, makes a mod that has only what is yours in it.\n";

		std::vector<uint8> BytesOf(std::string_view Text) { return {Text.begin(), Text.end()}; }

		std::string Pair(int32 One, int32 Other) { return std::to_string(One) + " x " + std::to_string(Other); }

		std::string LineOf(const FGamePicture& Picture)
		{
			constexpr std::array<std::string_view, 3> Growths{"keep the size", "can grow about their middle", "can grow to the right and below"};
			const std::string Cells = Picture.Across * Picture.Down > 1 ? Pair(Picture.Across, Picture.Down) + " cells of " : "";
			return Cells + Pair(Picture.CellWidth(), Picture.CellHeight()) + ", " + std::string(Growths[static_cast<std::size_t>(Picture.Growth)]);
		}
	}

	std::vector<FContentPart> ContentOf(const FInstalledEdition& Installed)
	{
		return EditionOf(Installed.Edition).Game == EGame::Jazz1 ? Jazz1::ContentOf(Installed) : Jazz2::ContentOf(Installed);
	}

	std::filesystem::path FFilesOut::PathOf(std::string_view Path) const { return Folder / std::u8string(Path.begin(), Path.end()); }

	void FFilesOut::Write(std::string_view Path, std::span<const uint8> Bytes)
	{
		if (std::optional<FError> Error = ReplaceWholeFile(PathOf(Path), Bytes))
		{
			const std::scoped_lock Locked(Lock);
			Failed = Failed ? Failed : std::move(Error);
			return;
		}
		++Count;
	}

	void FFilesOut::WriteNew(std::string_view Path, const std::function<std::vector<uint8>()>& Make)
	{
		std::error_code Error;
		if (!std::filesystem::exists(PathOf(Path), Error))
		{
			Write(Path, Make());
		}
	}

	std::optional<FError> FFilesOut::Failure() const
	{
		const std::scoped_lock Locked(Lock);
		return Failed;
	}

	FPutOut::FPutOut(const FInstalledEdition& Installed, const std::filesystem::path& Folder)
		: FPutOut([Installed] { return ContentOf(Installed); }, Folder, {"read me.txt", BytesOf(Words)})
	{
	}

	FPutOut::FPutOut(std::function<std::vector<FContentPart>()> Content, const std::filesystem::path& Folder, FContentFile InLast)
		: Files(Folder), Last(std::move(InLast)), Parts({std::move(Content), [this](const FContent& Read) { Take(Read); }, [this] { WriteLists(); }})
	{
	}

	void FPutOut::Take(const FContent& Content)
	{
		for (const FGamePicture& Picture : Content.Pictures)
		{
			Files.WriteNew(std::string(Folder::Pictures) + "/" + Picture.Name + std::string(PictureEnding), [&Picture] { return WriteFile(Picture); });
			if (Picture.Across * Picture.Down > 1 || Picture.Growth != EGrowth::None)
			{
				const std::scoped_lock Locked(SheetsLock);
				Sheets[Picture.Name] = LineOf(Picture);
			}
		}
		for (const FGamePalette& Palette : Content.Palettes)
		{
			Files.WriteNew(std::string(Folder::Palettes) + "/" + Palette.Name + std::string(PictureEnding), [&Palette] { return WriteFile(Palette); });
		}
		for (const FContentFile& File : Content.Others)
		{
			Files.WriteNew(File.Path, [&File] { return File.Bytes; });
		}
	}

	void FPutOut::WriteLists()
	{
		std::string List;
		for (const auto& [Name, Line] : Sheets)
		{
			List += Name + ": " + Line + "\n";
		}
		Files.Write("sheets.txt", BytesOf(List));
		Files.Write(Last.Path, Last.Bytes);
	}
}
