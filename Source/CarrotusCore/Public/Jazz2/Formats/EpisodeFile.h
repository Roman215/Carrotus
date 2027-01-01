#pragma once

#include "Foundation/Result.h"
#include "Foundation/Types.h"

#include <span>
#include <string>
#include <vector>

namespace Carrotus::Jazz2
{
	struct FEpisodePicture
	{
		int32 Width = 0;
		int32 Height = 0;
		std::vector<uint8> Pixels;
	};

	struct FEpisodeFile
	{
		/** Where it stands among the others, and the number a finished one is remembered by. */
		int32 Order = 0;
		/** Said of all but the trial version's own. */
		bool bNeedsFullGame = false;
		std::string Name;
		std::string FirstLevel;
		FEpisodePicture Picture;
		FEpisodePicture Title;
		FEpisodePicture TitleUnlit;
	};

	CARROTUSCORE_API TResult<FEpisodeFile> ReadEpisodeFile(std::span<const uint8> Bytes);
}
