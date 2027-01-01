#pragma once

#include "Foundation/Types.h"
#include "Jazz1/Formats/Level.h"
#include "Support/ScratchFolder.h"

#include <functional>
#include <string>
#include <string_view>

namespace Carrotus::Tests
{
	/** An episode's folder for a player who keeps their files in Folder, with these lines in its episode.txt. */
	inline void WriteEpisode(const FScratchFolder& Folder, const std::string& Key, std::string_view Lines)
	{
		Folder.Write("Episodes/" + Key + "/episode.txt", Lines);
	}

	inline void WriteLevel(const FScratchFolder& Folder, const std::string& Key, const std::string& Level, std::string_view Lines)
	{
		Folder.Write("Episodes/" + Key + "/levels/" + Level + ".txt", Lines);
	}

	/**
	 * Level is one of a game's as FGameLevel has it, `jazz1/level0.000`. Who begins there stands amid cells with this event, given as a
	 * level's file has it; Lines come before them.
	 */
	std::string LevelAround(std::string_view Level, std::string_view Event, std::string_view Lines = {});
	/** The first game's: the number that a level has for a kind of thing; 0 where it has none. */
	int32 EventOfKind(std::string_view Level, uint8 Kind);
	/** The same for the first thing that Is holds for. */
	int32 EventWhere(std::string_view Level, const std::function<bool(const Jazz1::FEvent&)>& Is);
	Jazz1::FEvent EventOf(std::string_view Level, int32 Number);
}
