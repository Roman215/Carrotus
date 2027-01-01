#pragma once

#include "Jazz1/Dice.h"
#include "Jazz1/Menus/MenuPage.h"

#include <array>
#include <vector>

namespace Carrotus::Jazz1
{
	/**
	 * The snow that falls over the menus around Christmas, lies on whatever is drawn there and slides down its slopes. Beside
	 * the original's screen, where the page is wider, as much of it falls as on it, by dice of its own.
	 */
	class FMenuSnow
	{
	public:
		static constexpr uint8 Number = 0xf7;

		/** The pages the snow falls on and those it stays on. */
		struct FPages
		{
			FMenuPage& Shown;
			FMenuPage& Work;
			/** The main menu's pictures, where it falls on that. */
			FMenuPage* Plain;
			FMenuPage* Lit;
		};

		void Begin(FDice& Dice);
		void Step(const FPages& Pages, FDice& Dice);
		/** Takes the flakes off the page and lets them begin elsewhere. */
		void TakeOff(FMenuPage& Shown, FDice& Dice);

	private:
		static constexpr std::size_t Count = 512;
		/** Only so many come to lie; the rest fall in front of everything, twice as fast. */
		static constexpr std::size_t LyingCount = 256;

		struct FFlake
		{
			int32 Row = 0;
			uint8 Column = 0;
			/** The place on its wave and how fast it goes along it; of a flake that slides, where it is, above FirstSliding. */
			uint16 Way = 0;
			/** What it covers. */
			uint8 Below = 0;
		};

		/** As wide a part of the page as the original's screen, and the snow that begins there. */
		struct FField
		{
			/** Its first column. */
			int32 Left = 0;
			std::array<FFlake, Count> Flakes{};
		};

		/** Where a field's snow can be, counted from its first column. */
		struct FReach
		{
			FReach(const FMenuPage& Page, int32 InLeft) : Left(InLeft), First(-Page.Margin() - Left), Last(First + Page.FullWidth() - 1) {}

			int32 Left;
			int32 First;
			int32 Last;
		};

		static void Scatter(FFlake& Flake, FDice& Dice);
		static void Renew(FFlake& Flake, FDice& Dice);
		static int32 FallingX(const FFlake& Flake, const FReach& Reach);
		static void Uncover(const FFlake& Flake, FMenuPage& Shown, int32 X);
		static void Settle(const FPages& Pages, int32 X, int32 Row);
		static void Slide(FFlake& Flake, const FReach& Reach, const FPages& Pages, FDice& Dice);
		static void Fall(FFlake& Flake, const FReach& Reach, bool bLies, FMenuPage& Shown, FDice& Dice);
		static void Step(FField& Field, const FPages& Pages, FDice& Dice);
		static void TakeOff(FField& Field, FMenuPage& Shown, FDice& Dice);

		/** As many fields beside the middle one as the page has room for, or a part of one. */
		void FitSides(FMenuPage& Shown);

		FField Middle;
		/** By turns to the left and to the right of it, from the nearest on. */
		std::vector<FField> Sides;
		FDice SideDice{1};
	};
}
