#pragma once

#include "Episodes/OwnEpisode.h"
#include "Jazz1/Formats/Level.h"
#include "Jazz2/Formats/LevelFile.h"

#include <memory>
#include <span>
#include <string>
#include <string_view>

namespace Carrotus::Episodes
{
	/**
	 * How the games know the levels of an own episode, both in what they have for their own: the first game has numbers for worlds and
	 * levels, where the own ones follow all of its own.
	 */
	inline constexpr int32 FirstOwnWorld = 100;

	/** The second game has names, `*episode` and `*episode/level`: no file can begin like that. */
	inline constexpr char OwnSign = '*';
	inline bool IsOwn(std::string_view Name) { return Name.starts_with(OwnSign); }
	CARROTUSCORE_API std::string NameOf(const FOwnEpisode& Episode, std::string_view Level = {});
	/** The part of such a name that is the episode's key, and the level's. */
	CARROTUSCORE_API std::string_view EpisodeIn(std::string_view Name);
	CARROTUSCORE_API std::string_view LevelIn(std::string_view Name);

	/** By its key, or a name as above; nothing where it is not there today. */
	CARROTUSCORE_API const FOwnEpisode* FindIn(std::span<const FOwnEpisode> Episodes, std::string_view Name);

	/** The ways out of a level lead where its episode says, and the story of the level it takes after is not told. */
	CARROTUSCORE_API void LeadOn(Jazz1::FLevel& Level, const FOwnEpisode& Episode, std::string_view Key, const FLevelHead& Head);
	CARROTUSCORE_API void LeadOn(Jazz2::FLevelFile& Level, const FOwnEpisode& Episode, std::string_view Key, const FLevelHead& Head);

	/** What a level is called: its name, or its file's. */
	CARROTUSCORE_API std::string TitleOf(std::string_view Key, const FLevelHead& Head);
}
