#pragma once

#include "Jazz1/Play/ThingsLeft.h"
#include "Presentation/GuideArrows.h"

#include <span>
#include <vector>

namespace Carrotus::Jazz1
{
	struct FPictureContext;

	/** What a view was last shown the way to. */
	struct FGuidedTo
	{
		static constexpr int32 Nowhere = -1;

		int32 Tile = Nowhere;
		/** Where each arrow is and points, clockwise from the right, in radians. */
		std::vector<float> Angles;
		/** Room for what is left and the ways there, kept from step to step. */
		std::vector<FThingLeft> Left;
		std::vector<FGuideWay> Ways;
	};

	/**
	 * Shows a player the way to what they wish for of a level's enemies and items: an arrow that goes around them and points to whatever is
	 * nearest. Where none is left or wished for, there is one to each way out, if they want those.
	 */
	class FGuide
	{
	public:
		/** Paints its pictures onto the sheet. */
		explicit FGuide(FImageSheet& Sheet) : Arrows(Sheet, SizeOfArrow) {}

		/** In the original's 64 steps of light, as a level's own. */
		static const FColourSet& Colours();

		void Show(const FPictureContext& C, const FGuideWishes& Wishes, FGuidedTo& To) const;

	private:
		const FThingLeft* Choose(const FPictureContext& C, const FGuideWishes& Wishes, FGuidedTo& To) const;
		void Point(const FPictureContext& C, std::span<const FThingLeft> Things, FGuidedTo& To) const;

		static constexpr int32 SizeOfArrow = 21;

		FGuideArrows Arrows;
	};
}
