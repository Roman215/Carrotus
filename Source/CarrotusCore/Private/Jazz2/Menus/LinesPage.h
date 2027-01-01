#pragma once

#include "Menus.h"
#include "Shell/Script.h"

#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace Carrotus::Jazz2
{
	/** A page of lines below each other, one of which is chosen. */
	struct FLinesPage
	{
		std::string Header;
		/** What stands at the top; empty for nothing. */
		std::string Headline;
		std::vector<std::string> Lines;
		/** The first line's place, and how far below each other they are. */
		FTextPlace First;
		int32 Apart = 0;
		int32 Calm = FMenuStage::Lively;
		/** What shines where the chosen line is; its Y is that line's. */
		std::optional<FMenuLamp> Lamp;
		/** The only line that can be taken, where the others are grey: Enter on one of them leads to it. */
		std::optional<int32> OnlyOne;
		/** Draws what belongs to the chosen line. */
		std::function<void(int32)> DrawChosen;

		FTextPlace PlaceOf(int32 Line) const { return {First.From, First.X, First.Y + Line * Apart}; }
	};

	/** Runs a page until a line is taken, or the player goes back. It is made for every picture, as large as the screen is then. */
	TScript<std::optional<int32>> ChooseLine(FMenus& Menus, std::function<FLinesPage()> Make, int32 Chosen = 0);

	/** Says something, line by line, until the player has read it. */
	TScript<> ShowNotice(FMenus& Menus, std::string Header, std::vector<std::string> Lines);

	/** The light on the game's name, which every page has. */
	inline constexpr FMenuLamp LogoLamp{32, 16, FMenuLamp::EKind::Spot, 2};
}
