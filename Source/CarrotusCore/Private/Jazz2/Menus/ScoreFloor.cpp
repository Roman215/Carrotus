#include "ScoreFloor.h"

#include "Jazz2/Picture/ViewContext.h"
#include "Jazz2/Play/StepContext.h"

#include <algorithm>

namespace Carrotus::Jazz2
{
	namespace
	{
		constexpr int32 LargeLetters = 0;
		constexpr int32 SmallLetters = 1;
		constexpr int32 SpaceWidth = 7;
		/** The farthest rows of the floor are dark, and coarser than the others. */
		constexpr int32 DarkRows = 64;
		constexpr int32 RowsOfShade = 2;

		const FLoadedFrame* LetterOf(const FDrawContext& C, int32 Animation, char Letter)
		{
			if (Letter <= ' ')
			{
				return nullptr;
			}
			const FLoadedFrame& Frame = C.Bank.Drawn(C.Bank.Animation(C.Bank.First(AnimationSet::MenuFont) + Animation).FirstFrame + static_cast<uint8>(Letter) - ' ');
			return Frame.Width > 0 ? &Frame : nullptr;
		}

		struct FExtent
		{
			int32 Width = 0;
			/** So many letters have room. */
			std::size_t Letters = 0;
		};

		/** How wide a text is, and how far its last letter reaches into the next one's room. */
		FExtent ExtentOf(const FDrawContext& C, int32 Animation, std::string_view Text, int32 Closer, int32 Room)
		{
			FExtent Extent;
			int32 Overhang = 0;
			for (; Extent.Letters < Text.size(); ++Extent.Letters)
			{
				const FLoadedFrame* const Frame = LetterOf(C, Animation, Text[Extent.Letters]);
				const int32 Wider = Extent.Width + (Frame != nullptr ? Frame->Width - Closer : SpaceWidth);
				Overhang = Frame != nullptr ? Frame->Hot.X : Overhang;
				if (Frame != nullptr && Wider > Room)
				{
					break;
				}
				Extent.Width = Wider;
			}
			Extent.Width += Overhang;
			return Extent;
		}

		int32 Between(int32 From, int32 To, int32 Part)
		{
			return From + (To - From) * Part / 16;
		}
	}

	void FScoreFloor::WriteLetters(const FDrawContext& C, int32 Animation, std::string_view Text, int32 X, int32 Row, int32 Closer)
	{
		const int32 FirstFrame = C.Bank.Animation(C.Bank.First(AnimationSet::MenuFont) + Animation).FirstFrame;
		for (const char Letter : Text)
		{
			const FLoadedFrame* const Frame = LetterOf(C, Animation, Letter);
			if (Frame == nullptr)
			{
				X += SpaceWidth;
				continue;
			}
			const FSheetPicture& Picture = C.Images.Sprite(FirstFrame + static_cast<uint8>(Letter) - ' ');
			for (int32 Place = 0; Place < Frame->Width * Frame->Height; ++Place)
			{
				const int32 Column = X + Frame->Hot.X + Place % Frame->Width;
				const int32 To = Row + Frame->Hot.Y + Place / Frame->Width;
				const uint8 Found = C.Images.At(Picture, Place % Frame->Width, Place / Frame->Width);
				if (!Picture.Ink.IsClear(Found) && Column >= 0 && Column < Side && To >= 0 && To < RowCount)
				{
					Shades[static_cast<std::size_t>(To * Side + Column)] = static_cast<uint8>(Found & 0xf);
				}
			}
			X += Frame->Width - Closer;
		}
	}

	void FScoreFloor::WriteLine(const FDrawContext& C, int32 Line, const FHighScores::FLine& Score)
	{
		constexpr int32 ScoreBelow = 0x13;
		const int32 Row = Line * RowsOfLine;
		const std::string Points = std::to_string(Score.Score);
		const FExtent Name = ExtentOf(C, LargeLetters, Score.Name, 1, Side);
		std::fill_n(Shades.begin() + Row * Side, RowsOfLine * Side, uint8{Clear});
		WriteLetters(C, SmallLetters, std::to_string(Line + 1), 0, Row, 0);
		WriteLetters(C, LargeLetters, std::string_view(Score.Name).substr(0, Name.Letters), Side / 2 - Name.Width / 2, Row, 1);
		WriteLetters(C, SmallLetters, Points, Side - ExtentOf(C, SmallLetters, Points, 0, Side).Width, Row + ScoreBelow, 0);
	}

