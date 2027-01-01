#include "ComingLevel.h"

#include "Episodes/EpisodeWays.h"
#include "Episodes/LevelBuild.h"
#include "Foundation/Crc32.h"
#include "Foundation/WholeFiles.h"
#include "Jazz1/Menus/MenuDrawing.h"

#include <algorithm>

namespace Carrotus::Jazz1
{
	namespace
	{
		using Episodes::FirstOwnWorld;

		const std::string* KeyOf(const FGameCourse& Game)
		{
			return Game.Own != nullptr ? Game.Own->LevelAt({Game.World - FirstOwnWorld, Game.Level}) : nullptr;
		}

		/** The game's own episode that a world is of, whose sounds its levels play. */
		int32 EpisodeOfWorld(const FMenuArt& Art, int32 World)
		{
			constexpr int32 WorldsInARow = 3;
			const auto Holds = [World](const FEpisode& Episode) { return Episode.LastWorld == World || (World >= Episode.FirstWorld && World < Episode.FirstWorld + WorldsInARow); };
			const auto End = Art.Episodes.begin() + static_cast<std::ptrdiff_t>(FMenuArt::BonusEpisode);
			const auto Found = std::find_if(Art.Episodes.begin(), End, Holds);
			return Found != End ? static_cast<int32>(Found - Art.Episodes.begin()) : 0;
		}

		/** Changes with every change of a level's file. */
		uint32 SumOf(const Episodes::FOwnEpisode& Episode, const std::string& Level)
		{
			const TResult<std::optional<std::vector<uint8>>> File = ReadWholeFile(Episode.FileOf(Level));
			return File && File.Value() ? Crc32(*File.Value()) : 0;
		}
	}

	TResult<FPlayWorld> LoadComingLevel(FShellParts& Shell)
	{
		FGameCourse& Game = Shell.Game;
		if (Game.Own == nullptr)
		{
			return LoadPlayWorld(Shell.Folder, Shell.Tables, Game.World, Game.Level);
		}
		const std::string* const Key = KeyOf(Game);
		const TResult<Episodes::FLevelText> Text = Key != nullptr ? Game.Own->ReadLevel(*Key) : TResult<Episodes::FLevelText>(MakeError("the episode has no such level"));
		const auto Others = [&Shell](EEdition Edition) { return Shell.Host.Installed(Edition); };
		TResult<Episodes::FFirstBuild> Built = Text ? Episodes::BuildFirst(Shell.Folder, Text.Value(), Others) : TResult<Episodes::FFirstBuild>(Text.Error());
		if (!Built)
		{
			return Built.Error();
		}
		Episodes::LeadOn(Built.Value().Level, *Game.Own, *Key, *Episodes::ReadHead(Text.Value()));
		Game.Episode = EpisodeOfWorld(Shell.Art, Built.Value().Model.World);
		return LoadPlayWorld(Shell.Folder, Shell.Tables, std::move(Built.Value().Level), Built.Value().Model.World, Game.Level);
	}

	std::optional<FPlanet> PlanetOfGame(const FShellParts& Shell)
	{
		const FGameCourse& Game = Shell.Game;
		if (Game.Own == nullptr)
		{
			return LoadPlanet(Shell.Folder, Game.World);
		}
		const int32 World = Game.World - FirstOwnWorld;
		const std::optional<Episodes::FGameLevel> Where = Game.Own->PlanetOf(World);
		const std::optional<Episodes::FFirstPlace> Place = Where ? Episodes::FirstPlaceOf(Where->File) : std::nullopt;
		std::optional<FPlanet> Planet = Place ? LoadPlanet(Shell.Folder, Place->World) : std::nullopt;
		if (const std::string& Name = Planet ? Game.Own->Worlds[static_cast<std::size_t>(World)].Name : std::string(); !Name.empty())
		{
			Planet->Name = InCapitals(Name);
		}
		return Planet;
	}

	std::optional<Episodes::FLevelHead> HeadOfComing(const FGameCourse& Game)
	{
		const std::string* const Key = KeyOf(Game);
		return Key != nullptr ? Game.Own->HeadOf(*Key) : std::nullopt;
	}

	FSavedPlace KeepPlace(const FGameCourse& Game)
	{
		const std::string* const Key = KeyOf(Game);
		return Key != nullptr ? FSavedPlace{Game.Own->Key, *Key, SumOf(*Game.Own, *Key)} : FSavedPlace{};
	}

	bool FindPlace(const FShellParts& Shell, const FSavedGame& Saved, FGameCourse& Game)
	{
		Game.World = Saved.World;
		Game.Level = Saved.Level;
		Game.Own = nullptr;
		if (Saved.Place.Episode.empty())
		{
			return true;
		}
		const std::vector<Episodes::FOwnEpisode> All = Shell.EpisodesOfPlayer();
		const Episodes::FOwnEpisode* const Own = Episodes::FindIn(All, Saved.Place.Episode);
		const std::optional<Episodes::FOwnEpisode::FPlace> Place = Own != nullptr ? Own->PlaceOf(Saved.Place.Level) : std::nullopt;
		if (!Place)
		{
			return false;
		}
		Game.Own = std::make_shared<const Episodes::FOwnEpisode>(*Own);
		Game.World = FirstOwnWorld + Place->World;
		Game.Level = Place->Level;
		return true;
	}
}
