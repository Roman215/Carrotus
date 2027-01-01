#pragma once

#include "Foundation/Colour.h"
#include "Foundation/Result.h"

#include <array>
#include <span>
#include <vector>

namespace Carrotus::Jazz1
{
	/** The main menu, once with all of its items plain and once with all of them lit. Where a pixel is 0 the background shows. */
	struct FMainMenuPictures
	{
		FColourSet Colours{};
		std::vector<uint8> Plain;
		std::vector<uint8> Lit;
	};

	/** The page with a rabbit for each difficulty, one on each of its quarters. The first and the last 16 of its colours are the menus' own. */
	struct FDifficultyPictures
	{
		FColourSet Colours{};
		std::vector<uint8> Page;
		/** The original's Jazz stands half in front of the choices. For others the window is so much wider on each side that they stand beside them. */
		int32 Wider = 0;
	};

	/** MENU.000: what the menus show besides their words. Its colours have 64 shades. */
	struct FMenuPictures
	{
		static constexpr int32 PageWidth = 320;
		static constexpr int32 PageHeight = 200;
		static constexpr int32 EpisodeWidth = 134;
		static constexpr int32 EpisodeHeight = 110;
		static constexpr std::size_t EpisodeCount = 11;

		FMainMenuPictures Usual;
		/** For the days around Christmas. */
		FMainMenuPictures Christmas;
		FDifficultyPictures Difficulties;
		/** The last one stands for the bonus stages. */
		FColourSet EpisodeColours{};
		std::array<std::vector<uint8>, EpisodeCount> Episodes;
	};

	CARROTUSCORE_API TResult<FMenuPictures> ReadMenuPictures(std::span<const uint8> Bytes);
}
