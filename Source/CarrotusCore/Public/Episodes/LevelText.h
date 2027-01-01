#pragma once

#include "Foundation/Types.h"

#include <functional>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace Carrotus::Episodes
{
	/**
	 * What the files of an own episode are written in: lines `name = "text"`, and below them sections that begin with their name in brackets.
	 * What the port does not know in one stays in it when it is written again.
	 */
	class FLevelText
	{
	public:
		FLevelText() = default;
		CARROTUSCORE_API explicit FLevelText(std::span<const uint8> File);

		/** Nothing where no line has the name. */
		CARROTUSCORE_API std::optional<std::string> Word(std::string_view Name) const;
		/** In the place of the line there is, or as a new one at the end. */
		CARROTUSCORE_API void SetWord(std::string_view Name, std::string Text);
		CARROTUSCORE_API void DropWord(std::string_view Name);

		/** Its lines; none where it is not there. */
		CARROTUSCORE_API std::string_view Section(std::string_view Name) const;
		/** One without lines goes. */
		CARROTUSCORE_API void SetSection(std::string_view Name, std::string Lines);

		CARROTUSCORE_API std::vector<uint8> Write(std::string_view Heading) const;

	private:
		using FEntries = std::vector<std::pair<std::string, std::string>>;

		FEntries Words;
		FEntries Sections;
	};

	/** How one kind of cell is written, as a word without blanks, and understood again. */
	struct FCellWords
	{
		std::function<std::string(uint32)> Say;
		std::function<std::optional<uint32>(std::string_view)> Read;
	};

	/**
	 * The cells of a layer that are not as they were, row by row: `12: .*40 7 8*3` is row 12, whose first forty are as they were, then
	 * a cell 7 and three times 8.
	 */
	CARROTUSCORE_API std::string WriteCells(int32 Width, std::span<const uint32> Was, std::span<const uint32> Is, const FCellWords& Words);

	/** Lays them over a layer. How many could not be read, or lie outside it: these stay as they were. */
	CARROTUSCORE_API int32 ReadCells(std::string_view Lines, int32 Width, std::span<uint32> Cells, const FCellWords& Words);
}
