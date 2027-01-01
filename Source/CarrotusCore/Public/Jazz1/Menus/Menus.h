#pragma once

#include "Jazz1/Menus/MenuArt.h"
#include "Jazz1/Menus/MenuHost.h"
#include "Jazz1/Menus/MenuInput.h"
#include "Jazz1/Menus/MenuScreen.h"
#include "Shell/LongList.h"

#include <functional>
#include <string>
#include <vector>

namespace Carrotus::Jazz1
{
	enum class EMainMenuItem : uint8
	{
		NewGame,
		LoadGame,
		Instructions,
		Options,
		OrderInfo,
		Exit,
	};

	/** Everything the menus' scripts work with, and what the menus remember from one time to the next. */
	struct FMenus
	{
		FMenus(const FMenuArt& InArt, IMenuHost& InHost, uint32 Seed, int32 Margin, bool bInSnow)
			: Art(InArt), Host(InHost), Screen(Seed, Margin, bInSnow)
		{
		}

		const FMenuArt& Art;
		IMenuHost& Host;
		FMenuScreen Screen;
		FMenuKeys Keys;

		/** The main menu's lit item, and which one is drawn so. */
		int32 Item = 0;
		int32 DrawnItem = 0;
		/** Unset by whatever draws over the main menu; and by whatever changes the colours. */
		bool bIsMenuDrawn = false;
		bool bAreColoursSet = false;
		/** What each number becomes behind the glass of a window. */
		std::array<uint8, 256> Tint{};
		/** Who had the last high score. */
		std::string PlayerName;
	};

	/** Whether the menus are in their Christmas dress on this day. */
	CARROTUSCORE_API bool IsChristmas(int32 Month, int32 Day);

	/** How a menu was left. */
	enum class EMenuAnswer : uint8
	{
		Chosen,
		Cancelled,
		Left,
		Right,
		/** Nobody touched anything for ten seconds. */
		LeftAlone,
	};

	/** A window with a title and one line for each choice. */
	struct FMenuList
	{
		FMenuBox Box;
		int32 RowHeight = 0;
		std::string Title;
		std::vector<std::string> Items;
		/** The first items may be more than there is room for; the others stand below those of them that are seen. */
		FLongList Long;
		/** Those have numbers. */
		bool bIsNumbered = false;
		/** Lies beside them. */
		FPicturePutOn Picture;
		/** Is called whenever other lines are about to be seen, or another one is chosen. */
		std::function<void(FMenuList&)> Prepare;
		int32 Choice = 0;
		/** The one that is drawn as chosen. */
		int32 DrawnChoice = 0;
	};

	/** Draws a list into the page that is shown next. */
	CARROTUSCORE_API void DrawList(FMenus& Menus, const FMenuList& List);
	/** Only its lines, after its choice or one of them has changed. */
	CARROTUSCORE_API void RedrawList(FMenus& Menus, const FMenuList& List);
	/** Lets the player go through a list that is shown, until they do something with a line. */
	CARROTUSCORE_API TScript<EMenuAnswer> RunList(FMenus& Menus, FMenuList& List);

	/** Brings the main menu back to the screen, or up to date there. */
	CARROTUSCORE_API TScript<> ShowMainMenu(FMenus& Menus);
	/** Runs the main menu, which is shown already, until the player chooses Item. */
	CARROTUSCORE_API TScript<EMenuAnswer> RunMainMenu(FMenus& Menus);
}
