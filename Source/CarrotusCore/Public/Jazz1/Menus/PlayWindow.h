#pragma once

#include "Jazz1/Menus/Menus.h"

namespace Carrotus::Jazz1
{
	/** A window over the game, which stands still behind it. Its numbers are in the level's colours. */
	struct FPlayWindow
	{
		/** The middle of the screen, however wide that is. */
		FMenuPage Page{0};
		/** The part of it that hides the game, none at first. */
		FMenuBox Covered{0, 0, -1, -1};
	};

	enum class EPlayInk : uint8
	{
		Plain,
		Chosen,
		Typed,
		/** As the plain one, but darker: what only stands there until something else does. */
		Faint,
	};

	enum class EPlayAnswer : uint8
	{
		Moved,
		Left,
		Right,
		Chosen,
		Cancelled,
	};

	/** Opens the window from its middle until it fills Box. */
	CARROTUSCORE_API TScript<> OpenPlayWindow(FMenus& Menus, FPlayWindow& Window, FMenuBox Box);
	CARROTUSCORE_API void ClosePlayWindow(FPlayWindow& Window);
	/** Returns the column behind the text. */
	/** Small letters are the high ones, for titles; a line's are capitals. Says where the text ends. */
	CARROTUSCORE_API int32 WriteInPlayWindow(FPlayWindow& Window, const FFont& Font, std::string_view Text, int32 X, int32 Y, EPlayInk Ink);
	/** Waits for a key. Up and down go to the next of so many lines and around; what left and right do is the window's own affair. */
	CARROTUSCORE_API TScript<EPlayAnswer> MoveInPlayWindow(FMenus& Menus, int32& Line, int32 LineCount);

	/** Leaves the window open until any key is pressed. */
	CARROTUSCORE_API TScript<> ClosePlayWindowAtAnyKey(FMenus& Menus, FPlayWindow& Window);

	/** A thin line around a box, whose corner is light. */
	void DrawPlayFrame(FMenuPage& Page, const FMenuBox& Box, uint8 UpperLeft, uint8 LowerRight);
}
