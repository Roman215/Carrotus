#include "Jazz2/Play/StepContext.h"

#include <algorithm>

namespace Carrotus::Jazz2
{
	namespace
	{
		/** Whole pixels of a place, rounded towards zero. */
		constexpr int32 Whole(int32 Place)
		{
			return Place / Pixel;
		}

		constexpr bool HangsOrLetsThrough(int32 Number)
		{
			return Number == Event::OneWay || Number == Event::Vine || Number == Event::Hook;
		}
	}

	int32 FStepContext::EventAt(int32 TileX, int32 TileY) const
	{
		// The last column and the last row are left out: an event there does nothing, as in the original.
		if (static_cast<uint32>(TileX) >= static_cast<uint32>(World.TileColumns() - 1) || static_cast<uint32>(TileY) >= static_cast<uint32>(World.TileRows() - 1))
		{
			return 0;
		}
		return static_cast<int32>(S.Events[static_cast<std::size_t>(TileY * World.TileColumns() + TileX)] & EventWord::NumberMask);
	}

	int32 FStepContext::EventParameter(int32 TileX, int32 TileY, int32 Shift, int32 Bits) const
	{
		if (static_cast<uint32>(TileX) >= static_cast<uint32>(World.TileColumns() - 1) || static_cast<uint32>(TileY) >= static_cast<uint32>(World.TileRows() - 1))
		{
			return 0;
		}
		const uint32 Word = S.Events[static_cast<std::size_t>(TileY * World.TileColumns() + TileX)] >> (EventWord::ParameterShift + Shift);
		const int32 Range = 1 << (Bits < 0 ? -Bits : Bits);
		const int32 Value = static_cast<int32>(Word & static_cast<uint32>(Range - 1));
		return Bits < 0 && (Value & Range / 2) != 0 ? Value - Range : Value;
	}

	void FStepContext::SetEvent(int32 TileX, int32 TileY, uint32 Word)
	{
		if (static_cast<uint32>(TileX) < static_cast<uint32>(World.TileColumns() - 1) && static_cast<uint32>(TileY) < static_cast<uint32>(World.TileRows() - 1))
		{
			S.Events[static_cast<std::size_t>(TileY * World.TileColumns() + TileX)] = Word;
		}
	}

	void FStepContext::FreeEvent(int32 TileX, int32 TileY, uint8 Number)
	{
		if (static_cast<uint32>(TileX) < static_cast<uint32>(World.TileColumns() - 1) && static_cast<uint32>(TileY) < static_cast<uint32>(World.TileRows() - 1))
		{
			uint32& Word = S.Events[static_cast<std::size_t>(TileY * World.TileColumns() + TileX)];
			Word = (Word & ~(EventWord::Awake | EventWord::NumberMask)) + Number;
		}
	}

	uint16 FStepContext::TileAt(int32 TileX, int32 TileY) const
	{
		const FLayer& Layer = World.Level.Layers[PlayLayer];
		const uint16 Group = Layer.Groups[static_cast<std::size_t>(TileY * Layer.GroupsAcross() + TileX / 4)];
		return S.Groups[Group][static_cast<std::size_t>(TileX % 4)];
	}

	uint16& FStepContext::TileCell(int32 TileX, int32 TileY)
	{
		const FLayer& Layer = World.Level.Layers[PlayLayer];
		const uint16 Group = Layer.Groups[static_cast<std::size_t>(TileY * Layer.GroupsAcross() + TileX / 4)];
		return S.Groups[Group][static_cast<std::size_t>(TileX % 4)];
	}

	int32 FStepContext::LastTileStep(uint16 Tile) const
	{
		const int32 Animated = Tile - World.Level.FirstAnimated;
		return Animated < 0 ? 0 : static_cast<int32>(S.TileCycles[static_cast<std::size_t>(Animated)].size()) - 1;
	}

	uint16 FStepContext::TileStep(uint16 Tile, int32 Step) const
	{
		const int32 Animated = Tile - World.Level.FirstAnimated;
		if (Animated < 0)
		{
			return 0;
		}
		const std::vector<uint16>& Cycle = S.TileCycles[static_cast<std::size_t>(Animated)];
		return Cycle[std::min(static_cast<std::size_t>(static_cast<uint32>(Step)), Cycle.size() - 1)];
	}

	uint32 FStepContext::SolidRow(uint16 Tile, int32 Row) const
	{
		const int32 Animated = (Tile & TileWord::NumberMask) - World.Level.FirstAnimated;
		if (Animated >= 0 && Animated < static_cast<int32>(S.TileCycles.size()))
		{
			Tile = static_cast<uint16>(S.TilesNow[static_cast<std::size_t>(Animated)] | (Tile & TileWord::Flipped));
		}
		return World.SolidRows[static_cast<std::size_t>(Tile & (TileWord::NumberMask | TileWord::Flipped)) * TileSize + static_cast<std::size_t>(Row)];
	}

