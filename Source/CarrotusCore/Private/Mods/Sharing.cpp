#include "Mods/Sharing.h"

#include "Foundation/WholeFiles.h"
#include "Library/GameLibrary.h"
#include "Mods/GamePicture.h"
#include "Mods/PlayersMods.h"
#include "Mods/WordFile.h"
#include "OwnFolders.h"
#include "Sound/Wave.h"

#include <algorithm>
#include <array>
#include <iterator>

namespace Carrotus::Mods
{
	namespace
	{
		constexpr std::string_view ChangesEnding = ".changes.png";

		std::string NameIn(std::string_view Kind, std::string_view Name) { return std::string(Kind) + "/" + std::string(Name); }

		std::string WithoutEnding(const std::string& Path) { return Path.substr(0, Path.rfind('.')); }

		/** A program for sounds writes the same one as another file. */
		bool SoundAlike(std::span<const uint8> One, std::span<const uint8> Other)
		{
			const TResult<Sound::FWave> First = Sound::ReadWave(One);
			const TResult<Sound::FWave> Second = First ? Sound::ReadWave(Other) : First;
			return First && Second && First->Rate == Second->Rate && First->Sides == Second->Sides && First->Values == Second->Values;
		}
	}

	FToShare ToShare(const FInstalledEdition& Installed, const std::filesystem::path& Player, const std::string& Mod)
	{
		return {.From = FolderOfOwnFiles(Player, Installed.Edition),
			.To = FolderOfMod(Player, Mod, Installed.Edition),
			.Content = [Installed] { return ContentOf(Installed); },
			.Game = Installed.Folder()};
	}

	FSharing::FSharing(std::vector<FToShare> All)
		: Folders([&All] {
			  std::vector<std::unique_ptr<FFolder>> Each;
			  std::ranges::transform(All, std::back_inserter(Each), [](FToShare& What) { return std::make_unique<FFolder>(std::move(What)); });
			  return Each;
		  }()),
		  Parts({[this] {
					 std::vector<FContentPart> Looks;
					 for (const std::unique_ptr<FFolder>& Folder : Folders)
					 {
						 for (FContentPart& Part : Folder->Content())
						 {
							 Looks.push_back([&Its = *Folder, Part = std::move(Part)] {
								 Its.Take(Part());
								 return FContent();
							 });
						 }
					 }
					 return Looks;
				 },
			  [](const FContent&) {}, [this] { std::ranges::for_each(Folders, [](const std::unique_ptr<FFolder>& Folder) { Folder->TakeRest(); }); }})
	{
	}

	std::optional<FError> FSharing::Failure() const
	{
		const auto Found = std::ranges::find_if(Folders, [](const std::unique_ptr<FFolder>& Folder) { return Folder->Files.Failure().has_value(); });
		return Found != Folders.end() ? (*Found)->Files.Failure() : std::nullopt;
	}

	std::size_t FSharing::Written() const
	{
		std::size_t Count = 0;
		std::ranges::for_each(Folders, [&Count](const std::unique_ptr<FFolder>& Folder) { Count += Folder->Files.Written(); });
		return Count;
	}

	std::vector<std::string> FSharing::LeftOut() const
	{
		std::vector<std::string> All;
		for (const std::unique_ptr<FFolder>& Folder : Folders)
		{
			std::ranges::move(Folder->Own ? Folder->Own->Notes() : std::vector<std::string>(), std::back_inserter(All));
		}
		return All;
	}

	FSharing::FFolder::FFolder(FToShare InWhat) : What(std::move(InWhat)), Own(FModFiles::Gather(std::array{What.From})), Files(What.To) {}

