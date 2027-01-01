#include "GameFiles.h"

#include "Episodes/EpisodeWays.h"
#include "Episodes/LevelBuild.h"
#include "Foundation/Crc32.h"
#include "Foundation/WholeFiles.h"
#include "Jazz2/Mods/GameArt.h"
#include "Jazz2/Mods/GameSounds.h"

#include <algorithm>

namespace Carrotus::Jazz2
{
	namespace
	{
		constexpr std::string_view LanguageEnding = ".j2s";
		constexpr std::string_view LevelEnding = ".j2l";
		constexpr std::string_view TilesetEnding = ".j2t";

		/** GOG's copy has a level that asks for its tileset by an older name, which no file in it has. */
		constexpr std::string_view OlderTileset = "hauntedh.j2t";
		constexpr std::string_view RenamedTileset = "hauntedh1.j2t";

		std::string Changed(std::string_view Text, char First, char Last, int32 By)
		{
			std::string Out(Text);
			for (char& Letter : Out)
			{
				Letter = Letter >= First && Letter <= Last ? static_cast<char>(Letter + By) : Letter;
			}
			return Out;
		}

		/** A language has the help of the levels that came with the game, and only for names as short as DOS had them. */
		void TakeHelp(const FLanguageFile& Words, std::string_view Name, FLevelFile& Level)
		{
			constexpr std::size_t LongestName = 8;
			const std::string Key = Changed(LevelKey(Name), 'a', 'z', 'A' - 'a');
			const auto Found = std::ranges::find(Words.Levels, Key, &FLanguageFile::FLevelTexts::Level);
			if (Key.size() > LongestName || Found == Words.Levels.end())
			{
				return;
			}
			for (const auto& [Number, Text] : Found->Texts)
			{
				if (Number < Level.Help.size())
				{
					Level.Help[Number] = Text;
				}
			}
		}

		TResult<FLevelFile> ReadOwnLevel(const FGameFiles& Files, std::string_view Name)
		{
			const std::optional<Episodes::FOwnEpisode> Episode = Files.OwnEpisode(Name);
			const std::string_view Key = Episodes::LevelIn(Name);
			if (!Episode || !Episode->PlaceOf(Key))
			{
				return MakeError("the level is there no more");
			}
			const TResult<Episodes::FLevelText> Text = Episode->ReadLevel(Key);
			if (!Text)
			{
				return Text.Error();
			}
			TResult<Episodes::FSecondBuild> Built = Episodes::BuildSecond(Files.Folder, Text.Value(), [&Files](std::string_view File, FLevelFile& Model) { TakeHelp(Files.Words, File, Model); }, Files.Others);
			if (!Built)
			{
				return Built.Error();
			}
			FLevelFile& Level = Built.Value().Level;
			Episodes::LeadOn(Level, *Episode, Key, *Episodes::ReadHead(Text.Value()));
			// The model's would be the same whatever has been changed.
			const TResult<std::optional<std::vector<uint8>>> File = ReadWholeFile(Episode->FileOf(Key));
			Level.Checksum = File && File.Value() ? Crc32(*File.Value()) : 0;
			return std::move(Level);
		}
	}

	std::string NameOfLevel(const FGameFiles& Files, std::string_view Level)
	{
		if (const std::optional<Episodes::FOwnEpisode> Own = Files.OwnEpisode(Level))
		{
			const std::string_view Key = Episodes::LevelIn(Level);
			const std::optional<Episodes::FLevelHead> Head = Own->HeadOf(Key);
			return Head ? Episodes::TitleOf(Key, *Head) : std::string(Key);
		}
		const TResult<std::vector<uint8>> Bytes = Files.Folder.Read(WithEnding(Level, LevelEnding));
		const TResult<FLevelHeading> Heading = Bytes ? ReadLevelHeading(Bytes.Value()) : TResult<FLevelHeading>(Bytes.Error());
		std::string Name = Heading ? Heading.Value().Name : std::string();
		Name.resize(Name.find_last_not_of(' ') + 1);
		return Name;
	}

	std::string WithEnding(std::string_view Name, std::string_view Ending)
	{
		const bool bHasOne = Name.size() > Ending.size() && Name[Name.size() - Ending.size()] == '.';
		return std::string(Name) + (bHasOne ? "" : std::string(Ending));
	}

	std::string LevelKey(std::string_view Name)
	{
		const std::size_t Dot = Name.size() > LevelEnding.size() ? Name.size() - LevelEnding.size() : Name.size();
		const std::string Small = Changed(Name, 'A', 'Z', 'a' - 'A');
		return Small.ends_with(LevelEnding) ? Small.substr(0, Dot) : Small;
	}

