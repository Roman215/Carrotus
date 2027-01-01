#pragma once

#include "Jazz1/Menus/EpisodePictures.h"
#include "Jazz1/Menus/MenuDrawing.h"

#include <functional>
#include <span>
#include <string>

namespace Carrotus::Jazz1
{
	/** One of the lines in the window in which an episode is chosen. */
	struct FEpisodeLine
	{
		int32 X = 0;
		int32 Y = 0;
		/** The key that leads to it, in front of the name; empty for none. */
		std::string Key;
		std::string Name;
		/** It can be played. */
		bool bIsOpen = true;
	};

	inline constexpr FMenuBox EpisodeWindow{0x08, 0x10, 0x138, 0xc4};
	/** The first line's place, how far below each other they are, and where others stand under the picture. */
	inline constexpr int32 EpisodeLineX = 8;
	inline constexpr int32 EpisodeLineY = 47;
	inline constexpr int32 EpisodeRowHeight = 14;
	inline constexpr int32 EpisodeLineXBeside = 156;
	inline constexpr int32 EpisodeLineYBeside = 159;

	/** The room for a line is empty again. */
	void ClearEpisodeLine(FMenuPage& Page, int32 X, int32 Y);
	/** Draws all lines anew, with Choice on its bar; Last had it before, or none. */
	void DrawEpisodeLines(const FMenus& Menus, FMenuPage& Page, std::span<const FEpisodeLine> Lines, int32 Choice, int32 Last);

	/** The whole screen gives way to the window: its title, the picture and what Draw draws besides come out of the dark. */
	TScript<> OpenEpisodeWindow(FMenus& Menus, std::string Title, const FEpisodePictures& Pictures, int32 Picture, std::function<void(FMenuPage&)> Draw);
	/** Into the dark; the main menu has to be drawn anew. */
	TScript<> LeaveEpisodeWindow(FMenus& Menus, int32 FadeSteps = 31);
}
