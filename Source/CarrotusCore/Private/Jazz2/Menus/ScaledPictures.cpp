#include "ScaledPictures.h"

#include "Jazz2/Picture/MadePictures.h"
#include "Jazz2/Picture/ViewContext.h"
#include "Jazz2/Play/StepContext.h"

#include <algorithm>
#include <array>
#include <span>
#include <vector>

namespace Carrotus::Jazz2
{
	namespace
	{
		constexpr int32 LeastZoom = 6;

		/** By the height alone: the original's pictures get as broad as its screen. */
		FStretch AcrossOf(const FDrawContext& C, int32 Zoom)
		{
			return {C.Window.Height * 4 / 3 * Zoom, 320 * 0x100};
		}
		FStretch DownOf(const FDrawContext& C, int32 Zoom)
		{
			return {C.Window.Height * Zoom, 200 * 0x100};
		}

		FFrameItem* Put(const FDrawContext& C, const FSheetPicture& Picture, int32 X, int32 Y)
		{
			if (Picture.Image == FFrameItem::None)
			{
				return nullptr;
			}
			FFrameItem& Item = C.Add(ViewLayer::Screen, Picture);
			Item.X = X * Pixel;
			Item.Y = Y * Pixel;
			return &Item;
		}

		/** A picture's own pixels, and a row of nothing below them. */
		std::vector<uint8> PixelsOf(const FDrawContext& C, int32 Frame)
		{
			const FLoadedFrame& Loaded = C.Bank.Drawn(Frame);
			const FSheetPicture& Picture = C.Images.Sprite(Frame);
			std::vector<uint8> Pixels(static_cast<std::size_t>(Loaded.Width) * (Loaded.Height + 1u) + 1);
			for (int32 Place = 0; Place < Loaded.Width * Loaded.Height; ++Place)
			{
				const uint8 Found = C.Images.At(Picture, Place % Loaded.Width, Place / Loaded.Width);
				Pixels[static_cast<std::size_t>(Place)] = Picture.Ink.IsClear(Found) ? uint8{0} : Found;
			}
			return Pixels;
		}

		constexpr int32 PartCount = 3;
		using FParts = std::array<int32, PartCount>;

		struct FPixels
		{
			int32 Width = 0;
			int32 Height = 0;
			std::span<const uint8> Numbers;
			/** Its corner, from its place. */
			int32 HotX = -(Width / 2);
			int32 HotY = -(Height / 2);
		};

		FFrameItem* ShowScaled(const FDrawContext& C, const FPixels& Picture, int32 X, int32 Y, int32 Zoom)
		{
			const FStretch Across = AcrossOf(C, Zoom);
			const FStretch Down = DownOf(C, Zoom);
			const int32 Width = Across(Picture.Width);
			const int32 Height = Down(Picture.Height);
			if (Zoom < LeastZoom || Width <= 0 || Height <= 0)
			{
				return nullptr;
			}
			std::vector<uint8> Pixels(static_cast<std::size_t>(Width) * static_cast<std::size_t>(Height));
			const int32 StepU = Picture.Width * Pixel / Width;
			const int32 StepV = Picture.Height * Pixel / Height;
			for (int32 Row = 0; Row < Height; ++Row)
			{
				const uint8* const From = Picture.Numbers.data() + (Row * StepV >> 16) * Picture.Width;
				for (int32 Column = 0; Column < Width; ++Column)
				{
					Pixels[static_cast<std::size_t>(Row * Width + Column)] = From[Column * StepU >> 16];
				}
			}
			return Put(C, C.Images.AddOfStep(Width, Height, Pixels, 0), X + Across(Picture.HotX), Y + Down(Picture.HotY));
		}

		FParts PartsOf(const FColour& Colour)
		{
			return {Colour[0], Colour[1], Colour[2]};
		}

		/** What lies between four pixels, U and V 256ths of the way from the first. */
		FParts Between(const std::array<FParts, 4>& Four, int32 U, int32 V)
		{
			FParts Mixed{};
			for (std::size_t Part = 0; Part < PartCount; ++Part)
			{
				const int32 Above = (Four[1][Part] - Four[0][Part]) * U + Four[0][Part] * 0x100;
				const int32 Below = (Four[3][Part] - Four[2][Part]) * U + Four[2][Part] * 0x100;
				Mixed[Part] = ((Below - Above) * V + Above * 0x100) >> 16;
			}
			return Mixed;
		}
	}

