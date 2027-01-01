#include "Jazz1/Menus/MenuSnow.h"

#include "Jazz1/Play/PlayContext.h"

#include <algorithm>

namespace Carrotus::Jazz1
{
	namespace
	{
		constexpr uint16 FirstSliding = 0x4000;
		/** Column 0 of a flake that slides: beside the original's screen there are columns before it. */
		constexpr uint16 SlidingFrom = 0x4400;
		constexpr uint16 WaveMask = 0x3ff;
		constexpr uint8 NothingBelow = 0xef;
		constexpr uint8 LastFreeNumber = 0x0f;
		constexpr int32 LastRow = FMenuPage::Height - 1;

		/** The original looks at a flake's place as a number and leaves out the last few of the screen. */
		constexpr int32 PlacesFalling = 0xf9ff;
		constexpr int32 PlacesSliding = 0xf8be;

		int32 PlaceOf(int32 X, int32 Row) { return Row * FMenuPage::Width + X; }
		bool IsFree(const FMenuPage& Page, int32 X, int32 Row) { return Page.At(X, Row) <= LastFreeNumber; }
	}

	void FMenuSnow::Scatter(FFlake& Flake, FDice& Dice)
	{
		Flake.Row = Dice.Roll(0xbe);
		Flake.Column = static_cast<uint8>(Dice.Roll(0xff));
		Flake.Way = Dice.Roll(0x1000);
		Flake.Below = NothingBelow;
	}

	void FMenuSnow::Renew(FFlake& Flake, FDice& Dice)
	{
		Flake.Row = Dice.Roll(10);
		Flake.Column = static_cast<uint8>(Dice.Roll(0x100));
		Flake.Way = Dice.Roll(0x1000);
		Flake.Below = NothingBelow;
	}

	void FMenuSnow::Begin(FDice& Dice)
	{
		for (FFlake& Flake : Middle.Flakes)
		{
			Scatter(Flake, Dice);
		}
		Sides.clear();
	}

	void FMenuSnow::FitSides(FMenuPage& Shown)
	{
		const auto Wanted = static_cast<std::size_t>(2 * ((Shown.Margin() + FMenuPage::Width - 1) / FMenuPage::Width));
		while (Sides.size() > Wanted)
		{
			TakeOff(Sides.back(), Shown, SideDice);
			Sides.pop_back();
		}
		while (Sides.size() < Wanted)
		{
			const auto Index = static_cast<int32>(Sides.size());
			FField& Field = Sides.emplace_back();
			Field.Left = (Index / 2 + 1) * (Index % 2 == 0 ? -FMenuPage::Width : FMenuPage::Width);
			for (FFlake& Flake : Field.Flakes)
			{
				Scatter(Flake, SideDice);
			}
		}
	}

	int32 FMenuSnow::FallingX(const FFlake& Flake, const FReach& Reach)
	{
		constexpr int32 Swing = 16;
		return std::clamp(Sine(Flake.Way & WaveMask, Swing) + Flake.Column + Flake.Column / 4, Reach.First, Reach.Last);
	}

	void FMenuSnow::Uncover(const FFlake& Flake, FMenuPage& Shown, int32 X)
	{
		if (Flake.Below != NothingBelow && Shown.At(X, Flake.Row) == Number)
		{
			Shown.Set(X, Flake.Row, Flake.Below);
		}
	}

	void FMenuSnow::Settle(const FPages& Pages, int32 X, int32 Row)
	{
		if (!IsFree(Pages.Shown, X, Row))
		{
			return;
		}
		Pages.Shown.Set(X, Row, Number);
		Pages.Work.Set(X, Row, Number);
		if (Pages.Plain != nullptr && Pages.Lit != nullptr)
		{
			Pages.Plain->Set(X, Row, Number);
			Pages.Lit->Set(X, Row, Number);
		}
	}

