#include "Jazz1/Menus/MenuScreen.h"

#include "Jazz1/Picture/Shades.h"

#include <algorithm>
#include <limits>

namespace Carrotus::Jazz1
{
	FMenuScreen::FMenuScreen(uint32 Seed, int32 InMargin, bool bInSnow)
		: Dice(Seed), Shown(InMargin), Work(InMargin), Plain(InMargin), Lit(InMargin), bSnow(bInSnow)
	{
	}

	void FMenuScreen::SetMargin(int32 InMargin)
	{
		for (FMenuPage* const Page : {&Shown, &Work, &Plain, &Lit})
		{
			Page->SetMargin(InMargin);
		}
	}

	int32 FMenuScreen::MarginFor(int32 ScreenWidth)
	{
		constexpr int32 ColumnsTogether = 2;
		const int32 Pairs = (ScreenWidth - FMenuPage::Width + 2 * ColumnsTogether - 1) / (2 * ColumnsTogether);
		return std::max(0, Pairs * ColumnsTogether);
	}

	FColourSet FMenuScreen::Colours() const
	{
		return InFullShades(Seen);
	}

	void FMenuScreen::Count()
	{
		++Counter;
		if (Counter == StepsPerCountedSecond)
		{
			Counter = 0;
			++SecondCount;
		}
	}

	TScript<> FMenuScreen::NextPicture()
	{
		if (Counter == LastCounter)
		{
			co_await NextCount();
		}
		LastCounter = Counter;
	}

	TScript<> FMenuScreen::NextCount()
	{
		co_await FNextStep{};
		Count();
		bHasBeamReturned = false;
	}

	TScript<> FMenuScreen::Retrace()
	{
		if (bHasBeamReturned)
		{
			co_await FNextStep{};
			Count();
		}
		bHasBeamReturned = true;
	}

	TScript<> FMenuScreen::MoveBackground(FMenuPage& Page)
	{
		co_await NextPicture();
		Background.Draw(Page, Work);
		if (bSnow)
		{
			Snow.Step({Shown, Work, bIsMainMenu ? &Plain : nullptr, bIsMainMenu ? &Lit : nullptr}, Dice);
		}
	}

	TScript<> FMenuScreen::ShowWork()
	{
		co_await MoveBackground(Work);
		Shown = Work;
	}

	TScript<> FMenuScreen::WaitUntil(FMenuKeys& Keys, int32 LastSecond)
	{
		Keys.Forget();
		do
		{
			co_await MoveBackground(Shown);
		} while (!Keys.IsAnyWaiting() && SecondCount <= LastSecond);
		Keys.Forget();
	}

	TScript<> FMenuScreen::WaitForKey(FMenuKeys& Keys)
	{
		return WaitUntil(Keys, std::numeric_limits<int32>::max());
	}

	TScript<> FMenuScreen::WaitForKey(FMenuKeys& Keys, int32 Seconds)
	{
		return WaitUntil(Keys, SecondCount + Seconds);
	}

	void FMenuScreen::BeginBackground()
	{
		Background.Begin(Dice);
		if (bSnow)
		{
			Snow.Begin(Dice);
		}
	}

	void FMenuScreen::TakeOffSnow()
	{
		if (bSnow)
		{
			Snow.TakeOff(Shown, Dice);
		}
	}

	void FMenuScreen::SweepSnow()
	{
		constexpr int32 LowestRow = 68;
		for (int32 X = -Margin(); X < FMenuPage::Width + Margin(); ++X)
		{
			for (int32 Y = LowestRow; Y > 0 && Shown.At(X, Y) == FMenuSnow::Number; --Y)
			{
				Shown.Set(X, Y, 0);
				Work.Set(X, Y, 0);
			}
		}
	}

	void FMenuScreen::SetColours(const FColourSet& Set)
	{
		Current = Set;
		Seen = Set;
		LightNow = WholeLight;
	}

	void FMenuScreen::Fade(int32 Factor, const FColourSet& Set)
	{
		LightNow = Factor;
		for (std::size_t Number = 0; Number < Set.size(); ++Number)
		{
			for (std::size_t Part = 0; Part < Set[Number].size(); ++Part)
			{
				Seen[Number][Part] = static_cast<uint8>(Set[Number][Part] * Factor >> 8);
			}
		}
	}

	TScript<> FMenuScreen::FadeOut(int32 Steps)
	{
		for (int32 Left = Steps; Left >= 0; --Left)
		{
			co_await Retrace();
			Fade(0x100 / Steps * Left, Current);
		}
	}

	TScript<> FMenuScreen::FadeIn(int32 Steps, const FColourSet& Set)
	{
		// The last step is not quite as bright as the set, which nobody sees until the colours change again.
		for (int32 Step = 0; Step <= Steps; ++Step)
		{
			co_await Retrace();
			Fade(0x100 / Steps * Step, Set);
		}
		Current = Set;
	}

	TScript<> FMenuScreen::DriftTo(const FColourSet& Goal)
	{
		constexpr int32 Steps = 32;
		for (int32 Step = 0; Step < Steps; ++Step)
		{
			for (std::size_t Number = 0; Number < Goal.size(); ++Number)
			{
				for (std::size_t Part = 0; Part < Goal[Number].size(); ++Part)
				{
					uint8& Shade = Current[Number][Part];
					Shade = static_cast<uint8>(Shade + (Shade < Goal[Number][Part] ? 1 : 0) - (Shade > Goal[Number][Part] ? 1 : 0));
				}
			}
			co_await Retrace();
			Seen = Current;
			LightNow = WholeLight;
		}
	}
}
