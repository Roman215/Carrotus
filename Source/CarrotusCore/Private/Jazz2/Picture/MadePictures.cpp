#include "Jazz2/Picture/MadePictures.h"
#include "Jazz2/Play/StepContext.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace Carrotus::Jazz2
{
	namespace
	{
		/** A corner of a turned picture: where it comes to lie, and which of the picture's pixels it is, all in 65536ths. */
		struct FCorner
		{
			int32 X = 0;
			int32 Y = 0;
			int32 U = 0;
			int32 V = 0;
		};

		/** An edge of the turned picture on its way down from corner to corner. */
		struct FEdge
		{
			int32 Corner = 0;
			int32 EndsAt = 0;
			FCorner Now;
			FCorner Step;

			/** Goes on to the next corner once a row lies below the last one, by one a row. */
			void ReachRow(const std::array<FCorner, 4>& Corners, int32 Row, int32 Way)
			{
				if (EndsAt >= Row)
				{
					return;
				}
				const FCorner& From = Corners[static_cast<std::size_t>(Corner)];
				Corner = (Corner + Way) & 3;
				const FCorner& To = Corners[static_cast<std::size_t>(Corner)];
				EndsAt = To.Y >> 16;
				Now = From;
				if (const int32 Rows = EndsAt - Row; Rows > 0)
				{
					Step = {(To.X - From.X) / Rows, 0, (To.U - From.U) / Rows, (To.V - From.V) / Rows};
				}
			}

			void GoDown()
			{
				Now.X += Step.X;
				Now.U += Step.U;
				Now.V += Step.V;
			}
		};
	}

	FMadePicture MakeTurned(const FAnimationBank& Bank, FPlayImages& Images, int32 Number, int32 Turn, int32 Size)
	{
		const FLoadedFrame& Frame = Bank.Drawn(Number);
		const FSheetPicture& Picture = Images.Sprite(Number);
		if (Size <= 0 || Picture.Image == FFrameItem::None)
		{
			return {};
		}
		constexpr int32 Whole = 0x100;
		const int32 Scale = Size * 4;
		const int32 Across = Cosine(Turn * 4) * Whole / Scale;
		const int32 Down = Sine(Turn * 4) * Whole / Scale;
		const auto CornerAt = [&](int32 U, int32 V)
		{
			const int32 X = Frame.Hot.X + U;
			const int32 Y = Frame.Hot.Y + V;
			return FCorner{Y * Down + X * Across, Y * Across - X * Down, U * Pixel, V * Pixel};
		};
		const int32 LastU = Frame.Width - 1;
		const int32 LastV = Frame.Height - 1;
		const std::array<FCorner, 4> Corners{CornerAt(0, 0), CornerAt(LastU, 0), CornerAt(LastU, LastV), CornerAt(0, LastV)};
		const auto [TopOne, BottomOne] = std::ranges::minmax_element(Corners, {}, &FCorner::Y);
		const auto [LeftOne, RightOne] = std::ranges::minmax_element(Corners, {}, &FCorner::X);
		const int32 Top = TopOne->Y >> 16;
		const int32 Left = LeftOne->X >> 16;
		const int32 Width = (RightOne->X >> 16) - Left + 1;
		const int32 Height = (BottomOne->Y >> 16) - Top;
		if (Height <= 0)
		{
			return {};
		}
		std::vector<uint8> Pixels(static_cast<std::size_t>(Width) * static_cast<std::size_t>(Height), Picture.Ink.ClearFrom);
		const int32 StepU = Cosine(Turn * 4) * Scale / Whole;
		const int32 StepV = Sine(Turn * 4) * Scale / Whole;
		const auto First = static_cast<int32>(std::ranges::find(Corners, TopOne->Y, &FCorner::Y) - Corners.begin());
		FEdge LeftEdge{First, Top - 1, {}, {}};
		FEdge RightEdge{First, Top - 1, {}, {}};
		for (int32 Row = Top; Row < Top + Height; ++Row)
		{
			LeftEdge.ReachRow(Corners, Row, -1);
			RightEdge.ReachRow(Corners, Row, 1);
			const int32 From = LeftEdge.Now.X >> 16;
			FCorner Place = LeftEdge.Now;
			for (int32 Column = From; Column < RightEdge.Now.X >> 16; ++Column)
			{
				const int32 U = Place.U >> 16 & 0x7f;
				const int32 V = std::max(Place.V, 0) >> 16;
				if (U < Frame.Width && V < Frame.Height && Column >= Left && Column < Left + Width)
				{
					Pixels[static_cast<std::size_t>((Row - Top) * Width + Column - Left)] = Images.At(Picture, U, V);
				}
				Place.U += StepU;
				Place.V += StepV;
			}
			LeftEdge.GoDown();
			RightEdge.GoDown();
		}
		return {Images.AddOfStep(Width, Height, Pixels, Picture.Ink.ClearFrom), Left, Top};
	}

	FMadePicture MakeScaled(const FAnimationBank& Bank, FPlayImages& Images, int32 Number, int32 Size)
	{
		return MakeStretched(Bank, Images, Number, {Size, 0x20}, {Size, 0x20});
	}

	FStretchedPixels StretchPixels(const FImageSheet& Sheet, const FSheetPicture& Picture, const FLoadedFrame& Frame, FStretch Across, FStretch Down)
	{
		const int32 Width = Across(Frame.Width);
		const int32 Height = Down(Frame.Height);
		if (Picture.Image == FFrameItem::None || Width <= 0 || Height <= 0)
		{
			return {};
		}
		FStretchedPixels Made{Width, Height, std::vector<uint8>(static_cast<std::size_t>(Width) * static_cast<std::size_t>(Height))};
		const FImageSheet::FPlace& Place = Sheet.Place(Picture.Image);
		const int32 StepU = Frame.Width * Pixel / Width;
		const int32 StepV = Frame.Height * Pixel / Height;
		for (int32 Row = 0; Row < Height; ++Row)
		{
			for (int32 Column = 0; Column < Width; ++Column)
			{
				Made.Pixels[static_cast<std::size_t>(Row * Width + Column)] = Sheet.At(Place.X + (Column * StepU >> 16), Place.Y + (Row * StepV >> 16));
			}
		}
		return Made;
	}

	FMadePicture MakeStretched(const FAnimationBank& Bank, FPlayImages& Images, int32 Number, FStretch Across, FStretch Down)
	{
		const FLoadedFrame& Frame = Bank.Drawn(Number);
		const FSheetPicture& Picture = Images.Sprite(Number);
		const FStretchedPixels Made = StretchPixels(Images.Sheet(), Picture, Frame, Across, Down);
		if (Made.Pixels.empty())
		{
			return {};
		}
		return {Images.AddOfStep(Made.Width, Made.Height, Made.Pixels, Picture.Ink.ClearFrom), Across(Frame.Hot.X), Down(Frame.Hot.Y)};
	}

	FMadePicture MakeFrozen(const FAnimationBank& Bank, FPlayImages& Images, const FColourSet& Colours, int32 Number, bool bMirrored)
	{
		constexpr int32 Reach = 3;
		const FLoadedFrame& Frame = Bank.Drawn(Number);
		const FSheetPicture& Picture = Images.Sprite(Number);
		if (Picture.Image == FFrameItem::None)
		{
			return {};
		}
		const int32 Width = Frame.Width;
		const int32 Height = Frame.Height;
		const auto BrightAt = [&](int32 X, int32 Y)
		{
			// Mirrored, everything lies one pixel further right, and what would be beyond the edge begins the next row.
			const bool bFromLastRow = bMirrored && X == 0;
			if (bFromLastRow && Y == 0)
			{
				return Brightness(Colours[0]);
			}
			const uint8 Found = Images.At(Picture, bFromLastRow ? 0 : bMirrored ? Width - X : X, bFromLastRow ? Y - 1 : Y);
			return Brightness(Colours[Picture.Ink.IsClear(Found) ? 0 : Found]);
		};
		std::vector<uint8> Pixels(static_cast<std::size_t>(Width) * static_cast<std::size_t>(Height));
		for (int32 Y = 0; Y < Height; ++Y)
		{
			for (int32 X = 0; X < Width; ++X)
			{
				int32 Sum = Y > Reach ? BrightAt(X, Y - Reach) : 0;
				Sum += X > Reach ? BrightAt(X - Reach, Y) : 0;
				Sum += X < Width - Reach ? BrightAt(X + Reach, Y) : 0;
				Sum += Y < Height - Reach ? BrightAt(X, Y + Reach) : 0;
				Pixels[static_cast<std::size_t>(Y * Width + X)] = static_cast<uint8>(Sum / 4);
			}
		}
		return {Images.AddOfStep(Width, Height, Pixels, 0), bMirrored ? -Frame.Hot.X - Width : int32{Frame.Hot.X}, Frame.Hot.Y};
	}
}
