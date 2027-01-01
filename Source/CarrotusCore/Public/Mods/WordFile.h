#pragma once

#include "Foundation/Types.h"

#include <functional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace Carrotus::Mods
{
	class FModFiles;

	/** A text of a game's under the name it has in a file of words. */
	struct FNamedWord
	{
		std::string Name;
		std::string* Text = nullptr;
	};

	/**
	 * A text of a game's as a file has it, in quotation marks and UTF-8. The games' letters are those of Windows' western code page; a
	 * break of a line is `\n`, and what is no letter at all `\x1f`.
	 */
	CARROTUSCORE_API std::string Quoted(std::string_view Text);
	/** And back. The quotation marks may be missing. */
	CARROTUSCORE_API std::string Unquoted(std::string_view Text);
	/** All of a file, without the mark that some programs put before a text in UTF-8. */
	CARROTUSCORE_API std::string_view TextOf(std::span<const uint8> File);

	/** Words as a file has them, a line `name = "text"` for each. */
	CARROTUSCORE_API std::vector<uint8> WriteWords(std::string_view Heading, std::span<const FNamedWord> Words);

	/** Gives the words of a file to those that have a name in it; the others stay. */
	CARROTUSCORE_API void ReadWords(std::span<const uint8> File, std::span<const FNamedWord> Words);

	/** The lines of a file of words that are otherwise than in the game's; empty where there are none. */
	CARROTUSCORE_API std::vector<uint8> LinesOtherwise(std::span<const uint8> Game, std::span<const uint8> Own);

	/** Lays all files over them that there are for a name below `words`, one after another. */
	CARROTUSCORE_API void PutOver(const FModFiles& Mods, std::string_view Name, std::span<const FNamedWord> Words);
}
