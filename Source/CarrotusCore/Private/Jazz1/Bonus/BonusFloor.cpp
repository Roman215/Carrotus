#include "Jazz1/Bonus/BonusFloor.h"

#include "Jazz1/Sines.h"

namespace Carrotus::Jazz1
{
	namespace
	{
		constexpr uint32 PixelMask = 0x1fff;
		constexpr uint32 KnownSize = 256;
		/** From the edge of what is known to the player. */
		constexpr uint32 ToPlayer = KnownSize / 2;

		uint8 GroundPixel(const FBonusWorld& World, uint32 Column, uint32 Row)
		{
			const uint32 X = (Column - ToPlayer) & PixelMask;
			const uint32 Y = (Row - ToPlayer) & PixelMask;
			const uint8 Tile = World.Map.Tiles[Y / BonusTileSize * BonusMapSize + X / BonusTileSize];
			const std::size_t Pixel = Tile * FBonusGround::TilePixels + Y % BonusTileSize * BonusTileSize + X % BonusTileSize;
			return World.Ground.Tiles[static_cast<uint16>(Pixel)];
		}

		uint32 PixelOf(uint32 Place)
		{
			return Place >> 11 & PixelMask;
		}
	}

	void FBonusFloor::TakeColumn(const FBonusWorld& World, uint32 Column, uint32 FirstRow)
	{
		for (uint32 Row = FirstRow; Row < FirstRow + KnownSize; ++Row)
		{
			At(Column, Row) = GroundPixel(World, Column, Row);
		}
	}

	void FBonusFloor::TakeRow(const FBonusWorld& World, uint32 Row, uint32 FirstColumn)
	{
		for (uint32 Column = FirstColumn; Column < FirstColumn + KnownSize; ++Column)
		{
			At(Column, Row) = GroundPixel(World, Column, Row);
		}
	}

	void FBonusFloor::Begin(const FBonusWorld& World, const FBonusMoment& Now)
	{
		Around.assign(std::size_t{KnownSize} * KnownSize, 0);
		FirstX = PixelOf(Now.X);
		FirstY = PixelOf(Now.Y);
		// As always when the original goes to the right, its last column is not there yet.
		for (uint32 Column = 0; Column < KnownSize; ++Column)
		{
			TakeColumn(World, FirstX + Column - 1, FirstY);
		}
	}

	/** What comes into reach is taken a step too late by the original: the outermost line is always the one of before. */
	void FBonusFloor::Follow(const FBonusWorld& World, const FBonusMoment& Now)
	{
		const uint32 X = PixelOf(Now.X);
		const uint32 Y = PixelOf(Now.Y);
		const uint32 WayX = X < FirstX ? ~0u : 1u;
		while (FirstX != X)
		{
			TakeColumn(World, WayX == 1 ? FirstX + KnownSize - 1 : FirstX, Y);
			FirstX = (FirstX + WayX) & PixelMask;
		}
		const uint32 WayY = Y < FirstY ? ~0u : 1u;
		while (FirstY != Y)
		{
			TakeRow(World, WayY == 1 ? FirstY + KnownSize - 1 : FirstY, X);
			FirstY = (FirstY + WayY) & PixelMask;
		}
	}

	void FBonusFloor::Draw(FBonusPage& Page, const FBonusMoment& Now, EFloorDetail Detail, const FBonusWorld* Whole) const
	{
		const auto PixelAt = [this, Whole](uint32 X, uint32 Y)
		{ return Whole != nullptr ? GroundPixel(*Whole, X >> 8, Y >> 8) : Around[static_cast<std::size_t>((Y & 0xff00) | (X >> 8 & 0xff))]; };
		constexpr int32 RowCount = 84;
		constexpr int32 RowsBehindPlayer = 30;
		constexpr int32 CellsToMiddle = 40;
		constexpr int32 CellSize = 4;
		const int32 Sine = FullSine(Now.Angle * 2) / Now.Height;
		const int32 Cosine = FullSine((Now.Angle + FBonusState::AngleCount / 4) * 2) / Now.Height;
		const uint32 PlayerX = Now.X * 32 + (ToPlayer << 16);
		const uint32 PlayerY = Now.Y * 32 + (ToPlayer << 16);
		const int32 FirstCell = (Page.FirstColumn() - CellSize + 1) / CellSize;
		const int32 LastCell = (Page.SeenEnd() - 1) / CellSize;
		// How far the pixels of a cell look from its first, in quarters of the way to the next cell.
		const int32 Part = Detail == EFloorDetail::Ones ? 2 : Detail == EFloorDetail::Twos ? 1 : 0;
		for (int32 Index = 0; Index < RowCount; ++Index)
		{
			const int32 Distance = 0x104b0 / (0x1be - 5 * Index);
			const auto StepX = static_cast<int16>(Distance * Cosine >> 8);
			const auto StepY = static_cast<int16>(Distance * Sine >> 8);
			const uint32 AheadX = PlayerX + static_cast<uint32>(Distance * (Sine * (Index - RowsBehindPlayer)));
			const uint32 AheadY = PlayerY + static_cast<uint32>(Distance * (Cosine * (RowsBehindPlayer - Index)));
			uint32 X = (AheadX >> 8) + static_cast<uint32>((FirstCell - CellsToMiddle) * StepX);
			uint32 Y = (AheadY >> 8) + static_cast<uint32>((FirstCell - CellsToMiddle) * StepY);
			std::array<uint32, CellSize> AsideX{};
			std::array<uint32, CellSize> AsideY{};
			for (int32 Pixel = 0; Pixel < CellSize; ++Pixel)
			{
				const int32 Parts = Pixel >> (2 - Part);
				AsideX[static_cast<std::size_t>(Pixel)] = static_cast<uint32>(Parts * (StepX >> Part));
				AsideY[static_cast<std::size_t>(Pixel)] = static_cast<uint32>(Parts * (StepY >> Part));
			}
			uint8* To = Page.At(FirstCell * CellSize, FBonusPage::Height - 1 - Index);
			for (int32 Cell = FirstCell; Cell <= LastCell; ++Cell)
			{
				for (std::size_t Pixel = 0; Pixel < CellSize; ++Pixel)
				{
					*To++ = PixelAt(X + AsideX[Pixel], Y + AsideY[Pixel]);
				}
				X += static_cast<uint32>(int32{StepX});
				Y += static_cast<uint32>(int32{StepY});
			}
		}
	}
}