	void FSharing::FFolder::Take(const FContent& Content)
	{
		for (const FGamePicture& Picture : Content.Pictures)
		{
			const std::string Name = NameIn(Folder::Pictures, Picture.Name);
			if (What.bOwnColours)
			{
				TakeInOwnColours(Name, Picture);
				continue;
			}
			const std::optional<FGamePicture> Changed = IsThere(Name) ? Own->Laid(Picture) : std::nullopt;
			if (const std::optional<std::vector<uint8>> Changes = Changed ? WriteChanges(Picture, *Changed) : std::nullopt)
			{
				Files.Write(Name + std::string(ChangesEnding), *Changes);
			}
		}
		for (const FGamePalette& Palette : Content.Palettes)
		{
			const FColourSet Was = *Palette.Colours;
			const std::string Name = NameIn(Folder::Palettes, Palette.Name);
			if (!IsThere(Name))
			{
				continue;
			}
			Own->PutOver(std::span(&Palette, 1));
			if (const std::optional<std::vector<uint8>> Changes = WriteChanges(Was, Palette))
			{
				Files.Write(Name + std::string(ChangesEnding), *Changes);
			}
		}
		std::ranges::for_each(Content.Others, [this](const FContentFile& Game) { TakeOther(Game); });
	}

	void FSharing::FFolder::TakeInOwnColours(const std::string& Name, const FGamePicture& Picture)
	{
		if (!IsThere(Name))
		{
			return;
		}
		const FModFiles::FFile& File = Own->For(Name).back();
		const std::vector<uint8> Bytes = Own->Read(File);
		const TResult<std::optional<std::vector<uint8>>> Changes = File.bOnlyChanges || Bytes.empty() ? std::optional(Bytes) : WriteChanges(Picture, Bytes);
		if (!Changes)
		{
			Own->Note(File, Changes.Error().Message);
		}
		else if (Changes.Value() && !Changes.Value()->empty())
		{
			Files.Write(Name + std::string(ChangesEnding), *Changes.Value());
		}
	}

	bool FSharing::FFolder::IsThere(const std::string& Name)
	{
		if (Own->For(Name).empty())
		{
			return false;
		}
		const std::scoped_lock Locked(KnownLock);
		Known.insert(FModFiles::Key(Name));
		return true;
	}

	void FSharing::FFolder::TakeOther(const FContentFile& Game)
	{
		const std::string Name = WithoutEnding(Game.Path);
		if (!IsThere(Name))
		{
			return;
		}
		for (const FModFiles::FFile& File : Own->For(Name))
		{
			std::vector<uint8> Bytes = Own->Read(File);
			if (Name.starts_with(Folder::Words))
			{
				Bytes = LinesOtherwise(Game.Bytes, Bytes);
			}
			if (!Bytes.empty() && Bytes != Game.Bytes && !SoundAlike(Bytes, Game.Bytes))
			{
				Files.Write(Name + File.Ending, Bytes);
			}
		}
	}

	void FSharing::FFolder::TakeRest()
	{
		for (const std::string& Name : What.Whole)
		{
			if (const TResult<std::optional<std::vector<uint8>>> File = ReadWholeFile(FindIn(What.From, Name)); File && File.Value())
			{
				Files.Write(Name, *File.Value());
			}
		}
		if (Own == nullptr)
		{
			return;
		}
		TakeWholeFiles();
		for (const std::string_view Kind : {Folder::Pictures, Folder::Palettes, Folder::Sounds, Folder::Music, Folder::Words})
		{
			for (const std::string& Name : Own->NamesUnder(Kind))
			{
				if (!Known.contains(Name))
				{
					Own->Note(Own->For(Name).back(), "the game has nothing of this name");
				}
			}
		}
		if (!What.Along.empty() && Files.Written() > 0)
		{
			const TResult<std::optional<std::vector<uint8>>> Beside = ReadWholeFile(FindIn(What.From, What.Along));
			Files.Write(What.Along, Beside && Beside.Value() ? *Beside.Value() : std::vector<uint8>());
		}
	}

	void FSharing::FFolder::TakeWholeFiles()
	{
		const std::vector<std::string> Names = Own->NamesUnder(Folder::Files);
		const std::optional<FGameFolder> Game = Names.empty() || What.Game.empty() ? std::nullopt : std::optional(FGameFolder(What.Game));
		for (const std::string& Name : Names)
		{
			const FModFiles::FFile& File = Own->For(Name).back();
			if (!Game)
			{
				Own->Note(File, "a character has no whole files of a game");
			}
			else if (Game->Has(Name.substr(Folder::Files.size() + 1)))
			{
				Own->Note(File, "it is a whole file of the game, which cannot be given to others");
			}
			else if (const std::vector<uint8> Bytes = Own->Read(File); !Bytes.empty())
			{
				Files.Write(Name, Bytes);
			}
		}
	}
}