	int32 FStepContext::TestPoint(int32 X, int32 Y)
	{
		const int32 Column = X >> 16;
		const int32 Row = Y >> 16;
		if (static_cast<uint32>(Column) >= static_cast<uint32>(World.TileColumns() * TileSize) || static_cast<uint32>(Row) >= static_cast<uint32>(World.TileRows() * TileSize))
		{
			return OutsideLevel;
		}
		const uint16 Tile = TileAt(Column / TileSize, Row / TileSize);
		if (Tile == 0)
		{
			return 0;
		}
		S.LastEvent = EventAt(Column / TileSize, Row / TileSize);
		return static_cast<int32>(SolidRow(Tile, Row % TileSize) >> (Column % TileSize) & 1);
	}

	int32 FStepContext::TestPointForShots(int32 X, int32 Y)
	{
		const int32 Column = Whole(X);
		const int32 Row = Whole(Y);
		if (static_cast<uint32>(Column) >= static_cast<uint32>(World.TileColumns() * TileSize) || static_cast<uint32>(Row) >= static_cast<uint32>(World.TileRows() * TileSize))
		{
			return OutsideLevel;
		}
		const uint16 Tile = TileAt(Column / TileSize, Row / TileSize);
		if (Tile == 0)
		{
			return 0;
		}
		S.LastEvent = EventAt(Column / TileSize, Row / TileSize);
		// A place less than a pixel left of the level's edge counts as its first pixel, but its bit is looked up as the last.
		return HangsOrLetsThrough(S.LastEvent) ? 0 : static_cast<int32>(SolidRow(Tile, Row % TileSize) >> ((X >> 16) & 31) & 1);
	}

	namespace
	{
		/** The part of a tile's row that Width pixels from its column First on cover. */
		constexpr uint32 Covered(int32 First, int32 End)
		{
			return (End >= TileSize - 1 ? 0xffffffffu : 0xffffffffu >> (TileSize - 1 - End)) & (0xffffffffu << First);
		}

		/** Looks at every tile a row of pixels lies in; Passes says of an event whether its tile counts as air. */
		template <typename FPasses>
		bool TestRowOf(FStepContext& C, int32 X, int32 Width, int32 Y, FPasses Passes)
		{
			const int32 TileY = Y / TileSize;
			if (TileY < 0 || TileY > C.World.TileRows() - 1)
			{
				return false;
			}
			const int32 Row = Y & (TileSize - 1);
			while (true)
			{
				const int32 First = X & (TileSize - 1);
				const int32 TileX = X / TileSize;
				uint16 Tile = 0;
				if (TileX >= 0 && TileX <= C.World.TileColumns() - 1)
				{
					Tile = C.TileAt(TileX, TileY);
					if (Tile != 0)
					{
						C.S.LastEvent = C.EventAt(TileX, TileY);
						Tile = Passes(C.S.LastEvent) ? static_cast<uint16>(0) : Tile;
					}
				}
				const int32 End = First + Width;
				if (Tile != 0 && (C.SolidRow(Tile, Row) & Covered(First, End)) != 0)
				{
					return true;
				}
				if (End <= TileSize)
				{
					return false;
				}
				Width = End - TileSize;
				X += TileSize - First;
			}
		}
	}

	bool FStepContext::TestRow(int32 X, int32 Width, int32 Y)
	{
		return TestRowOf(*this, X, Width, Y, [](int32) { return false; });
	}

	bool FStepContext::TestRowPastHangs(int32 X, int32 Width, int32 Y)
	{
		return TestRowOf(*this, X, Width, Y, [](int32 Number) { return Number == Event::Vine || Number == Event::Hook || Number == Event::VPole || Number == Event::WindLeft; });
	}

	int32 FStepContext::TestColumn(int32 X, int32 Y, int32 Height)
	{
		const int32 TileX = X / TileSize;
		if (TileX < 0 || TileX > World.TileColumns() - 1)
		{
			return 0;
		}
		uint16 Tile = 0;
		bool bLooks = true;
		for (int32 Row = Y;;)
		{
			if ((Row & (TileSize - 1)) == 0 || bLooks)
			{
				const int32 TileY = Row / TileSize;
				Tile = 0;
				if (TileY >= 0 && TileY <= World.TileRows() - 1)
				{
					Tile = TileAt(TileX, TileY);
					if (Tile != 0)
					{
						bLooks = false;
						S.LastEvent = EventAt(TileX, TileY);
					}
				}
			}
			const bool bSolid = Tile != 0 && (SolidRow(Tile, Row & (TileSize - 1)) >> (X & (TileSize - 1)) & 1) != 0;
			++Row;
			if (bSolid || Row > Y + Height)
			{
				return Row - Y;
			}
		}
	}
}
