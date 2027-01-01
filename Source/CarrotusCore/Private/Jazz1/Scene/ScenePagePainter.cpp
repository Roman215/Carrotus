#include "Jazz1/Scene/ScenePagePainter.h"

#include "Jazz1/ClosestColour.h"
#include "Jazz1/Scene/SceneFrames.h"

#include <algorithm>
#include <charconv>

namespace Carrotus::Jazz1
{
	namespace
	{
		constexpr int32 ScreenWidth = 320;
		constexpr int32 ScreenHeight = 200;

		/** Puts a letter's or a picture's pixel down as the original counts places: what is too wide goes on in the next row. */
		void Put(std::span<uint8> Pixels, int32 X, int32 Y, uint8 Colour)
		{
			const int32 Place = Y * ScreenWidth + X;
			if (Place >= 0 && Place < static_cast<int32>(Pixels.size()))
			{
				Pixels[static_cast<std::size_t>(Place)] = Colour;
			}
		}

		/** Letters let what is below them show where they are 0; the others go through Ink. */
		template <typename FInkOf>
		void DrawLetter(std::span<uint8> Pixels, const FPackedPicture& Letter, int32 X, int32 Y, FInkOf InkOf)
		{
			std::size_t Place = 0;
			for (int32 Row = 0; Row < Letter.Height; ++Row)
			{
				for (int32 Column = 0; Column < Letter.Width; ++Column, ++Place)
				{
					if (const uint8 Pixel = Letter.Pixels[Place]; Pixel != 0)
					{
						Put(Pixels, X + Column, Y + Row, InkOf(Pixel));
					}
				}
			}
		}

		template <typename FInkOf>
		void DrawLine(std::span<uint8> Pixels, const FFont& Font, std::span<const uint8> Line, int32 X, int32 Y, FInkOf InkOf)
		{
			for (const uint8 Letter : Line)
			{
				if (Letter < FFont::LetterCount)
				{
					DrawLetter(Pixels, Font.Letters[Letter], X, Y, InkOf);
				}
				X += Font.Advance(Letter);
			}
		}

		void AddNumber(std::vector<uint8>& Line, std::size_t Number)
		{
			constexpr uint8 LetterOfZero = 0x35;
			std::array<char, 8> Digits{};
			const char* const End = std::to_chars(Digits.data(), Digits.data() + Digits.size(), Number).ptr;
			for (const char* Digit = Digits.data(); Digit != End; ++Digit)
			{
				Line.push_back(static_cast<uint8>(LetterOfZero + (*Digit - '0')));
			}
		}
	}

	void FScenePagePainter::Paint(const FPageOnPaper& Paper)
	{
		Window = {0, 0, ScreenWidth - 1, ScreenHeight - 1};
		X = 0;
		Y = 0;
		std::fill(Paper.Pixels.begin(), Paper.Pixels.end(), uint8{0});
		for (const FSceneOrder& Order : Paper.Scene.Pages[static_cast<std::size_t>(Paper.Number - 1)].Orders)
		{
			std::visit([&](const auto& Known) { Do(Paper, Known); }, Order);
		}
	}

	void FScenePagePainter::Do(const FPageOnPaper& Paper, const SceneOrder::FDrawPicture& Order) const
	{
		const FPackedPicture& Picture = Paper.Scene.Pictures[Order.Picture];
		const int32 Width = std::min(Picture.Width, ScreenWidth - Order.X);
		for (int32 Row = 0; Row < Picture.Height; ++Row)
		{
			for (int32 Column = 0; Column < Width; ++Column)
			{
				Put(Paper.Pixels, Order.X + Column, Order.Y + Row, Picture.Pixels[static_cast<std::size_t>(Row * Picture.Width + Column)]);
			}
		}
	}

	void FScenePagePainter::Do(const FPageOnPaper& Paper, const SceneOrder::FDrawFirstFrame& Order) const
	{
		const FSceneFrame& First = Paper.Scene.Animations[Order.Animation].Frames.front();
		DrawSceneFrame(First.Coding, Paper.Scene.Code(First), Paper.Pixels);
	}

	void FScenePagePainter::Do(const FPageOnPaper&, const SceneOrder::FSetWindow& Order)
	{
		Window = Order;
		X = Order.Left;
		Y = Order.Top;
	}

	void FScenePagePainter::Do(const FPageOnPaper&, const SceneOrder::FGoTo& Order)
	{
		X = Order.X;
		Y = Order.Y;
	}

	void FScenePagePainter::Do(const FPageOnPaper& Paper, const SceneOrder::FDarken& Order) const
	{
		const FColourSet& Colours = Paper.Scene.Pages[static_cast<std::size_t>(Paper.Number - 1)].Colours;
		std::array<uint8, 256> Darker{};
		for (std::size_t Number = 0; Number < Darker.size(); ++Number)
		{
			Darker[Number] = ClosestToShare(Colours, Colours[Number], Order.Share);
		}
		// The window's right edge belongs to it. Where that is one too far, the first column of the next row goes dark twice.
		for (int32 Row = Window.Top; Row <= Window.Bottom; ++Row)
		{
			for (int32 Column = Window.Left; Column <= Window.Right; ++Column)
			{
				const int32 Place = Row * ScreenWidth + Column;
				if (Place >= 0 && Place < static_cast<int32>(Paper.Pixels.size()))
				{
					uint8& Pixel = Paper.Pixels[static_cast<std::size_t>(Place)];
					Pixel = Darker[Pixel];
				}
			}
		}
	}

	void FScenePagePainter::Do(const FPageOnPaper& Paper, const SceneOrder::FWrite& Order)
	{
		Line.clear();
		for (const uint8 Letter : Order.Letters)
		{
			switch (Letter)
			{
			case SceneOrder::FWrite::PageCount:
				AddNumber(Line, Paper.Scene.Pages.size());
				break;
			case SceneOrder::FWrite::PageNumber:
				AddNumber(Line, static_cast<std::size_t>(Paper.Number));
				break;
			default:
				Line.push_back(Letter);
				break;
			}
		}

		const FFont& Letters = Paper.Fonts[Font];
		int32 Width = 0;
		for (const uint8 Letter : Line)
		{
			Width += Letters.Advance(Letter);
		}
		if (!Line.empty() && Alignment == SceneOrder::EAlignment::Right)
		{
			X = Window.Right - Width;
		}
		else if (!Line.empty() && Alignment == SceneOrder::EAlignment::Centre)
		{
			// Between the edges, but counted from the screen's edge and not the window's.
			X = (Window.Right - Window.Left + 1) / 2 - Width / 2;
		}
		if (Shadow.bIsOn)
		{
			DrawLine(Paper.Pixels, Letters, Line, X - 1, Y + 2, [this](uint8) { return Shadow.Colour; });
		}
		DrawLine(Paper.Pixels, Letters, Line, X, Y, [this](uint8 Pixel) { return static_cast<uint8>(Pixel + Tint); });
		X = Window.Left;
		Y += Letters.LineHeight + Spacing;
	}
}
