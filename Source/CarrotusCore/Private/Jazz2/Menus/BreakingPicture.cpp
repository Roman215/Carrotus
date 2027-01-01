#include "BreakingPicture.h"

#include "Foundation/FixedSine.h"
#include "Jazz2/Picture/ViewContext.h"
#include "Jazz2/Play/StepContext.h"

#include <algorithm>
#include <limits>

namespace Carrotus::Jazz2
{
	namespace
	{
		/** What the pieces fly over, however large the screen is. */
		constexpr int32 FieldWidth = 640;
		constexpr int32 FieldHeight = 400;
		constexpr int32 PictureCount = 0x13;
		/** The pieces show the next picture for so many pictures before they come to rest. */
		constexpr int32 NextFor = 10;

		/** A corner as the screen has it, X as finely as the texture's places. */
		struct FPoint
		{
			int32 X = 0;
			int32 Row = 0;
			int32 U = 0;
			int32 V = 0;
		};

		/** One of the two sides on which a piece is filled from its highest corner down. */
		struct FSide
		{
			/** The next corner is so many further on. */
			std::size_t Way;
			std::size_t Corner;
			int32 LastRow = std::numeric_limits<int32>::min();
			FPoint Now{};
			FPoint Step{};
		};
	}

	std::array<FBreakingPicture::FPiece, FBreakingPicture::PieceCount> FBreakingPicture::Cut()
	{
		constexpr int32 Half = 8;
		constexpr int32 LeftOfField = 157;
		constexpr int32 TopOfField = 125;
		std::array<FPiece, PieceCount> Cut;
		for (int32 Index = 0; Index < static_cast<int32>(PieceCount); ++Index)
		{
			const int32 X = Index % Columns * Half;
			const int32 Y = Half + Index / Columns * 2 * Half;
			FPiece& Piece = Cut[static_cast<std::size_t>(Index)];
			Piece.X = (X + LeftOfField) * Pixel;
			Piece.Y = (Y + TopOfField) * Pixel;
			// They stand on their tip and on their side in turn.
			const bool bOnTip = Index % 2 == 0;
			const std::array<std::array<int32, 3>, 3> Corners = bOnTip ? std::array<std::array<int32, 3>, 3>{{{-Half, -Half, 0}, {Half, -Half, 2 * Half}, {0, Half + 1, Half}}} : std::array<std::array<int32, 3>, 3>{{{0, -Half, Half}, {Half, Half + 1, 2 * Half}, {-Half, Half + 1, 0}}};
			for (std::size_t Number = 0; Number < Corners.size(); ++Number)
			{
				const auto& [FromX, FromY, U] = Corners[Number];
				Piece.Corners[Number] = {FromX * Pixel, FromY * Pixel, (X + U) * Pixel, (Y + FromY) * Pixel};
			}
		}
		return Cut;
	}

	void FBreakingPicture::Paint(const FPlainPicture& Picture, FTexture& Texture)
	{
		constexpr int32 MiddleX = 0x40;
		constexpr int32 MiddleY = 0xb0;
		Texture.fill(0);
		for (int32 Row = 0; Row < Picture.Height; ++Row)
		{
			for (int32 Column = 0; Column < Picture.Width; ++Column)
			{
				const uint8 Found = Picture.Pixels[static_cast<std::size_t>(Row * Picture.Width + Column)];
				const int32 X = MiddleX + Picture.HotX + Column;
				const int32 Y = MiddleY + Picture.HotY + Row;
				if (Found != 0 && X >= 0 && X < Side && Y >= 0 && Y < Side)
				{
					Texture[static_cast<std::size_t>(Y * Side + X)] = Found;
				}
			}
		}
	}

	/** Each flies to one that stands as it does, and none to where another does; the first stays where it is. */
	std::array<std::size_t, FBreakingPicture::PieceCount> FBreakingPicture::FindGoals(uint32 Dice)
	{
		std::array<std::size_t, PieceCount> Goals{};
		std::array<bool, PieceCount> Taken{true};
		for (std::size_t Index = 1; Index < PieceCount; ++Index)
		{
			std::size_t Goal = 0;
			do
			{
				Goal = (static_cast<std::size_t>(ThrowLibraryDice(Dice)) % PieceCount & ~std::size_t{1}) + Index % 2;
			} while (Taken[Goal]);
			Taken[Goal] = true;
			Goals[Index] = Goal;
		}
		return Goals;
	}

	void FBreakingPicture::Begin(const FPlainPicture& From, const FPlainPicture& To, FRandomNumbers& Luck, uint32 Dice)
	{
		constexpr int32 LeastLasting = 15;
		constexpr int32 WholeTurn = 0x400;
		Paint(From, Before);
		Paint(To, Next);
		const std::array<FPiece, PieceCount> Rest = Cut();
		const std::array<std::size_t, PieceCount> Goals = FindGoals(Dice);
		Pieces.assign(Rest.begin(), Rest.end());
		for (std::size_t Index = 0; Index < PieceCount; ++Index)
		{
			FPiece& Piece = Pieces[Index];
			const FPiece& Goal = Rest[Goals[Index]];
			Piece.Lasts = LeastLasting + static_cast<int32>(Luck.Next() & 7);
			Piece.SpeedX = (Goal.X - Piece.X) / Piece.Lasts;
			Piece.SpeedY = (Goal.Y - Piece.Y) / Piece.Lasts;
			Piece.AngleSpeed = WholeTurn / Piece.Lasts;
			for (std::size_t Number = 0; Number < Piece.Corners.size(); ++Number)
			{
				Piece.Corners[Number].NextU = Goal.Corners[Number].U;
				Piece.Corners[Number].NextV = Goal.Corners[Number].V;
			}
		}
		PicturesLeft = PictureCount + 1;
	}

