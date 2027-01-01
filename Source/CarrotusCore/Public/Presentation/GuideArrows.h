#pragma once

#include "Presentation/Frame.h"
#include "Presentation/ImageSheet.h"

#include <array>
#include <span>
#include <vector>

namespace Carrotus
{
	/** The way from one place to another, in pixels. */
	struct FGuideWay
	{
		int32 X = 0;
		int32 Y = 0;

		CARROTUSCORE_API int32 Length() const;
		/** Clockwise from the right, in radians. */
		CARROTUSCORE_API float Angle() const;
	};

	/** What an arrow leads to, told by its colour: added to the numbers it is painted with. */
	enum class EGuided : uint8
	{
		Item = 0x10,
		Enemy = 0x20,
		Exit = 0x30,
	};

	/** Arrows that go around a player and point to things in the level. */
	class FGuideArrows
	{
	public:
		/** Paints one for each way onto the sheet, in a square of so many pixels. */
		CARROTUSCORE_API FGuideArrows(FImageSheet& Sheet, int32 InSize);

		/** The colour set they need, in which so much of a part is all of it. */
		CARROTUSCORE_API static FColourSet Colours(int32 Brightest);

		/** Turns the angle of each arrow by a step towards where its way leads. New ones come out of the first that was there. */
		CARROTUSCORE_API static void Turn(std::vector<float>& Angles, std::span<const FGuideWay> Ways);

		struct FArrow
		{
			uint8 Layer = 0;
			uint8 Colours = 0;
			uint32 Key = 0;
			EGuided Guided = EGuided::Item;
			/** What it goes around, and how many pixels from there. */
			int32 X = 0;
			int32 Y = 0;
			int32 Radius = 0;
			float Angle = 0.0f;
			/** How many pixels away the thing is. One so close would be hidden behind it, so that is seen through it. */
			int32 Away = 0;
		};
		CARROTUSCORE_API void Add(FFrame& Frame, const FArrow& Arrow) const;

	private:
		static constexpr std::size_t WayCount = 64;

		int32 Size;
		std::array<int32, WayCount> Images{};
	};
}
