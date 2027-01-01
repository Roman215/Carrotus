#pragma once

#include "Jazz1/Picture/BroughtColours.h"
#include "Jazz1/Picture/HeroImages.h"
#include "Jazz1/Picture/PlayColours.h"
#include "Jazz1/Picture/PlayImages.h"
#include "Jazz1/Play/Play.h"
#include "Presentation/Frame.h"
#include "Presentation/ScreenFit.h"

#include <span>

namespace Carrotus::Jazz1
{
	/** The layers of a frame of play, from the back to the front. */
	namespace PlayLayer
	{
		enum EPlayLayer : uint8
		{
			InLevel,
			/** The sky that shows through the level's blocks and goes with them, too far away to be lit by what shines there. */
			BehindLevel,
			/** Stands still behind the level, in all of the view. */
			InSky,
			/** Stands still on the screen, though the water covers it too. */
			OnScreen,
			OverWater,
			/** The panel, or the HUD that stands in its place. */
			Panel,
		};
	}

	/** More is in sight of a sky with many colours than the original's numbers are enough for. */
	inline bool SeesMoreSky(const FPlayWorld& World)
	{
		return World.Level.Background == ManySkies && World.ViewHeight + World.ViewBelow > PlayHeight;
	}

	/** The first of the colour sets of a sky that is seen from far away, after those that a guest and a HUD bring. */
	inline constexpr uint8 FirstSkyColours = 3;
	/** The level's as they look in ice; there only while something is. */
	inline constexpr uint8 ColoursInIce = FirstSkyColours + FPlayColours::SkySets;
	/** Those of walls one can walk behind, for who wants to see through them. */
	inline constexpr uint8 ColoursOfPassages = ColoursInIce + 1;
	/** Those of the arrow that shows the way to what is left, for who wants that. */
	inline constexpr uint8 ColoursOfGuide = ColoursOfPassages + 1;
	static_assert(FBroughtColours::First == ColoursOfGuide + 1);

	/** The place in the level that the top left of what stands on the screen lies over. */
	struct FScreenCorner
	{
		int32 X = 0;
		int32 Y = 0;
	};

	class FAnnexPicture;
	class FPassages;

	/** What a step of play is drawn from, and the frame it goes into. */
	struct FPictureContext
	{
		const FPlayWorld& World;
		const FPlayImages& Images;
		/** Of its pictures those of the level, some of which show who plays. */
		const FLevelImages& Looks;
		const FPlayState& State;
		const FPlayOutput& Output;
		FFrame& Frame;
		const FPlayFit& Fit;
		/** Who plays in Jazz's stead, by player. */
		std::span<const IGuest* const> Guests;
		/** Which of the frame's sets has their own colours, by player too. */
		std::span<const uint8> ColoursOfGuests;
		/** The same for the player's own characters among those who play as he does. */
		std::span<const FHeroImages* const> Heroes;
		std::span<const uint8> ColoursOfHeroes;
		/** The panel shows what the player has, and nothing else does. */
		bool bHasPanel = true;
		/** None where they are walls like any others. */
		const FPassages* Passages = nullptr;
		/** None where the level has nothing of the second game's. */
		FAnnexPicture* Annex = nullptr;

		/** Which of the frame's sets a picture has that is said to be in a guest's, for who looks at it. */
		uint8 SetOf(uint8 Colours) const { return Colours == IGuest::HeroColours ? ColoursOfHeroes[static_cast<std::size_t>(State.Turn)] : Colours; }
		std::span<const FPicture> Pictures() const { return std::span(Output.Pictures).first(static_cast<std::size_t>(Output.PictureCount)); }
		/** Its rows, with those beside a panel. */
		int32 RowsInSight() const { return World.ViewHeight + World.ViewBelow; }
		bool SeesMore() const { return World.ViewWidth > PictureWidth || RowsInSight() > PlayHeight; }
		int32 ViewLeft() const;
		int32 ViewTop() const;
		/** What stands on the screen lies in the cells of the level below it, as in the original. */
		bool ScreenLiesInCells() const { return !Fit.HasOwnHud() && World.ViewHeight == PlayHeight; }
		/** Only of use where the screen has the level's pixels. */
		FScreenCorner ScreenCorner() const { return {ViewLeft() + (World.ViewWidth - PictureWidth) / 2, ViewTop()}; }
		/** What is in sight of the level, in whole cells of four pixels. */
		FBox View() const { return {ViewLeft() / PixelsPerColumn * PixelsPerColumn, ViewTop(), World.ViewWidth + PixelsPerColumn, RowsInSight()}; }
		FColourView ColourView() const;
	};
}