	FFrameItem* ShowScaled(const FDrawContext& C, int32 Frame, int32 X, int32 Y, int32 Zoom)
	{
		if (Zoom < LeastZoom)
		{
			return nullptr;
		}
		const FMadePicture Made = MakeStretched(C.Bank, C.Images, Frame, AcrossOf(C, Zoom), DownOf(C, Zoom));
		return Put(C, Made.Picture, X + Made.X, Y + Made.Y);
	}

	FFrameItem* ShowScaled(const FDrawContext& C, const FPlainPicture& Picture, int32 X, int32 Y, int32 Zoom)
	{
		return ShowScaled(C, FPixels{Picture.Width, Picture.Height, Picture.Pixels, Picture.HotX, Picture.HotY}, X, Y, Zoom);
	}

	FPlainPicture PictureOf(const FDrawContext& C, int32 Frame)
	{
		const FLoadedFrame& Loaded = C.Bank.Drawn(Frame);
		return {Loaded.Width, Loaded.Height, Loaded.Hot.X, Loaded.Hot.Y, PixelsOf(C, Frame)};
	}

	void ShowScaled(const FDrawContext& C, const FColouredPicture& Picture, int32 X, int32 Y, int32 Zoom)
	{
		constexpr int32 UsualWidth = 304;
		const int32 Larger = Picture.Width * 2 <= UsualWidth ? 2 : 1;
		if (FFrameItem* const Item = ShowScaled(C, FPixels{Picture.Width, Picture.Height, Picture.Pixels}, X, Y, Zoom * Larger))
		{
			Item->Ink.Colours = C.Colours.FindOther(Picture.Colours);
		}
	}

	FFrameItem* ShowScaled(const FDrawContext& C, const FEpisodePicture& Picture, int32 X, int32 Y, int32 Zoom)
	{
		return ShowScaled(C, FPixels{Picture.Width, Picture.Height, Picture.Pixels}, X, Y, Zoom);
	}

	void ShowSmooth(const FDrawContext& C, int32 Frame, int32 X, int32 Y, int32 Zoom)
	{
		/** What is darker in all its parts is clear. */
		constexpr int32 Darkest = 8;
		const FLoadedFrame& Loaded = C.Bank.Drawn(Frame);
		const FStretch Across = AcrossOf(C, Zoom);
		const FStretch Down = DownOf(C, Zoom);
		const int32 Whole = Across(Loaded.Width);
		const int32 Width = Whole - 1;
		const int32 Height = Down(Loaded.Height);
		if (Width <= 0 || Height <= 0)
		{
			return;
		}
		const FColourSet Colours = C.Colours.All()[C.Colours.Find(EColours::Level)];
		const std::vector<uint8> Pixels = PixelsOf(C, Frame);
		std::array<std::vector<uint8>, PartCount> Planes;
		Planes.fill(std::vector<uint8>(static_cast<std::size_t>(Width) * static_cast<std::size_t>(Height)));
		const int32 StepU = Loaded.Width * Pixel / Whole;
		const int32 StepV = Loaded.Height * Pixel / Height;
		for (int32 Row = 0; Row < Height; ++Row)
		{
			const int32 V = Row * StepV;
			for (int32 Column = 0; Column < Width; ++Column)
			{
				const int32 U = Column * StepU;
				const uint8* const At = Pixels.data() + (V >> 16) * Loaded.Width + (U >> 16);
				const FParts Mixed = Between({PartsOf(Colours[At[0]]), PartsOf(Colours[At[1]]), PartsOf(Colours[At[Loaded.Width]]), PartsOf(Colours[At[Loaded.Width + 1]])},
					U >> 8 & 0xff, V >> 8 & 0xff);
				if (Mixed[0] < Darkest && Mixed[1] < Darkest && Mixed[2] < Darkest)
				{
					continue;
				}
				const std::size_t Place = static_cast<std::size_t>(Row * Width + Column);
				// The first part covers what is behind, for which there has to be something of it; the others are added.
				Planes[0][Place] = static_cast<uint8>(std::max(Mixed[0], 1));
				Planes[1][Place] = static_cast<uint8>(Mixed[1]);
				Planes[2][Place] = static_cast<uint8>(Mixed[2]);
			}
		}
		for (int32 Part = 0; Part < PartCount; ++Part)
		{
			FSheetPicture Picture = C.Images.AddOfStep(Width, Height, Planes[static_cast<std::size_t>(Part)], 0);
			Picture.Ink.Colours = C.Colours.Find(EColours::Part, Part);
			Picture.Ink.Below = Part == 0 ? uint8{0} : FInk::AllQuarters;
			Put(C, Picture, X + Across(Loaded.Hot.X), Y + Down(Loaded.Hot.Y));
		}
	}
}