	void FScoreFloor::Write(const FDrawContext& C, const FHighScores& Scores)
	{
		Shades.assign(static_cast<std::size_t>(Side) * RowCount, uint8{Clear});
		for (std::size_t Line = 0; Line < Scores.Lines.size(); ++Line)
		{
			WriteLine(C, static_cast<int32>(Line), Scores.Lines[Line]);
		}
	}

	int32 FScoreFloor::ShadeAt(int32 Column, int32 Row) const
	{
		return Row >= 0 && Row < RowCount && Column < Side ? Shades[static_cast<std::size_t>(Row * Side + Column)] : Clear;
	}

	int32 FScoreFloor::SmoothShadeAt(int32 U, int32 V) const
	{
		const int32 Column = U >> 16;
		const int32 Row = V >> 5;
		const int32 PartU = U >> 12 & 0xf;
		const int32 PartV = V >> 1 & 0xf;
		const int32 Above = Between(ShadeAt(Column, Row), ShadeAt(Column + 1, Row), PartU);
		const int32 Below = Between(ShadeAt(Column, Row + 1), ShadeAt(Column + 1, Row + 1), PartU);
		return Between(Above, Below, PartV);
	}

	void FScoreFloor::Draw(const FDrawContext& C, int32 Place) const
	{
		constexpr int32 LastShade = 0xe;
		constexpr uint8 FirstNumber = 0x21;
		constexpr uint8 Shadow = 1;
		constexpr int32 ShadowBelow = 8;
		constexpr int32 EyeAbove = 0x20;
		constexpr int32 Depth = 0x80000;
		constexpr int32 WholeWidth = 0x7fff80;
		const int32 Width = C.Window.Width;
		const int32 Height = C.Window.Height;
		const std::size_t Size = static_cast<std::size_t>(Width) * static_cast<std::size_t>(Height);
		std::vector<uint8> Letters(Size);
		std::vector<uint8> Shadows(Size);
		const int32 Wider = static_cast<int32>(int64{Width} * 0xe000 / (Height - 0x10));
		for (int32 Row = 0; Row < Height; ++Row)
		{
			const int32 Broad = (Width * 0x2000 + Row * Wider) / 0x10000;
			const int32 StepU = WholeWidth / Broad;
			const int32 Seen = std::min(Broad, Width);
			const int32 FirstU = (Broad - Seen) * StepU / 2;
			const int32 V = Depth / (Height + EyeAbove) - 0x33 + Place - Depth / (Row + EyeAbove);
			const std::size_t From = static_cast<std::size_t>(Row * Width + Width / 2 - Seen / 2);
			for (int32 Column = 0; Column < Seen; ++Column)
			{
				const int32 U = FirstU + Column * StepU;
				const int32 Shade = Row < DarkRows ? ShadeAt(U >> 16, V >> 5) : SmoothShadeAt(U, V);
				if (Shade < LastShade)
				{
					const std::size_t To = From + static_cast<std::size_t>(Column);
					Letters[To] = static_cast<uint8>(FirstNumber + Shade);
					if (Row + ShadowBelow < Height)
					{
						Shadows[To + static_cast<std::size_t>(ShadowBelow * Width)] = Shadow;
					}
				}
			}
		}
		const FSheetPicture Below = C.Images.AddOfStep(Width, Height, Shadows, 0);
		C.Add(ViewLayer::Screen, Below).Ink.Colours = C.Colours.Find(EColours::Lit, 0);
		const FSheetPicture Picture = C.Images.AddOfStep(Width, Height, Letters, 0);
		const auto AddRows = [&](int32 First, int32 Count) -> FFrameItem&
		{
			FFrameItem& Item = C.Add(ViewLayer::Screen, Picture);
			Item.Source = {0, First, Width, Count};
			Item.Y = First * Pixel;
			return Item;
		};
		for (int32 Row = 0; Row < DarkRows; Row += RowsOfShade)
		{
			AddRows(Row, RowsOfShade).Ink.Colours = C.Colours.Find(EColours::Lit, Row / RowsOfShade);
		}
		AddRows(DarkRows, Height - DarkRows);
	}
}