	void FMenuSnow::Slide(FFlake& Flake, const FReach& Reach, const FPages& Pages, FDice& Dice)
	{
		int32 X = Flake.Way - SlidingFrom;
		if (PlaceOf(X, Flake.Row) >= PlacesSliding || Flake.Row >= LastRow || X > Reach.Last)
		{
			Renew(Flake, Dice);
			return;
		}
		Uncover(Flake, Pages.Shown, Reach.Left + X);
		const int32 Below = Flake.Row + 1;
		if (!IsFree(Pages.Shown, Reach.Left + X, Below))
		{
			if (X > Reach.First && IsFree(Pages.Shown, Reach.Left + X - 1, Below))
			{
				--X;
			}
			else if (X < Reach.Last && IsFree(Pages.Shown, Reach.Left + X + 1, Below))
			{
				++X;
			}
			else
			{
				Settle(Pages, Reach.Left + X, Flake.Row);
				Renew(Flake, Dice);
				return;
			}
		}
		Flake.Row = Below;
		if (Flake.Row == LastRow)
		{
			Settle(Pages, Reach.Left + X, Flake.Row);
			Renew(Flake, Dice);
			return;
		}
		Flake.Below = Pages.Shown.At(Reach.Left + X, Flake.Row);
		Pages.Shown.Set(Reach.Left + X, Flake.Row, Number);
		Flake.Way = static_cast<uint16>(X + SlidingFrom);
	}

	void FMenuSnow::Fall(FFlake& Flake, const FReach& Reach, bool bLies, FMenuPage& Shown, FDice& Dice)
	{
		if (const int32 X = FallingX(Flake, Reach); PlaceOf(X, Flake.Row) < PlacesFalling)
		{
			Uncover(Flake, Shown, Reach.Left + X);
		}
		const uint16 Drift = Flake.Way >> 10 & 0xf;
		Flake.Way = static_cast<uint16>(Drift << 10 | (((Flake.Way & WaveMask) + Drift - 8) & WaveMask));
		const int32 X = FallingX(Flake, Reach);
		Flake.Row += bLies ? 1 : 2;
		if (Flake.Row > LastRow)
		{
			Renew(Flake, Dice);
		}
		else if (PlaceOf(X, Flake.Row) < PlacesFalling)
		{
			if (bLies && !IsFree(Shown, Reach.Left + X, Flake.Row))
			{
				Flake.Way = static_cast<uint16>(X + SlidingFrom);
			}
			else
			{
				Flake.Below = Shown.At(Reach.Left + X, Flake.Row);
				Shown.Set(Reach.Left + X, Flake.Row, Number);
			}
		}
	}

	void FMenuSnow::Step(const FPages& Pages, FDice& Dice)
	{
		Step(Middle, Pages, Dice);
		FitSides(Pages.Shown);
		for (FField& Side : Sides)
		{
			Step(Side, Pages, SideDice);
		}
	}

	void FMenuSnow::TakeOff(FMenuPage& Shown, FDice& Dice)
	{
		TakeOff(Middle, Shown, Dice);
		for (FField& Side : Sides)
		{
			TakeOff(Side, Shown, SideDice);
		}
	}

	void FMenuSnow::Step(FField& Field, const FPages& Pages, FDice& Dice)
	{
		const FReach Reach(Pages.Shown, Field.Left);
		for (std::size_t Index = 0; Index < Field.Flakes.size(); ++Index)
		{
			FFlake& Flake = Field.Flakes[Index];
			const bool bLies = Index < LyingCount;
			if (bLies && Flake.Way >= FirstSliding)
			{
				Slide(Flake, Reach, Pages, Dice);
			}
			else
			{
				Fall(Flake, Reach, bLies, Pages.Shown, Dice);
			}
		}
	}

	void FMenuSnow::TakeOff(FField& Field, FMenuPage& Shown, FDice& Dice)
	{
		const FReach Reach(Shown, Field.Left);
		for (std::size_t Index = 0; Index < Field.Flakes.size(); ++Index)
		{
			FFlake& Flake = Field.Flakes[Index];
			const bool bSlides = Index < LyingCount && Flake.Way >= FirstSliding;
			const int32 X = bSlides ? Flake.Way - SlidingFrom : FallingX(Flake, Reach);
			if (bSlides && (PlaceOf(X, Flake.Row) >= PlacesSliding || Flake.Row >= LastRow))
			{
				Renew(Flake, Dice);
				continue;
			}
			if (bSlides || PlaceOf(X, Flake.Row) < PlacesFalling)
			{
				Uncover(Flake, Shown, Reach.Left + X);
			}
			Scatter(Flake, Dice);
		}
	}
}
