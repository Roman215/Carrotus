#pragma once

#include "Episodes/OwnLevel.h"
#include "Foundation/Result.h"
#include "Mods/PlayersMods.h"

#include <filesystem>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace Carrotus::Mods
{
	struct FToShare;
}

namespace Carrotus::Episodes
{
	/** A part of an episode that has a name and a planet of its own. */
	struct FOwnWorld
	{
		std::string Name;
		/** The planet one flies to, by a level of a game that lies on it. Where nothing is said it is that of the first level's model. */
		std::optional<FGameLevel> Planet;
		/** In the order they are played in, by their files' names. */
		std::vector<std::string> Levels;

		static constexpr std::size_t MostLevels = 90;
	};

	/** An episode of the player's, or of somebody else's who shares it: what is in a folder with an episode.txt. */
	struct FOwnEpisode
	{
		/** The folder's name, by which saved games know it. */
		std::string Key;
		std::string Name;
		std::string Author;
		/** In whose menus it is, and by whose rules everybody moves, whatever its levels are built from. */
		EGame Game = EGame::Jazz1;
		std::vector<FOwnWorld> Worlds;
		std::filesystem::path Folder;

		static constexpr std::size_t MostWorlds = 100;

		/** A level's world and its place in it. */
		struct FPlace
		{
			int32 World = 0;
			int32 Level = 0;

			bool operator==(const FPlace&) const = default;
		};
		CARROTUSCORE_API std::optional<FPlace> PlaceOf(std::string_view Level) const;
		/** Nothing for a place without one. */
		CARROTUSCORE_API const std::string* LevelAt(FPlace Place) const;
		CARROTUSCORE_API std::filesystem::path FileOf(std::string_view Level) const;
		CARROTUSCORE_API TResult<FLevelText> ReadLevel(std::string_view Level) const;
		CARROTUSCORE_API std::optional<FLevelHead> HeadOf(std::string_view Level) const;

		/** What is said of levels in another place than their files. */
		using FHeads = std::function<std::optional<FLevelHead>(std::string_view Level)>;
		/** The first that is no secret; empty where there is none. */
		CARROTUSCORE_API std::string FirstLevel() const;
		CARROTUSCORE_API std::string FirstLevel(const FHeads& Heads) const;
		/** Where the end of a level leads: to what it says itself, or to the next in the list that is no secret. Empty at the episode's end. */
		CARROTUSCORE_API std::string LevelAfter(std::string_view Level, const FLevelHead& Head) const;
		/** The same with levels whose files are not, or not yet, as they are. */
		CARROTUSCORE_API std::string LevelAfter(std::string_view Level, const FLevelHead& Head, const FHeads& Heads) const;
		/** Where its secret way out leads; where there is none it is a way out like the other. */
		CARROTUSCORE_API std::string SecretAfter(std::string_view Level, const FLevelHead& Head) const;
		/** Where a world lies, by a level of a game; nothing for one that has neither a planet nor a level. */
		CARROTUSCORE_API std::optional<FGameLevel> PlanetOf(int32 World) const;
		/** What its levels are built from, as its first level has it; nothing for an episode without levels. */
		CARROTUSCORE_API std::optional<EEdition> BuiltFrom() const;

		/** Nothing for a folder that tells of no episode. */
		CARROTUSCORE_API static std::optional<FOwnEpisode> Read(const std::filesystem::path& Folder);
		/** Its episode.txt. */
		CARROTUSCORE_API std::vector<uint8> Write() const;
	};

	inline constexpr std::string_view EpisodeFile = "episode.txt";

	/** All of the player's own, and of the mods that are on, by their folders' names; of two with the same name the player's counts. */
	CARROTUSCORE_API std::vector<FOwnEpisode> FindEpisodes(const std::filesystem::path& Player, const Mods::FModOptions& Options);

	/** Where the player's own are, and those of a mod. */
	CARROTUSCORE_API std::filesystem::path FolderOfEpisodes(const std::filesystem::path& Player);
	CARROTUSCORE_API std::filesystem::path FolderOfEpisodes(const std::filesystem::path& Player, const std::string& Mod);

	/** An episode on its way into a mod: its levels name what they are built from, and have nothing of it in them. */
	CARROTUSCORE_API Mods::FToShare ToShare(const FOwnEpisode& Episode, const std::filesystem::path& Player, const std::string& Mod);
}
