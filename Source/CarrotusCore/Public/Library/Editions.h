#pragma once

#include "Foundation/Types.h"

#include <cstdint>
#include <span>
#include <string_view>

namespace Carrotus
{
	/** The two games, each with a program, files and rules of its own. */
	enum class EGame : uint8
	{
		Jazz1,
		Jazz2,
	};

	/** What a player can own and choose to play, in the order of release: each a program with its own levels. */
	enum class EEdition : uint8
	{
		Jazz1,
		HolidayHare95,
		Jazz2,
		ChristmasChronicles,
	};

	inline constexpr int32 EditionCount = 4;

	/** What the port knows of an edition before it has seen a copy. */
	struct FEdition
	{
		EEdition Id;
		EGame Game;
		/** What the settings and the saves know it by. */
		std::string_view Key;
		std::string_view Title;
		std::string_view Version;
		/** The number GOG sells it under; two editions sold together share one. */
		std::string_view GogProduct;
		/** Its program as released, whatever the file is called. */
		std::uintmax_t ProgramSize;
		std::string_view ProgramSha1;
		/** Files beside the program without which it cannot be played. */
		std::span<const std::string_view> Files;
	};

	CARROTUSCORE_API std::span<const FEdition> KnownEditions();
	CARROTUSCORE_API const FEdition& EditionOf(EEdition Id);
	/** The edition a key names; none for a key the port does not know. */
	CARROTUSCORE_API const FEdition* FindEdition(std::string_view Key);
}
