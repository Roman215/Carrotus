#include "Jazz2/Picture/SkyPicture.h"

#include "Jazz2/Play/StepContext.h"

#include <algorithm>

namespace Carrotus::Jazz2
{
	namespace
	{
		constexpr int32 PlayTiles = 3;
		constexpr int32 GroundTiles = 4;

		/** 65536ths of a place that begins anew after so many pixels. */
		int32 Around(int64 Place, int32 Size)
		{
			const int64 Whole = int64{Size} * Pixel;
			return static_cast<int32>((Place % Whole + Whole) % Whole);
		}
	}

	void FSkyPicture::Draw(const FViewContext& C, const FLayer& Layer, std::size_t FirstOfView)
	{
		if (C.Images.Ground() == FFrameItem::None)
		{
			return;
		}
		C.Frame.Items.resize(FirstOfView);
		const FPlayer& P = C.Player();
		const FFrameLayer& Place = C.Frame.Layers[C.LayerOf(GroundTiles)];
		FFrameGround& Ground = C.View().Ground;
		Ground.Image = C.Images.Ground();
		Ground.U = Wrapped(Place.X + int64{Layer.OwnSpeedX} * C.State.Steps);
		Ground.V = Wrapped(Place.Y + int64{Layer.OwnSpeedY} * C.State.Steps);
		Ground.Far = Layer.TextureFade;
		Ground.Below = C.World.ViewBelow;
		Ground.Sway = P.SinceReversed != 0 ? std::min({P.SinceReversed, P.ReversedTime - P.SinceReversed, 0x80}) : 0;
		if ((Layer.Flags & FLayer::Stars) != 0)
		{
			if (DealtFor != std::array{C.Window.Width, C.Window.Height, C.World.ViewBelow})
			{
				Deal(C);
			}
			AddStars(C);
		}
	}

	/** The nearer to the horizon, the more stars there are, the brighter and the slower. */
	void FSkyPicture::Deal(const FViewContext& C)
	{
		constexpr int32 PixelsPerStar = 8;
		constexpr int32 TooClear = 0x38;
		const int32 Width = C.Window.Width;
		const int32 Height = C.Seen().Height;
		const auto Throw = [&C](uint32 Mask) { return static_cast<int32>(C.Luck.Next() & Mask); };
		DealtFor = {Width, C.Window.Height, C.World.ViewBelow};
		// As many to a row as the original has, also in the rows beside a panel.
		Stars.resize(static_cast<std::size_t>(Width / PixelsPerStar * Height / C.Window.Height));
		const std::vector<FGroundRow> Rows = FindGroundRows(C.View().Ground, Width, Height);
		for (FStar& Star : Stars)
		{
			int32 Fade = TooClear;
			while (Fade >= TooClear)
			{
				Star.Y = static_cast<int16>(Throw(0x3fff) % Height);
				Fade = Rows[static_cast<std::size_t>(Star.Y)].Fade;
			}
			Star.X = static_cast<int16>(Throw(0x3fff) % Width);
			Star.RateX = static_cast<int16>(int64{Throw(0x3f)} * (Fade + 0x20) * C.World.Level.Layers[PlayTiles].SpeedX >> 16);
			Star.RateY = static_cast<int16>(Star.RateX / 4);
			Star.Bright = static_cast<uint8>(Throw(0xff) * (0x40 - Fade) >> 6);
		}
	}

	void FSkyPicture::AddStars(const FViewContext& C) const
	{
		constexpr uint32 FirstKey = 0x50000000;
		const FFrameLayer& Place = C.Frame.Layers[C.LayerOf(PlayTiles)];
		const uint8 Grey = C.Colours.Find(EColours::Grey);
		for (std::size_t Index = 0; Index < Stars.size(); ++Index)
		{
			const FStar& Star = Stars[Index];
			const int32 X = Around(Star.X * int64{Pixel} + (int64{Star.RateX} * Place.X >> 16), C.Window.Width);
			const int32 Y = Around(Star.Y * int64{Pixel} + (int64{Star.RateY} * Place.Y >> 16), C.Seen().Height);
			// The original spreads a star over its neighbours, which the last column and row lack.
			if (X / Pixel == C.Window.Width - 1 || Y / Pixel == C.Seen().Height - 1)
			{
				continue;
			}
			FInk Ink = FInk::Solid(Star.Bright);
			Ink.Colours = Grey;
			Ink.Below = FInk::AllQuarters;
			FFrameItem& Item = C.AddFill(ViewLayer::InView, Ink, 1, 1);
			Item.X = X;
			Item.Y = Y;
			Item.Key = FirstKey + static_cast<uint32>(Index);
		}
	}
}
