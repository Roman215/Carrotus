#pragma once

#include "ShellParts.h"

#include <functional>
#include <string>
#include <vector>

namespace Carrotus::Jazz1
{
	/** A line of one of the port's own pages. One that does nothing leads back. */
	struct FOption
	{
		std::string Name;
		/** What it is set to; empty where there is nothing to set. */
		std::string Value;
		/** Takes the value before (-1) or after (1). */
		std::function<void(int32)> Turn;
		/** Opens another page. */
		std::function<TScript<>()> Open;
		/** Is there to be chosen, by its Turn, and leaves the page. */
		bool bLeaves = false;
		/** Answers Enter in Turn's place where that is not the way to the value after. */
		std::function<void()> Press;
		/** Gives Value anew for each picture where it changes by itself. */
		std::function<std::string()> Live;
	};

	/** Draws a window with a title for so many lines, and says where it is. Titles are in small letters, which are this font's tall ones. */
	FMenuBox DrawOptionWindow(FMenus& Menus, std::string_view Title, int32 LineCount, int32 RowHeight);
	/** Marks beside the first and the last of the lines that are seen where there are others above or below. */
	void MarkMoreLines(FMenuPage& Page, const FMenuBox& Box, bool bAbove, bool bBelow);
	/** The first line's place in such a window. */
	inline constexpr int32 OptionX = 0x14;
	inline constexpr int32 OptionY = 0x18;

	/** Runs a page whose lines are made anew after each change, for one may bring others along. EachPicture is what goes on meanwhile. */
	TScript<> RunOptionPage(FShellParts& Shell, std::string Title, std::function<std::vector<FOption>()> MakeOptions, std::function<void()> EachPicture = {});
}
