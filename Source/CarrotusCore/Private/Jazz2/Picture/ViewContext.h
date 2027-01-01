#pragma once

#include "Jazz2/Picture/DrawContext.h"
#include "Jazz2/Picture/PlayPicture.h"
#include "Jazz2/Play/PlayOutput.h"
#include "Jazz2/Play/PlayState.h"
#include "Jazz2/Play/StepContext.h"

namespace Carrotus::Jazz2
{
	class FFrontWalls;
	class FHiddenTiles;
	class FShieldPictures;

	/** The layers of a frame that one view has: those of the level's tiles by their numbers, and these. */
	namespace ViewLayer
	{
		/** What moves in the level, whichever tiles it is drawn after. */
		inline constexpr int32 Things = LayerCount;
		/** What is of the level, but stands still in the view. */
		inline constexpr int32 InView = LayerCount + 1;
		/** What stands still on the screen, perhaps in pixels of another size. */
		inline constexpr int32 Screen = LayerCount + 2;
		inline constexpr int32 Count = LayerCount + 3;
	}

	/** What one player sees after a step, and the frame it is drawn into. */
	struct FViewContext : FDrawContext
	{
		const FPlayWorld& World;
		const FPlayState& State;
		const FPlayOutput& Output;
		const FShieldPictures& Shields;
		/** For a view that shows more than the original's; none for others. */
		const FHiddenTiles* Hidden;
		/** Where they are seen through; none otherwise. */
		const FFrontWalls* FrontWalls;
		const FPlayArt& Art;
		/** The step before, from which things are on their way; none where nothing leads from it to this one. */
		const FFrame* Previous = nullptr;
		int32 Index = 0;
		/** What a picture leaves to luck goes on from where the step ended; the next step does not know of it. */
		FRandomNumbers& Luck;
		/** The level stands still in the dusk behind something else. */
		bool bIsDusk = false;
		/** Something else is drawn before the level. */
		bool bIsCovered = false;
		/** What the player has is shown below the level. */
		bool bHasPanel = false;
		/** Where the face beside the lives begins, in the view or in the panel below it. */
		int32 FaceColumn = 0;
		FSignsFit Signs;
		/** How far the signs' picture begins from the view's corner to the left and up, in pixels of the display. */
		int32 AsideX = 0;
		int32 AsideY = 0;

		/** Where the level is seen: in the view, and in the rows below it beside a panel. */
		FBox Seen() const { return {Window.X, Window.Y, Window.Width, Window.Height + World.ViewBelow}; }

		/** For what is drawn on the screen: the window is the view in pixels of the signs. */
		FViewContext OnScreen() const
		{
			FViewContext Screen = *this;
			if (Signs.IsOwn())
			{
				const FBox Shown = Signs.OnDisplay(Window);
				Screen.Window = Signs.InSigns(Window);
				Screen.AsideX = Window.X * Signs.Level.X - Shown.X;
				Screen.AsideY = Window.Y * Signs.Level.Y - Shown.Y;
			}
			return Screen;
		}
		/** The layer of what is drawn there. */
		FFrameLayer ScreenLayer() const
		{
			return Signs.IsOwn() ? FFrameLayer{.Window = Signs.OnDisplay(Window), .Scale = Signs.Signs} : FFrameLayer{.Window = Window};
		}
		/** Where on the screen a place in the view lies, both in 65536ths of their pixels. */
		int32 OnScreenX(int32 X) const { return static_cast<int32>((int64{X} * Signs.Level.X + int64{AsideX} * Pixel) / Signs.Signs.X); }
		int32 OnScreenY(int32 Y) const { return static_cast<int32>((int64{Y} * Signs.Level.Y + int64{AsideY} * Pixel) / Signs.Signs.Y); }

		const FPlayer& Player() const { return State.Players[static_cast<std::size_t>(Index)]; }
	};

	/** Adds the view's layers to the frame, each where the player's camera has it. */
	void AddLayers(const FViewContext& C);
	/** The tiles of a layer of the level that are in sight. */
	void AddTiles(const FViewContext& C, int32 Layer);
	/** What a picture on the step's list shows. */
	void AddThing(const FViewContext& C, const FPicture& Picture);
	/** The things that are drawn right after a layer's tiles. */
	void AddThings(const FViewContext& C, int32 Layer);
	/** The sparks, drops, flakes and splinters. */
	void AddParticles(const FViewContext& C);
	/** A level's water, before all that is drawn so far. */
	void AddWater(const FViewContext& C);
}
