#pragma once

#include "Foundation/Colour.h"
#include "Foundation/Types.h"
#include "Library/Editions.h"

#include <array>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace Carrotus::Editor
{
	/** A picture in the numbers of its kit's colours, by where it lies from the upper left corner of a cell. */
	struct FKitPicture
	{
		int32 X = 0;
		int32 Y = 0;
		int32 Width = 0;
		int32 Height = 0;
		/** Row by row. */
		std::vector<uint8> Pixels;
		/** The number that is nothing, where there is one. */
		std::optional<uint8> Clear;

		bool IsThere() const { return !Pixels.empty(); }
	};

	/** What a level can be built of. */
	struct FKitTile
	{
		static constexpr int32 Size = 32;

		FKitPicture Picture;
		/** What stops those who walk into it: a bit for each pixel, the lowest at the left. */
		std::array<uint32, Size> Solid{};
		/** Nothing is seen of it. */
		bool bIsBlank = false;
	};

	/** The kinds of things, the same for both games. */
	enum class EThingGroup : uint8
	{
		Enemies,
		Goodies,
		Weapons,
		Objects,
		Signs,
		Zones,
		Scenery,
	};
	inline constexpr std::array<std::string_view, 7> ThingGroupNames{"Enemies", "Goodies", "Weapons", "Objects", "Signs", "Zones", "Scenery"};

	/** Something that can be said of a thing: so many bits of its word. */
	struct FThingNumber
	{
		std::string Name;
		int32 Shift = 0;
		int32 Bits = 0;
		bool bSigned = false;
		/** What its values mean, where they are no mere numbers. */
		std::vector<std::string> Meanings;

		CARROTUSCORE_API int32 In(uint32 Thing) const;
		/** The same thing with another value, or the nearest there can be. */
		CARROTUSCORE_API uint32 Put(uint32 Thing, int32 Value) const;
		CARROTUSCORE_API int32 Least() const;
		CARROTUSCORE_API int32 Most() const;
	};

	/** One of the things that can stand in a level. */
	struct FThingKind
	{
		/** As a cell of the level has it, without what can be said of it. */
		uint32 Number = 0;
		std::string Name;
		EThingGroup Group = EThingGroup::Objects;
		/** Two short words, for things that have no picture. */
		std::array<std::string, 2> Label;
		/** Such as when it is there; empty for most. */
		std::string Note;
		std::vector<FThingNumber> Numbers;
		/** What is said of it where it is painted first, for those that do nothing as long as nothing is said of them. */
		uint32 Usual = 0;
		FKitPicture Picture;
		/** What the picture's numbers stand for, where that is not what its kit has for them. */
		std::shared_ptr<const FColourSet> Colours;
	};

	/** All that a level can be painted with: the tiles and things of the one it takes after. */
	struct FKit
	{
		EGame Game = EGame::Jazz1;
		FColourSet Colours{};
		/** What is behind everything, from the top of a level to its bottom. */
		FColourSet Sky{};
		/** The first game's, where it is another one: the number of what is behind tiles whose words ask for it. */
		std::optional<uint8> DarkSky;
		/** The tile that is nothing. */
		uint32 Air = 0;
		/** By their numbers. Those from Painted up to FirstAnimated are none. */
		std::vector<FKitTile> Tiles;
		int32 Painted = 0;
		int32 FirstAnimated = 0;
		/** In the order they are to be shown in: by their groups, and there as the game has them. */
		std::vector<FThingKind> Things;
		/** What the level was brought from others. Of two with the same number the one that came last is it. */
		std::vector<std::shared_ptr<const FThingKind>> Brought;

		/** The parts of a tile's word. */
		CARROTUSCORE_API int32 NumberOf(uint32 Tile) const;
		CARROTUSCORE_API bool IsFlipped(uint32 Tile) const;
		/** The same tile with left and right swapped; as it is in the first game, which has no such tiles. */
		CARROTUSCORE_API uint32 Flipped(uint32 Tile) const;
		/** Its picture; none for a number there is no tile of. */
		CARROTUSCORE_API const FKitTile* TileOf(uint32 Tile) const;
		/** What a cell's thing is; nothing for one that the kit does not know. */
		CARROTUSCORE_API const FThingKind* KindOf(uint32 Thing) const;
		/** In each group those that are seen come before those that only have a name. */
		void SortThings();
	};
}
