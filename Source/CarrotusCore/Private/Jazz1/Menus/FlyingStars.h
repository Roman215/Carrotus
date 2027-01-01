#pragma once

#include "Foundation/Colour.h"
#include "Jazz1/Dice.h"
#include "Jazz1/Menus/MenuPage.h"

#include <array>

namespace Carrotus::Jazz1
{
	/** The numbers of the sky and of the stars before it, the sky last. */
	inline constexpr std::size_t FirstStarColour = 0xe0;
	/** From black to white over the blue of a distant sun, in 64 shades. */
	void AddStarColours(FColourSet& Colours);

	/**
	 * Stars that fly towards the viewer. Each darkens what it covers a little, and is taken off again a moment later, by a
	 * second star that follows it.
	 */
	class FFlyingStars
	{
	public:
		explicit FFlyingStars(FDice& Dice);

		/** More of them come as long as there is time to draw them. */
		void Grow();
		void Step(FMenuPage& Page);

	private:
		static constexpr int32 Count = 512;
		static constexpr int32 FirstCount = 0x1f;

		struct FStar
		{
			int32 X = 0;
			int32 Y = 0;
			int32 Depth = 0;
			/** Of the one that follows. */
			int32 TrailDepth = 0;
		};

		struct FSpot
		{
			int32 X = 0;
			int32 Y = 0;
		};

		static FSpot SpotOf(const FStar& Star, int32 Depth);
		static bool IsInside(const FMenuPage& Page, FSpot Spot);

		std::array<FStar, Count> Stars{};
		int32 Last = FirstCount;
		int32 Goal = FirstCount;
	};
}
