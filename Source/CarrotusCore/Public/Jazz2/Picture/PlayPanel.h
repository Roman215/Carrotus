#pragma once

#include "Foundation/Colour.h"
#include "Presentation/Frame.h"

#include <vector>

namespace Carrotus
{
	class FImageSheet;
}

namespace Carrotus::Jazz2
{
	struct FLook;
	struct FPlayState;
	struct FPlayWorld;

	/** Which level of which episode one is, both counted from 1; 0 where no episode leads to it. */
	struct FPlaceInGame
	{
		int32 Episode = 0;
		int32 Level = 0;
	};

	/** Shows what a player who is alone has in a panel below the level, in place of the signs in the corners of the view. */
	class IPlayPanel
	{
	public:
		virtual ~IPlayPanel() = default;

		/** Its size in its own pixels. */
		static constexpr int32 Width = 320;
		static constexpr int32 Height = 33;
		/** Where the face beside the number of lives begins. */
		static constexpr int32 FaceColumn = 88;

		/** Look is the player's, or none. */
		virtual void PutOn(FImageSheet& Sheet, const FLook* Look) = 0;
		virtual const FColourSet& Colours() const = 0;
		/** Goes on to a step of play: from the one before, or at once from anywhere else. */
		virtual void GoTo(const FPlayWorld& World, const FPlayState& State, const FPlaceInGame& Place) = 0;
		/** In its own pixels. Pictures are in its own colours, or in the level's where they have none; the face that a look brings has that one's. */
		virtual void Show(uint8 OwnColours, uint8 ColoursOfLook, std::vector<FFrameItem>& Items) const = 0;
		/** What its game says as a level begins, over the level: as wide as the panel, and from the top of the screen. */
		virtual void Greet(uint8 OwnColours, std::vector<FFrameItem>& Items) const = 0;
	};

	/** Where the panel lies and what is seen above it, in pixels of the display, how large its own are, and how many rows more than the level's the picture has for it; none where it is not there. */
	struct FPanelFit
	{
		FBox Window;
		FBox Above;
		FPixelScale Scale;
		int32 Rows = 0;
		/** Whether it leaves room on both sides, where the level is seen in those rows too. */
		bool bIsBesideLevel = false;
		/** The column of the signs' pixels that lies over the face beside the lives. */
		int32 FaceColumn = 0;
	};
}
