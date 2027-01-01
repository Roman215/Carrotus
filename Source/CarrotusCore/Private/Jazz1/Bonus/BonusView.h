#pragma once

#include "Jazz1/Bonus/Bonus.h"

#include <optional>

namespace Carrotus::Jazz1
{
	/** From where a bonus stage is seen. */
	struct FBonusView
	{
		uint32 X = 0;
		uint32 Y = 0;
		int16 Angle = 0;
		int16 Height = FBonusState::GroundHeight;
	};

	/** Where a tile's middle is on the picture: the original's columns, its rows, and how far away it is. */
	struct FBonusPlace
	{
		int32 X = 0;
		int32 Y = 0;
		int32 Depth = 0;
	};

	/** The place a bonus stage is seen from at any moment between two steps. */
	struct FBonusSight
	{
		double X = 0;
		double Y = 0;
		double Angle = 0;
		double Height = FBonusState::GroundHeight;
		double Rise = 0;
	};

	/** Where a tile's middle is on the picture between its pixels. */
	struct FFinePlace
	{
		double X = 0;
		double Y = 0;
		double Depth = 0;
	};

	/** What lies more than so much farther than the player is not seen; the player's own depth is a little less than this. */
	inline constexpr int32 BonusDepthOffset = 100;

	/** The place of a tile as the original finds it, or nothing where the original does not look or does not draw. */
	std::optional<FBonusPlace> PlaceInOriginal(const FBonusView& View, int32 Column, int32 Row);
	/** The same for a picture with Margin more columns on both sides, which the original's numbers are too small for. */
	std::optional<FBonusPlace> PlaceInWide(const FBonusView& View, int32 Column, int32 Row, int32 Margin);
	/** The same without the original's rounding, up to where nothing of what stands there can be seen any more. */
	std::optional<FFinePlace> PlaceFinely(const FBonusSight& From, int32 Column, int32 Row, int32 Margin);
}
