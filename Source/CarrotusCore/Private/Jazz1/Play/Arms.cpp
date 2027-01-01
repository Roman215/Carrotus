#include "Jazz1/Play/ObjectAct.h"

#include <algorithm>

namespace Carrotus::Jazz1
{
	namespace
	{
		constexpr int32 QuarterCircle = 0x100;

		/** Moves the object to so many pixels beside its home and so many rows below, and shows it there. */
		void Place(FObjectAct& Act, int32 PixelsX, int32 PixelsY)
		{
			FObject& Object = Act.Object;
			const FAcross Across = SplitPixels(PixelsX);
			Act.Slide = static_cast<int16>(Across.Shift - Object.DeathLeft);
			Object.Frame = Across.Shift;
			Object.DeathLeft = Across.Shift;
			const int16 Before = Object.X;
			Object.X = static_cast<int16>(Across.Columns + Object.HomeX);
			Object.Y = static_cast<int16>(PixelsY + Object.HomeY);
			Object.Direction = Before < Object.X ? 1 : -1;
			const FAnimation& Looks = Act.C.Animation(ShownAnimation(Object));
			Act.C.ShowSprite(Act.Mode, Across.Shift, Looks.Sprites[0], Looks.Rows[0] + Object.Y, Looks.Columns[0] + Object.X);
			Act.bShown = true;
		}

		/** Its angle by the clock: once round one way, or twice as fast the other, or not at all. */
		int32 AngleNow(const FObjectAct& Act)
		{
			return (Act.Event().Direction + 1) * Act.C.S.Step + Act.Object.E * 4;
		}

		void HangOnChain(FObjectAct& Act, int32 Angle)
		{
			FPlayContext& C = Act.C;
			const FObject& Object = Act.Object;
			C.ShowSprite(Act.Mode, 0, Object.A, Object.HomeY, Object.HomeX);
			int32 Radius = Object.D;
			for (int32 Link = 0; Link < Object.C; ++Link)
			{
				const FAcross Across = SplitPixels(Sine(Angle, Radius));
				C.ShowSprite(Act.Mode, Across.Shift, Object.B, Cosine(Angle, Radius) + Object.HomeY, Across.Columns + Object.HomeX);
				Radius += Object.D;
			}
			Place(Act, Sine(Angle, Radius), Cosine(Angle, Radius));
		}
	}

	void Circle(FObjectAct& Act)
	{
		const FObject& Object = Act.Object;
		const int32 Time = Act.Event().Direction < 0 ? -int32{Act.C.S.Step} : int32{Act.C.S.Step};
		Place(Act, Sine(Time * Object.C + Object.E * 4, Object.A), Cosine(Time * Object.D + Object.F * 4, Object.B));
	}

	void SwingOnArc(FObjectAct& Act)
	{
		const int32 Angle = Sine(AngleNow(Act), QuarterCircle);
		Place(Act, Sine(Angle, Act.Object.A), Cosine(Angle, Act.Object.B));
	}

	void TurnOnChain(FObjectAct& Act)
	{
		HangOnChain(Act, AngleNow(Act));
	}

	void SwingOnChain(FObjectAct& Act)
	{
		HangOnChain(Act, Sine(AngleNow(Act), QuarterCircle));
	}

	/** Crawls along a path, its tail so many of the path's steps behind it, its body between them. */
	void CrawlInSegments(FObjectAct& Act)
	{
		constexpr int32 FirstStep = 2;
		FObject& Object = Act.Object;
		const FPath& Path = Act.C.World.Level.Paths[Object.A & (PathCount - 1)];
		if (Act.IsDue())
		{
			++Object.F;
			if (Path[0] <= Object.F)
			{
				Object.F = FirstStep;
			}
		}
		const auto ColumnAt = [&](int32 Step) { return static_cast<int8>(Path[Step & 0xffu] >> 8) + Object.HomeX; };
		const auto RowAt = [&](int32 Step) { return static_cast<int8>(Path[Step & 0xffu] & 0xff) + Object.HomeY; };
		const int32 Tail = Object.B + 1;
		for (int32 Segment = Tail; Segment >= 1; --Segment)
		{
			int32 Step = Object.F - (Segment + 1) * Object.E;
			Step = std::max(Step < 0 ? Step + Path[0] : Step, FirstStep);
			Act.C.ShowAnimation(Act.Mode, 0, Object.Frame, RowAt(Step), ColumnAt(Step), Segment == Tail ? Object.C : Object.D);
		}
		const int16 Before = Object.X;
		Object.X = static_cast<int16>(ColumnAt(Object.F));
		Object.Y = static_cast<int16>(RowAt(Object.F));
		if (Object.X != Before)
		{
			Object.Direction = Before < Object.X ? 1 : -1;
		}
	}
}
