#pragma once

#include "Episodes/OwnLevel.h"
#include "Foundation/Types.h"

#include <map>
#include <optional>
#include <string>
#include <string_view>

namespace Carrotus::Episodes
{
	/** A thing of the first game by the level that has it, and the number it has there. */
	struct FThingSource
	{
		FGameLevel Level;
		int32 Number = 0;

		bool operator==(const FThingSource&) const = default;
	};

	/** `jazz1/level2.000/45`; nothing for a text that names none. */
	CARROTUSCORE_API std::optional<FThingSource> ReadSource(std::string_view Text);
	CARROTUSCORE_API std::string WriteSource(const FThingSource& Source);

	/** What a level was brought from others, by the numbers it has for them: all of these are beyond those of its own things. */
	using FThingSources = std::map<uint32, FThingSource>;
	inline constexpr uint32 FirstBroughtThing = 128;
	inline constexpr uint32 LastBroughtThing = 255;

	/** What a level of the first game has from the second is written into its cells as that game's word for it, with this bit, which it has nowhere else. */
	inline constexpr uint32 OtherGameMark = 0x800;
	constexpr bool IsOfSecondGame(uint32 Cell) { return (Cell & OtherGameMark) != 0; }
	/** What one of the second has from the first is written into its cells as the number of its source, with the same bit: there it is only set while play goes on. */
	constexpr bool IsOfFirstGame(uint32 Cell) { return (Cell & OtherGameMark) != 0; }
	/** What it is, without all that its word says of it: the same for every one of a kind. */
	constexpr uint32 KindOfCell(uint32 Cell)
	{
		constexpr uint32 NumberMask = 0xff;
		return IsOfSecondGame(Cell) ? Cell & (OtherGameMark | NumberMask) : Cell;
	}

	/** How a level of this game writes one that it names the source of into its cells, and back; nothing for a cell that has something else. */
	constexpr uint32 CellOfSource(uint32 Number, EGame Game) { return Game == EGame::Jazz2 ? Number | OtherGameMark : Number; }
	constexpr std::optional<uint32> SourceIn(uint32 Cell, EGame Game)
	{
		const uint32 Number = Cell & ~(Game == EGame::Jazz2 ? OtherGameMark : 0);
		const bool bIsNamed = Number >= FirstBroughtThing && Number <= LastBroughtThing && Cell == CellOfSource(Number, Game);
		return bIsNamed ? std::optional(Number) : std::nullopt;
	}

	/** Its lines are `thing.128 = "jazz1/level2.000/45"`. */
	CARROTUSCORE_API FThingSources ReadSources(const FLevelText& Text);
	CARROTUSCORE_API void WriteSources(const FThingSources& Sources, FLevelText& Text);
}