	TResult<FGameFiles> FGameFiles::Open(const FInstalledEdition& Installed, std::string_view Language)
	{
		FGameFolder Folder = Installed.Files();
		const TResult<std::vector<uint8>> Program = Folder.Read(Installed.Program.filename().string());
		if (!Program)
		{
			return Program.Error();
		}
		TResult<FProgramTables> Tables = ReadProgramTables(Program.Value());
		if (!Tables)
		{
			return Tables.Error();
		}
		TResult<FAnimationLibrary> Animations = LoadAnimations(Folder);
		if (!Animations)
		{
			return Animations.Error();
		}
		TResult<FDataLibrary> Data = LoadData(Folder);
		if (!Data)
		{
			return Data.Error();
		}
		FGameFiles Files{Installed.Edition, std::move(Folder), std::move(Tables.Value()), std::move(Animations.Value()), std::move(Data.Value()), {}, {}, {}, {}};
		if (Files.Speak(Language))
		{
			if (const std::optional<FError> Error = Files.Speak(English))
			{
				return *Error;
			}
		}
		return Files;
	}

	std::vector<FGameFiles::FSpoken> FGameFiles::Languages() const
	{
		std::vector<FSpoken> Spoken;
		for (std::size_t Index = 0; Index < FProgramTables::LanguageCount; ++Index)
		{
			const std::string File = Changed(Tables.LanguageFiles[Index], 'A', 'Z', 'a' - 'A');
			if (Folder.Has(File + std::string(LanguageEnding)))
			{
				Spoken.push_back({File, Tables.LanguageNames[Index]});
			}
		}
		for (std::string& Name : Folder.Names(LanguageEnding))
		{
			Name.resize(Name.size() - LanguageEnding.size());
			if (std::ranges::find(Spoken, Name, &FSpoken::File) == Spoken.end())
			{
				Spoken.push_back({Name, Name});
			}
		}
		return Spoken;
	}

	std::optional<FError> FGameFiles::Speak(std::string_view NewLanguage)
	{
		TResult<FLanguageFile> Read = LoadLanguage(Folder, NewLanguage);
		if (!Read)
		{
			return Read.Error();
		}
		Words = std::move(Read.Value());
		Language = NewLanguage;
		return std::nullopt;
	}

	std::optional<Episodes::FOwnEpisode> FGameFiles::OwnEpisode(std::string_view Name) const
	{
		if (!Episodes::IsOwn(Name) || !OwnEpisodes)
		{
			return std::nullopt;
		}
		const std::vector<Episodes::FOwnEpisode> All = OwnEpisodes();
		const Episodes::FOwnEpisode* const Found = Episodes::FindIn(All, Name);
		return Found != nullptr ? std::optional(*Found) : std::nullopt;
	}

	TResult<FLevelFile> FGameFiles::ReadLevel(std::string_view Name) const
	{
		if (Episodes::IsOwn(Name))
		{
			return ReadOwnLevel(*this, Name);
		}
		const TResult<std::vector<uint8>> Bytes = Folder.Read(WithEnding(Name, LevelEnding));
		TResult<FLevelFile> Level = Bytes ? ReadLevelFile(Bytes.Value()) : TResult<FLevelFile>(Bytes.Error());
		if (Level)
		{
			TakeHelp(Words, Name, Level.Value());
		}
		return Level;
	}

	TResult<FPlayWorld> FGameFiles::LoadLevel(std::string_view Name, FPlaySetup Setup) const
	{
		TResult<FLevelFile> Level = ReadLevel(Name);
		return Level ? MakeWorld(std::move(Level.Value()), std::move(Setup)) : TResult<FPlayWorld>(Level.Error());
	}

	TResult<FPlayWorld> FGameFiles::MakeWorld(FLevelFile Level, FPlaySetup Setup) const
	{
		std::string TilesetFile = WithEnding(Level.Tileset, TilesetEnding);
		if (Changed(TilesetFile, 'A', 'Z', 'a' - 'A') == OlderTileset && !Folder.Has(TilesetFile))
		{
			TilesetFile = RenamedTileset;
		}
		TResult<FTileset> Tileset = LoadTileset(Folder, TilesetFile);
		if (!Tileset)
		{
			return Tileset.Error();
		}
		Setup.Level = std::move(Level);
		Setup.Tileset = std::move(Tileset.Value());
		Setup.Tables = Tables;
		Setup.FirstJazz = FirstJazz;
		return MakePlayWorld(std::move(Setup), Animations);
	}
}
