#pragma once

#include "Editor/Brush.h"
#include "Editor/Kit.h"
#include "Editor/ThingShelf.h"
#include "Editor/Ui/Ui.h"

#include <memory>
#include <optional>

namespace Carrotus::Editor
{
	enum class ETool : uint8
	{
		Brush,
		Eraser,
		Fill,
		Box,
		Pick,
		Select,
	};

	/** How the player looks at a level and what they are doing with it: all that is not the level itself. */
	struct FLevelView
	{
		std::size_t Layer = 0;
		/** What is at the upper left corner of the window, in pixels of the layer. */
		int32 X = 0;
		int32 Y = 0;
		/** How many pixels of the display one of the level covers; 0 until the page has chosen it. */
		int32 Zoom = 0;

		bool bShowsThings = true;
		bool bShowsOthers = true;
		bool bShowsGrid = false;
		bool bShowsSolid = false;

		/** Things are put down, and not tiles. */
		bool bPaintsThings = false;
		ETool Tool = ETool::Brush;
		FBrush Brush;
		uint32 Thing = 0;
		/** The first game's: what is painted has a dark sky behind it. */
		bool bDarkSky = false;
		std::optional<FBox> Selected;
		/** A thing in the level that the player has touched, to change what can be said of it. */
		std::optional<FCell> Chosen;

		/** Whose things are shown to choose from: another world's, or the level's own without one. */
		std::shared_ptr<const FThingShelf> Shelf;
		EThingGroup Group = EThingGroup::Enemies;
		FScroll TileScroll;
		FScroll ThingScroll;
	};
}
