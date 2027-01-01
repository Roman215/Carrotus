#include "Jazz1/Menus/PlanetPicture.h"
#include "Scripts.h"

namespace Carrotus::Jazz1
{
	namespace
	{
		struct FStageList
		{
			std::vector<FStageWorld> Worlds;
			/** The levels of each world, in the order of their titles. */
			std::vector<std::vector<FSeenLevel>> Levels;
			/** Where the player was last. */
			FStagePlace Last;
		};

		FStageList ListStages(const FShellParts& Shell)
		{
			FStageList List;
			for (const FSeenLevel& Seen : Shell.Files.SeenLevels())
			{
				if (static_cast<std::size_t>(Seen.Episode) >= FMenuArt::BonusEpisode || !Shell.Folder.Has(LevelFile(Seen.World, Seen.Level)))
				{
					continue;
				}
				const bool bIsOfLast = !List.Levels.empty() && List.Levels.back().front().Episode == Seen.Episode && List.Levels.back().front().World == Seen.World;
				if (!bIsOfLast)
				{
					std::optional<FPlanet> Planet = LoadPlanet(Shell.Folder, Seen.World);
					if (!Planet)
					{
						continue;
					}
					List.Worlds.push_back({std::move(*Planet), Shell.Art.Words.Episodes[static_cast<std::size_t>(Seen.Episode)], {}});
					List.Levels.emplace_back();
				}
				FStageWorld& World = List.Worlds.back();
				World.Levels.push_back(LevelTitle(Shell.Art.Words, World.Planet.Name, {Seen.bIsSecret ? FComingLevel::EKind::Secret : FComingLevel::EKind::Next, Seen.World, Seen.Level}));
				List.Levels.back().push_back(Seen);
				if (&Seen == Shell.Files.LatestSeen())
				{
					List.Last = {List.Worlds.size() - 1, World.Levels.size() - 1};
				}
			}
			return List;
		}
	}

	std::optional<FColouredPicture> PictureOfStages(const FShellParts& Shell)
	{
		const FSeenLevel* const Latest = Shell.Files.LatestSeen();
		const std::optional<FPlanet> Planet = Latest != nullptr ? LoadPlanet(Shell.Folder, Latest->World) : std::nullopt;
		return Planet ? std::optional(PictureOf(*Planet)) : std::nullopt;
	}

	TScript<std::optional<FGameChoice>> ChooseStage(FShellParts& Shell, EDifficulty Difficulty)
	{
		FStageList List = ListStages(Shell);
		if (List.Worlds.empty())
		{
			co_return std::nullopt;
		}
		Shell.Map = std::make_unique<FStageMap>(Shell.Menus, std::move(List.Worlds), List.Last);
		if (!co_await Shell.Map->Choose())
		{
			Shell.Map = nullptr;
			co_return std::nullopt;
		}
		const FStagePlace Place = Shell.Map->Place();
		const FSeenLevel& Chosen = List.Levels[Place.World][Place.Level];
		co_return FGameChoice{Difficulty, Chosen.Episode, static_cast<int16>(Chosen.World), Shell.Art.Episodes[static_cast<std::size_t>(Chosen.Episode)].FirstBonusStage, Chosen.Level};
	}
}