	void FBreakingPicture::Move(FPiece& Piece)
	{
		if (Piece.Flown >= Piece.Lasts)
		{
			return;
		}
		Piece.X += Piece.SpeedX;
		Piece.Y += Piece.SpeedY;
		Piece.Angle += Piece.AngleSpeed;
		++Piece.Flown;
		if (Piece.Flown == Piece.Lasts - NextFor)
		{
			for (FCorner& Corner : Piece.Corners)
			{
				Corner.U = Corner.NextU;
				Corner.V = Corner.NextV;
			}
			Piece.bHasNext = true;
		}
		if (Piece.Flown >= Piece.Lasts)
		{
			Piece.Angle = 0;
		}
	}

	void FBreakingPicture::Fill(const FPiece& Piece, int32 Width, int32 Height, std::vector<uint8>& Pixels) const
	{
		constexpr int32 Part = 256;
		const int32 Sine = Carrotus::Sine(Piece.Angle);
		const int32 Cosine = Carrotus::Cosine(Piece.Angle);
		std::array<FPoint, 3> Points;
		for (std::size_t Number = 0; Number < Points.size(); ++Number)
		{
			const FCorner& Corner = Piece.Corners[Number];
			const int32 X = (Corner.X * (Cosine / Part) + Corner.Y * (Sine / Part)) / Part + Piece.X;
			const int32 Y = (Corner.Y * (Cosine / Part) - Corner.X * (Sine / Part)) / Part + Piece.Y;
			Points[Number] = {X / Part * (Width * Part / FieldWidth), Y / Part * (Height * Part / FieldHeight) / Pixel, Corner.U, Corner.V};
		}
		const auto [Highest, Lowest] = std::ranges::minmax(Points, {}, &FPoint::Row);
		const auto First = static_cast<std::size_t>(std::ranges::find(Points, Highest.Row, &FPoint::Row) - Points.begin());
		// Along a row the texture goes on as the piece has turned.
		const int32 StepU = Cosine * FieldWidth / Width;
		const int32 StepV = Sine * FieldWidth / Width;
		const FTexture& Texture = Piece.bHasNext ? Next : Before;
		std::array<FSide, 2> Sides{FSide{2, First}, FSide{1, First}};
		for (int32 Row = Highest.Row; Row < std::min(Lowest.Row, Height); ++Row)
		{
			for (FSide& Each : Sides)
			{
				if (Each.LastRow < Row)
				{
					const FPoint& From = Points[Each.Corner];
					Each.Corner = (Each.Corner + Each.Way) % Points.size();
					const FPoint& To = Points[Each.Corner];
					Each.Now = From;
					Each.LastRow = To.Row;
					if (const int32 Down = To.Row - Row; Down > 0)
					{
						Each.Step = {(To.X - From.X) / Down, 0, (To.U - From.U) / Down, (To.V - From.V) / Down};
					}
				}
			}
			const FPoint& Left = Sides.front().Now;
			const int32 From = Left.X >> 16;
			const int32 End = std::min(Sides.back().Now.X >> 16, Width);
			for (int32 X = std::max(From, 0); Row >= 0 && X < End; ++X)
			{
				const int32 U = (Left.U + (X - From) * StepU) >> 16 & (Side - 1);
				const int32 V = (Left.V + (X - From) * StepV) >> 16 & (Side - 1);
				if (const uint8 Found = Texture[static_cast<std::size_t>(V * Side + U)]; Found != 0)
				{
					Pixels[static_cast<std::size_t>(Row * Width + X)] = Found;
				}
			}
			for (FSide& Each : Sides)
			{
				Each.Now.X += Each.Step.X;
				Each.Now.U += Each.Step.U;
				Each.Now.V += Each.Step.V;
			}
		}
	}

	FFrameItem* FBreakingPicture::Step(const FDrawContext& C)
	{
		--PicturesLeft;
		const int32 Height = C.Window.Height;
		const int32 Width = Height * 4 / 3;
		std::vector<uint8> Pixels(static_cast<std::size_t>(Width) * static_cast<std::size_t>(Height));
		for (FPiece& Piece : Pieces)
		{
			Move(Piece);
			Fill(Piece, Width, Height, Pixels);
		}
		const FSheetPicture Picture = C.Images.AddOfStep(Width, Height, Pixels, 0);
		if (Picture.Image == FFrameItem::None)
		{
			return nullptr;
		}
		FFrameItem& Item = C.Add(ViewLayer::Screen, Picture);
		// It stands a third of the way across, where the picture itself does.
		Item.X = (C.Window.Width - Width) / 3 * Pixel;
		return &Item;
	}
}
