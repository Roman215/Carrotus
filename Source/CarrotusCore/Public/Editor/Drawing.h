#pragma once

#include "Episodes/OwnLevel.h"
#include "Episodes/ThingSource.h"
#include "Foundation/Types.h"

#include <optional>
#include <string>
#include <vector>

namespace Carrotus::Jazz1
{
	struct FLevel;
}
namespace Carrotus::Jazz2
{
	struct FLevelFile;
}

namespace Carrotus::Editor
{
	/** A place in a layer, in tiles. */
	struct FCell
	{
		int32 X = 0;
		int32 Y = 0;

		bool operator==(const FCell&) const = default;
	};

	/** The tiles of a layer, row by row, and how it goes with the view. */
	struct FTileLayer
	{
		/** As fast as the view. */
		static constexpr int32 WithView = 0x10000;

		int32 Width = 0;
		int32 Height = 0;
		/** The length of a row in Tiles. Some layers that go on beside themselves are kept more than once in it. */
		int32 Across = 0;
		/** Each as the game writes it; none for a layer that is not there. */
		std::vector<uint32> Tiles;

		int32 SpeedX = WithView;
		int32 SpeedY = WithView;
		/** Moves by itself, and not with the view. */
		bool bMovesX = false;
		bool bMovesY = false;
		bool bRepeatsX = false;
		bool bRepeatsY = false;
		/** Its lower edge comes into sight with the level's. */
		bool bEndsWithView = false;

		bool IsThere() const { return !Tiles.empty(); }
		bool Has(FCell At) const { return IsThere() && At.X >= 0 && At.X < Width && At.Y >= 0 && At.Y < Height; }
		std::size_t PlaceOf(FCell At) const { return static_cast<std::size_t>(At.Y) * static_cast<std::size_t>(Across) + static_cast<std::size_t>(At.X); }
		uint32 At(FCell Cell) const { return Has(Cell) ? Tiles[PlaceOf(Cell)] : 0; }
	};

	/** What is said of a level as a whole. */
	struct FLevelSettings
	{
		Episodes::FLevelHead Head;
		std::string Music;
		/** Where one begins; nothing where things in the level say so. */
		std::optional<FCell> Start;
		/** How far down the water stands, in pixels; nothing for a dry level. */
		std::optional<int32> Water;
		/** The second game's: how light it is at first, and at the least. */
		int32 Light = 0;
		int32 LeastLight = 0;
		/** What its signs say, by the numbers things name them by. */
		std::vector<std::string> Texts;

		bool operator==(const FLevelSettings&) const = default;
	};

	/** A level as the editor works on it, whichever game it is built from. */
	struct FDrawing
	{
		std::vector<FTileLayer> Layers;
		/** The layer play goes on in. */
		std::size_t Play = 0;
		/** For each of its cells what stands there, as the game writes it; 0 for nothing. */
		std::vector<uint32> Things;
		/** What it was brought from other levels, by the numbers these things have in it. */
		Episodes::FThingSources Sources;
		FLevelSettings Settings;

		const FTileLayer& PlayLayer() const { return Layers[Play]; }
		std::size_t ThingPlace(FCell At) const { return static_cast<std::size_t>(At.Y) * static_cast<std::size_t>(PlayLayer().Width) + static_cast<std::size_t>(At.X); }
		uint32 ThingAt(FCell At) const { return PlayLayer().Has(At) ? Things[ThingPlace(At)] : 0; }
	};

	CARROTUSCORE_API FDrawing Draw(const Jazz1::FLevel& Level, const Episodes::FLevelHead& Head);
	CARROTUSCORE_API FDrawing Draw(const Jazz2::FLevelFile& Level, const Episodes::FLevelHead& Head);
	/** The other way. All that a drawing does not know of stays as the level has it. */
	CARROTUSCORE_API void PutInto(Jazz1::FLevel& Level, const FDrawing& Drawing);
	CARROTUSCORE_API void PutInto(Jazz2::FLevelFile& Level, const FDrawing& Drawing);
	/** What a layer had in the part that stays is still there, and things with it. A layer that was not there is empty then. */
	CARROTUSCORE_API void Resize(FDrawing& Drawing, std::size_t Layer, int32 Width, int32 Height);
}
