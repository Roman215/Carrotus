#include "FallingSnow.h"

#include "Foundation/FixedSine.h"
#include "Jazz2/Picture/ViewContext.h"
#include "Jazz2/Play/StepContext.h"

#include <algorithm>

namespace Carrotus::Jazz2
{
	namespace
	{
		constexpr int32 MostFlakes = 0x400;
		constexpr int32 Nearest = 0x100000;
		constexpr int32 Farthest = 0xff0000;

		/** Evenly about 0, and no further from it than Most. */
		int32 About(FRandomNumbers& Luck, int32 Most) { return static_cast<int32>(Luck.Next() & static_cast<uint32>(2 * Most + 1)) - Most; }

		int32 DepthOf(FRandomNumbers& Luck) { return static_cast<int32>((Luck.Next() & 0x3f) + 0x10) * 0x10000; }
		int32 SpeedOf(FRandomNumbers& Luck) { return static_cast<int32>((Luck.Next() & 0x7fff) + 0x1000) * 0x10; }
	}

	// The original draws a number more for each, which it never looks at.
	FFallingSnow::FFlake FFallingSnow::NewFlake(FRandomNumbers& Luck)
	{
		FFlake Flake;
		Flake.Depth = DepthOf(Luck);
		Flake.X = Wrapped(int64{About(Luck, 0x3fff)} * Flake.Depth);
		Flake.Y = Wrapped(int64{About(Luck, 0xff)} * Flake.Depth);
		Luck.Next();
		Flake.Speed = SpeedOf(Luck);
		Flake.Smaller = static_cast<int32>(Luck.Next() & 1);
		return Flake;
	}

	FFallingSnow::FFlake FFallingSnow::FromAbove(int32 Height, FRandomNumbers& Luck)
	{
		constexpr int32 AboveEdge = 0x28;
		FFlake Flake;
		Flake.Depth = DepthOf(Luck);
		Flake.X = Wrapped(int64{About(Luck, 0x3fff)} * Flake.Depth);
		Flake.Y = Wrapped(int64{-AboveEdge - Height / 2} * Flake.Depth);
		Flake.Smaller = static_cast<int32>(Luck.Next() & 1);
		Luck.Next();
		Flake.Speed = SpeedOf(Luck);
		return Flake;
	}

	void FFallingSnow::StepWind(FRandomNumbers& Luck)
	{
		constexpr uint8 GustComes = 0x2d;
		constexpr int32 LeastFlakes = 0x100;
		constexpr int32 GustLasts = 0x1fe00;
		constexpr int32 PartsOfAngle = 0x100;
		if (GustAt == 0)
		{
			if (static_cast<uint8>(Luck.Next()) == GustComes)
			{
				GustAt = 1;
				GustSpeed = static_cast<int32>(Luck.Next() & 0x1ff) + 0x50;
				Strongest.Across = About(Luck, 0xf) * 0x20;
				Strongest.Down = static_cast<int32>(Luck.Next() & 0x7f);
				Strongest.Away = About(Luck, 0xf);
			}
			Falling -= Falling > LeastFlakes ? 0x20 : 0;
			return;
		}
		GustAt += GustSpeed;
		Falling = std::min(Falling + 4, MostFlakes);
		if (GustAt > GustLasts)
		{
			GustAt = 0;
			return;
		}
		const int32 Strength = Sine(GustAt / PartsOfAngle);
		Now = {Strongest.Across * Strength, Strongest.Down * Strength, Strongest.Away * Strength / 0x100};
	}

	void FFallingSnow::Step(const FDrawContext& C, int32 FirstPicture, int32 UsualWidth, int32 Milliseconds, FRandomNumbers& Luck)
	{
		constexpr int32 LastPicture = 7;
		constexpr uint32 SnowKeys = 0x80000000;
		const auto OfWidth = [&](int32 Count) { return static_cast<std::size_t>(Count) * static_cast<std::size_t>(C.Window.Width) / static_cast<std::size_t>(UsualWidth); };
		const auto Placed = [&](FFlake Flake)
		{
			Flake.Aside = C.Window.Width > UsualWidth ? static_cast<int32>(Luck.Next() % static_cast<uint32>(C.Window.Width)) : 0;
			return Flake;
		};
		while (Flakes.size() < OfWidth(MostFlakes))
		{
			Flakes.push_back(Placed(NewFlake(Luck)));
		}
		StepWind(Luck);
		const std::size_t Count = OfWidth(Falling);
		for (std::size_t Index = 0; Index < Count; ++Index)
		{
			FFlake& Flake = Flakes[Index];
			const int32 Angle = Milliseconds + 8 * static_cast<int32>(Index);
			const int32 AwayAngle = Milliseconds - 4 * static_cast<int32>(Index);
			const int32 Sway = Sine(Angle) / (Nearest / (Flake.Depth / 0x10000));
			Flake.X = Wrapped(int64{Flake.X} + Now.Across + Sway);
			Flake.Y = Wrapped(int64{Flake.Y} + Flake.Speed + Now.Down);
			Flake.Depth = std::clamp(Flake.Depth + Sine(AwayAngle) / 0x40 + Now.Away, Nearest, Farthest);
			const int32 Y = Flake.Y / Flake.Depth + C.Window.Height / 2;
			if (Y > C.Window.Height)
			{
				Flake = Placed(FromAbove(C.Window.Height, Luck));
				continue;
			}
			const int32 Number = FirstPicture + std::min((Flake.Depth - Nearest) / 0x80000 + Flake.Smaller, LastPicture);
			const auto& Cold = C.Bank.Frame(Number).Cold;
			FFrameItem& Item = C.Add(ViewLayer::Screen, C.Images.Sprite(Number));
			// However far to the left it is, this is to the right of the edge.
			constexpr int32 Around = 0x20;
			Item.X = (Cold.X + (Flake.X / Flake.Depth + Flake.Aside + C.Window.Width * Around) % C.Window.Width) * Pixel;
			Item.Y = (Cold.Y + Y) * Pixel;
			Item.Key = SnowKeys | static_cast<uint32>(Index);
		}
	}
}
