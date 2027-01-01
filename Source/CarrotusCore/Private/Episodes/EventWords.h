#pragma once

#include "CellWords.h"
#include "Episodes/LevelText.h"

namespace Carrotus::Episodes
{
	/** Before a word as the game's file has it, for the few that cannot be said otherwise. */
	inline constexpr char RawSign = 'x';
	inline constexpr int32 Hexadecimal = 16;

	inline std::optional<uint32> RawIn(std::string_view Text)
	{
		return Text.starts_with(RawSign) ? NumberUpTo(Text.substr(1), ~0u, Hexadecimal) : std::nullopt;
	}

	/** The things of the second game: `45`, then what applies: `~2` the difficulty it is for, `!` for one that shines, `:1a3` its own numbers. `@130` is what a level has from the first, by the number of its source. */
	FCellWords SecondEventWords();
	/** The things of the first game, which are numbers, and after an `@` those that a level has from the second. */
	FCellWords FirstEventWords();
}
