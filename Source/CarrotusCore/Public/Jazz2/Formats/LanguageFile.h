#pragma once

#include "Foundation/Result.h"
#include "Foundation/Types.h"

#include <array>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace Carrotus::Jazz2
{
	/** The game's words in one language, in the letters of Windows' western code page. */
	struct FLanguageFile
	{
		static constexpr std::size_t TextCount = 328;

		/** The help texts a level has in this language; the others keep what the level's own file says. */
		struct FLevelTexts
		{
			/** The level's file name in capitals, without its ending. */
			std::string Level;
			std::vector<std::pair<uint8, std::string>> Texts;
		};

		std::array<std::string, TextCount> Texts;
		std::vector<FLevelTexts> Levels;
	};

	CARROTUSCORE_API TResult<FLanguageFile> ReadLanguageFile(std::span<const uint8> Bytes);
}
