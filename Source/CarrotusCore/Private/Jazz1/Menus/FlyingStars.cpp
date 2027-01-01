#include "Jazz1/Menus/FlyingStars.h"

#include <algorithm>
#include <span>

namespace Carrotus::Jazz1
{
	namespace
	{
		constexpr int32 Gone = -1;
		constexpr int32 Newborn = 500;

		struct FDot
		{
			int32 X;
			int32 Y;
			uint8 Weight;
		};

		constexpr std::array<FDot, 1> Faint{{{0, 0, 1}}};
		constexpr std::array<FDot, 1> Small{{{0, 0, 2}}};
		constexpr std::array<FDot, 4> Middling{{{0, 0, 2}, {1, 0, 1}, {0, 1, 1}, {1, 1, 2}}};
		constexpr std::array<FDot, 5> Large{{{0, -1, 2}, {-1, -1, 2}, {1, -1, 2}, {0, -2, 2}, {0, 0, 2}}};
		constexpr std::array<FDot, 13> Huge{{{0, -2, 2}, {-2, -2, 2}, {2, -2, 2}, {-1, -2, 2}, {1, -2, 2}, {0, -3, 2}, {0, -4, 2},
			{0, -1, 2}, {0, 0, 2}, {-1, -3, 2}, {1, -3, 2}, {-1, -1, 2}, {1, -1, 2}}};

		std::span<const FDot> ShapeAt(int32 Depth)
		{
			return Depth >= 400 ? std::span<const FDot>(Faint)
				: Depth >= 300 ? std::span<const FDot>(Small)
				: Depth >= 200 ? std::span<const FDot>(Middling)
				: Depth >= 100 ? std::span<const FDot>(Large)
							   : std::span<const FDot>(Huge);
		}

		/** The stars leave the darker half of the colours alone. */
		void AddShape(FMenuPage& Page, int32 X, int32 Y, int32 Depth, int32 Sign)
		{
			for (const FDot& Dot : ShapeAt(Depth))
			{
				const uint8 Number = Page.At(X + Dot.X, Y + Dot.Y);
				Page.Set(X + Dot.X, Y + Dot.Y, static_cast<uint8>(Number + (Number >= 0x80 ? Sign * Dot.Weight : 0)));
			}
		}
	}

	void AddStarColours(FColourSet& Colours)
	{
		constexpr int32 Brightest = 63;
		for (std::size_t Number = FirstStarColour; Number < Colours.size(); ++Number)
		{
			const auto Light = static_cast<int32>(Colours.size() - 1 - Number);
			const auto Blue = static_cast<uint8>(std::min(Brightest, Light * 17 / 4));
			Colours[Number] = {static_cast<uint8>(std::min(Brightest, Light * 2)), Blue, Blue};
		}
	}

	FFlyingStars::FFlyingStars(FDice& Dice)
	{
		constexpr int32 Quarters = 5;
		constexpr int32 Range = 250;
		constexpr int32 Nearest = 0x20;
		constexpr int32 NearestDepth = 0x96;

		for (FStar& Star : Stars)
		{
			// One quarter of the sky gets twice as many as the others.
			const int32 Quarter = Dice.Roll(Quarters);
			Star.X = Dice.Roll(Range) + Nearest;
			Star.Y = Dice.Roll(Range) + Nearest;
			if (Quarter == 0 || Quarter == 2)
			{
				Star.X = -Star.X;
			}
			if (Quarter >= 2)
			{
				Star.Y = -Star.Y;
			}
			Star.Depth = Dice.Roll(Range) + NearestDepth;
			Star.TrailDepth = Star.Depth;
		}
	}

	void FFlyingStars::Grow()
	{
		constexpr int32 GoalStep = 2;
		constexpr int32 HighestGoal = 0x1fd;

		if (Last <= Goal && Goal < HighestGoal)
		{
			Goal += GoalStep;
		}
		if (Last < Goal)
		{
			++Last;
		}
	}

	FFlyingStars::FSpot FFlyingStars::SpotOf(const FStar& Star, int32 Depth)
	{
		constexpr int32 Unit = 0x100;
		// Of a star's place only the lowest byte counts, which brings the outer ones back towards the middle.
		return {static_cast<int8>(Star.X) * Unit / Depth + FMenuPage::Width / 2, static_cast<int8>(Star.Y) * Unit / Depth + FMenuPage::Height / 2};
	}

	bool FFlyingStars::IsInside(const FMenuPage& Page, FSpot Spot)
	{
		return Spot.X >= 3 - Page.Margin() && Spot.X <= FMenuPage::Width - 4 + Page.Margin() && Spot.Y >= 2 && Spot.Y <= 0xc5;
	}

	void FFlyingStars::Step(FMenuPage& Page)
	{
		constexpr int32 Speed = 2;
		constexpr int32 TrailDistance = 0x10;

		int32 LastWanted = Last;
		const auto Renew = [&](FStar& Star)
		{
			const bool bStays = LastWanted <= Goal;
			if (!bStays && LastWanted > 0)
			{
				--LastWanted;
			}
			Star.Depth = Star.TrailDepth = bStays ? Newborn : Gone;
		};

		for (int32 Index = 0; Index <= Last; ++Index)
		{
			FStar& Star = Stars[static_cast<std::size_t>(Index)];
			Star.Depth -= Speed;
			if (Star.Depth > 0)
			{
				if (const FSpot Spot = SpotOf(Star, Star.Depth); IsInside(Page, Spot))
				{
					AddShape(Page, Spot.X, Spot.Y, Star.Depth, -1);
				}
			}
			if (Star.TrailDepth > Gone && Star.TrailDepth < Star.Depth + TrailDistance)
			{
				continue;
			}
			Star.TrailDepth -= Speed;
			if (Star.TrailDepth <= 0)
			{
				Renew(Star);
			}
			else if (Star.TrailDepth < Newborn)
			{
				if (const FSpot Spot = SpotOf(Star, Star.TrailDepth); IsInside(Page, Spot))
				{
					AddShape(Page, Spot.X, Spot.Y, Star.TrailDepth, 1);
				}
				else
				{
					Renew(Star);
				}
			}
		}
	}
}
