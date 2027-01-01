#pragma once

#include "Jazz2/Picture/LightCells.h"

#include <span>

namespace Carrotus::Jazz2
{
	/** Something that shines on a page. */
	struct FMenuLamp
	{
		enum class EKind : uint8
		{
			/** The larger it is, the wider and the higher. */
			Spot,
			/** Only wider. */
			Bar,
			/** Always as wide; the larger, the brighter. */
			Glow,
			/** A small bright disc. */
			Disc,
		};

		/** In pixels of the view. */
		int32 X = 0;
		int32 Y = 0;
		EKind Kind = EKind::Spot;
		int32 Size = 0;
	};

	/** The light on the menus' pages, which lamps leave where they were for a while. */
	class FMenuLight : FLightCells
	{
	public:
		/** After a step; gives the view its light. */
		void Step(FFrameView& View, std::span<const FMenuLamp> Lamps);
		void Reset() { Cells.clear(); LastColumn = -1; }

	private:
		void Add(const FMenuLamp& Lamp);
	};
}
