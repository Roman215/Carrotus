#pragma once

#include "GameFiles.h"
#include "Jazz2/Formats/EpisodeFile.h"
#include "KeptFiles.h"

#include <span>
#include <string>
#include <vector>

namespace Carrotus::Jazz2
{
	struct FEpisode
	{
		std::string File;
		FEpisodeFile Content;
		/** As its file has it, wherever it stands in the list. */
		int32 Number = 0;
		bool bIsFinished = false;
		/** It has no levels of its own, but leads to all there are. */
		bool bIsHome = false;
		/** Can be played before the others are finished. */
		bool bIsFree = false;
	};

	/** All there are in a game's folder, one after another as they are played. */
	std::vector<FEpisode> ReadEpisodes(const FGameFolder& Folder, bool bIsForChristmas, const FFinishedEpisodes& Finished);
	std::vector<FEpisode> ReadEpisodes(const FGameFiles& Files, const FKeptFiles& Kept);

	/** An episode's or a level's name without the marks for its colours and for where a line ends, and without room at its end. */
	std::string PlainName(std::string Name);

	/** An episode has to wait until the one before it is finished; the first two stand open. */
	bool IsOpen(std::span<const FEpisode> Episodes, std::size_t Index);
}
