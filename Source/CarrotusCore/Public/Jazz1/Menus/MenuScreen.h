#pragma once

#include "Foundation/Colour.h"
#include "Jazz1/Dice.h"
#include "Jazz1/Menus/MenuBackground.h"
#include "Jazz1/Menus/MenuInput.h"
#include "Jazz1/Menus/MenuPage.h"
#include "Jazz1/Menus/MenuSnow.h"
#include "Shell/Script.h"

#include <span>

namespace Carrotus::Jazz1
{
	/**
	 * The screen the menus are shown on, and the pages behind it. A step is one picture of the original's, 70 to the second.
	 * The original waits for two things, the count of its timer and the return of the screen's beam; both come once a step,
	 * the count first. All of a script's waiting is done by the functions here.
	 */
	class FMenuScreen
	{
	public:
		static constexpr int32 StepsPerSecond = 70;
		/** The original's own seconds are one step short. */
		static constexpr int32 StepsPerCountedSecond = StepsPerSecond - 1;

		/** The margin on both sides of the original's screen is a whole number of pairs of columns. */
		CARROTUSCORE_API FMenuScreen(uint32 Seed, int32 InMargin, bool bInSnow);

		int32 Width() const { return Shown.FullWidth(); }
		static constexpr int32 Height() { return FMenuPage::Height; }
		int32 Margin() const { return Shown.Margin(); }
		/** The window has another width. A menu that puts back a page it has kept may bring back the margin before. */
		CARROTUSCORE_API void SetMargin(int32 InMargin);
		/** The least that fills a screen so wide. */
		static int32 MarginFor(int32 ScreenWidth);
		std::span<const uint8> Pixels() const { return Shown.Pixels(); }
		/** What the numbers look like, in 256 shades. */
		CARROTUSCORE_API FColourSet Colours() const;
		/** How bright they are while they fade, up to WholeLight. */
		int32 Light() const { return LightNow; }
		static constexpr int32 WholeLight = 0x100;

		/** Until the timer has counted since the last time this was asked for: right away after anything that took its time. */
		CARROTUSCORE_API TScript<> NextPicture();
		/** Until the timer counts again, however long ago it last did. */
		TScript<> NextCount();
		/** Until the beam returns. */
		CARROTUSCORE_API TScript<> Retrace();
		int32 Seconds() const { return SecondCount; }

		/** The next picture, with what moves behind the menus drawn into Page wherever Work leaves it free. */
		CARROTUSCORE_API TScript<> MoveBackground(FMenuPage& Page);
		/** The same into Work, which then is shown. */
		CARROTUSCORE_API TScript<> ShowWork();
		/** For a picture each until any key is pressed, or until so many seconds have gone by and one more has begun. */
		TScript<> WaitForKey(FMenuKeys& Keys);
		TScript<> WaitForKey(FMenuKeys& Keys, int32 Seconds);
		/** Lets the snow begin elsewhere, because something new is about to be drawn. */
		void TakeOffSnow();
		/** Takes the snow away that lies in the upper third of the screen. */
		CARROTUSCORE_API void SweepSnow();
		void BeginBackground();
		bool HasSnow() const { return bSnow; }

		/** Colours have 64 shades here. */
		void SetColours(const FColourSet& Set);
		/** What the next change of colours starts from, whatever is seen now. */
		void SetUnseen(const FColourSet& Set) { Current = Set; }
		/** Darker and darker, to black in the last of Steps + 1 steps. The set stays what it was. */
		CARROTUSCORE_API TScript<> FadeOut(int32 Steps);
		CARROTUSCORE_API TScript<> FadeIn(int32 Steps, const FColourSet& Set);
		/** Every shade goes one nearer to its goal in each of 32 steps; one that has further to go never arrives. */
		TScript<> DriftTo(const FColourSet& Goal);

		FDice Dice;
		FMenuPage Shown;
		/** What is put together to be shown next. */
		FMenuPage Work;
		/** The main menu, with its items plain and lit. */
		FMenuPage Plain;
		FMenuPage Lit;
		/** The snow comes to lie on the main menu's pictures too. */
		bool bIsMainMenu = false;

	private:
		void Count();
		TScript<> WaitUntil(FMenuKeys& Keys, int32 LastSecond);
		void Fade(int32 Factor, const FColourSet& Set);

		bool bSnow;
		FMenuBackground Background;
		FMenuSnow Snow;
		FColourSet Current{};
		FColourSet Seen{};
		int32 LightNow = WholeLight;

		int32 Counter = 0;
		int32 LastCounter = -1;
		int32 SecondCount = 0;
		bool bHasBeamReturned = false;
	};
}
