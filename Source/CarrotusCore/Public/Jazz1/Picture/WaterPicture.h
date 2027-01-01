#pragma once

#include "Jazz1/Picture/PictureContext.h"

#include <array>
#include <vector>

namespace Carrotus::Jazz1
{
	/** The row on the line of a level's water, which is wet in some places and dry in others. */
	class FWaterPicture
	{
	public:
		/**
		 * The level's own row on the line is wet once the water fell to it, and dry once it rose there or the view moved down or up to
		 * it. Columns that come into view are always wet.
		 */
		void Step(const FPictureContext& C);
		/** Goes over the level before anything is drawn on it. */
		void AddLine(const FPictureContext& C);
		/** Takes the first row of something that stands in the original's cells of four pixels, from Y on in the level. */
		void AddFirstRow(const FPictureContext& C, int32 Cell, int32 Y, int32 CellsWide, int32 Rows);
		/**
		 * What starts exactly on the line is wet from its first row on, one row sooner than all else, and its last cell stays so behind
		 * it on every other step until the water moves.
		 */
		void AddFirstRows(const FPictureContext& C);

	private:
		int32 Line = 0;
		/** The part of that row that is dry, in pixels of the level. */
		FBox Dry;
		/** The first rows of all that starts on the line in this step. */
		std::vector<FBox> FirstRows;
		std::array<std::vector<FBox>, 2> LeftCells;
	};
}
