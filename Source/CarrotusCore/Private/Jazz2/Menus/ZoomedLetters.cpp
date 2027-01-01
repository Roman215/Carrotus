#include "ZoomedLetters.h"

#include "Jazz2/Picture/ViewContext.h"
#include "Jazz2/Play/StepContext.h"

#include <algorithm>
#include <vector>

namespace Carrotus::Jazz2
{
	namespace
	{
		/** Letters are painted in the first of 16 numbers; the last stands for what is clear of them. */
		constexpr int32 Clear = 0xf;
		constexpr int32 ShadesOfLetter = 0xe;
		constexpr int32 PixelBits = 16;
		constexpr int32 AsItIs = 0x100;

		/** A letter's shades, with a row of nothing below. */
		std::vector<uint8> ShadesOf(const FDrawContext& C, int32 Number)
		{
			const FLoadedFrame& Frame = C.Bank.Drawn(Number);
			const FSheetPicture& Picture = C.Images.Sprite(Number);
			std::vector<uint8> Shades(static_cast<std::size_t>(Frame.Width) * (Frame.Height + 1u) + 1, uint8{Clear});
			for (int32 Place = 0; Place < Frame.Width * Frame.Height; ++Place)
			{
				const uint8 Found = C.Images.At(Picture, Place % Frame.Width, Place / Frame.Width);
				Shades[static_cast<std::size_t>(Place)] = Picture.Ink.IsClear(Found) ? uint8{Clear} : static_cast<uint8>(Found & 0xf);
			}
			return Shades;
		}

		/** So many 16ths of the way from one shade to another. */
		int32 Between(int32 From, int32 To, int32 Part)
		{
			return From + (To - From) * Part / 16;
		}

		uint8 NumberOf(const FWrittenLetter& Letter, int32 Shade)
		{
			constexpr int32 FirstGrey = 0x28;
			constexpr int32 FirstShade = 0x21;
			return static_cast<uint8>(Letter.Grey != 0 ? FirstGrey + Shade / 2 : FirstShade + Shade + (Letter.Colour == 0 ? 1 : Letter.Colour));
		}

		FBox BoxOf(const FLoadedFrame& Frame, int32 X, int32 Y, int32 Zoom)
		{
			return {X, Y, Frame.Width * Zoom / AsItIs, (Frame.Height - 1) * Zoom / AsItIs};
		}

		/** The shades of the part of a letter that is seen, smoothed between those it was painted in. */
		std::vector<uint8> Smoothed(const FDrawContext& C, int32 Number, const FBox& Whole, const FBox& Seen)
		{
			const FLoadedFrame& Frame = C.Bank.Drawn(Number);
			const std::vector<uint8> Painted = ShadesOf(C, Number);
			const int32 StepU = (Frame.Width << PixelBits) / Whole.Width;
			const int32 StepV = ((Frame.Height - 1) << PixelBits) / Whole.Height;
			std::vector<uint8> Shades(static_cast<std::size_t>(Seen.Width) * static_cast<std::size_t>(Seen.Height));
			for (int32 Row = 0; Row < Seen.Height; ++Row)
			{
				const int32 V = (Seen.Y - Whole.Y + Row) * StepV;
				for (int32 Column = 0; Column < Seen.Width; ++Column)
				{
					const int32 U = (Seen.X - Whole.X + Column) * StepU;
					const uint8* const At = Painted.data() + (V >> PixelBits) * Frame.Width + (U >> PixelBits);
					const int32 PartU = U >> (PixelBits - 4) & 0xf;
					const int32 PartV = V >> (PixelBits - 4) & 0xf;
					const int32 Shade = Between(Between(At[0], At[1], PartU), Between(At[Frame.Width], At[Frame.Width + 1], PartU), PartV);
					Shades[static_cast<std::size_t>(Row * Seen.Width + Column)] = static_cast<uint8>(Shade);
				}
			}
			return Shades;
		}
	}

	void CastShadow(const FDrawContext& C, FFrameItem& Item)
	{
		Item.Ink.Keep = 0;
		Item.Ink.Set = 0;
		Item.Ink.Colours = C.Colours.Find(EColours::Grey);
		Item.Ink.Own = FInk::AllQuarters / 2;
		Item.Ink.Below = FInk::AllQuarters / 2;
	}

	void DrawZoomedLetter(const FDrawContext& C, const FWrittenLetter& Letter, int32 X, int32 Y, int32 Zoom)
	{
		constexpr int32 Smallest = 0x32;
		constexpr int32 ShadowBelow = 8;
		const FBox Whole = BoxOf(C.Bank.Drawn(Letter.Number), X, Y, Zoom);
		const FBox Seen = Common(Whole, {0, 0, C.Frame.Width, C.Frame.Height});
		if (Zoom < Smallest || Seen.IsEmpty())
		{
			return;
		}
		std::vector<uint8> Pixels = Smoothed(C, Letter.Number, Whole, Seen);
		for (uint8& Shade : Pixels)
		{
			Shade = Shade < ShadesOfLetter ? NumberOf(Letter, Shade) : uint8{0};
		}
		const FSheetPicture Picture = C.Images.AddOfStep(Seen.Width, Seen.Height, Pixels, 0);
		if (Picture.Image == FFrameItem::None)
		{
			return;
		}
		for (const bool bShadow : {true, false})
		{
			FFrameItem& Item = C.Add(ViewLayer::Screen, Picture);
			Item.X = Seen.X * Pixel;
			Item.Y = (Seen.Y + (bShadow ? ShadowBelow : 0)) * Pixel;
			if (bShadow)
			{
				CastShadow(C, Item);
			}
		}
	}

	void PutInk(const FDrawContext& C, int32 Number, FScreenPicture& Picture, int32 X, int32 Y, int32 Zoom)
	{
		constexpr int32 Paper = 0x30;
		const FBox Whole = BoxOf(C.Bank.Drawn(Number), X, Y, Zoom);
		const FBox Seen = Common(Whole, {0, 0, Picture.Width, Picture.Height});
		if (Seen.IsEmpty())
		{
			return;
		}
		const std::vector<uint8> Shades = Smoothed(C, Number, Whole, Seen);
		for (int32 Place = 0; Place < static_cast<int32>(Shades.size()); ++Place)
		{
			const int32 Shade = Shades[static_cast<std::size_t>(Place)];
			if (Shade < Clear)
			{
				Picture.Pixels[static_cast<std::size_t>((Seen.Y + Place / Seen.Width) * Picture.Width + Seen.X + Place % Seen.Width)] = static_cast<uint8>(Paper - Shade);
			}
		}
	}
}
