#pragma once

#include "Foundation/Types.h"

#include <cstddef>
#include <span>
#include <string>

namespace Carrotus::Jazz1
{
	/** The parts of the game's program by their places in its table. */
	namespace ProgramSegment
	{
		/** Stands for the one with the data, whose number the program's header knows. */
		inline constexpr std::size_t Data = 0;
		inline constexpr std::size_t Menus = 2;
		inline constexpr std::size_t Bonus = 3;
		inline constexpr std::size_t Travels = 4;
		inline constexpr std::size_t Play = 5;
	}

	/** One of the program's segments; empty where the file is no such program. */
	std::span<const uint8> FindProgramSegment(std::span<const uint8> Program, std::size_t Number);

	/** A word kept as its length and its letters; empty where the segment ends before it does. */
	std::string ReadProgramWord(std::span<const uint8> Segment, std::size_t Offset);
}
