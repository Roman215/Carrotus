#pragma once

#include "Jazz2/Picture/DrawContext.h"
#include "Jazz2/Play/RandomNumbers.h"

#include <optional>
#include <span>
#include <vector>

namespace Carrotus::Jazz2
{
	/** The letters of a page on the way to their places. Each page that begins has them come in another way. */
	class FFlyingLetters
	{
	public:
		enum class EWay : uint8
		{
			/** Out of a corner. */
			Corner,
			/** Turning about the middle, wider and wider. */
			Spiral,
			/** Out of the middle. */
			Middle,
			/** From beyond the edges. */
			Edges,
			/** From anywhere. */
			Anywhere,
			/** They stand still at first, but some have changed places. */
			Swapped,
			/** Thrown up from below. */
			Fountain,
			/** All of the page shrinks to its size. */
			Shrink,
			/** All of the page grows to its size. */
			Grow,
		};
		static constexpr int32 WayCount = 9;

		explicit FFlyingLetters(EWay InWay) : Way(InWay) {}

		/**
		 * Draws the letters of a step where they are by now, their shadows below them all. Field is what they fly about in, a part of
		 * the screen as high as it; Milliseconds a clock's.
		 */
		void Step(const FDrawContext& C, const FBox& Field, std::span<const FWrittenLetter> Letters, FRandomNumbers& Luck, int32 Milliseconds);

		EWay Now() const { return Way; }

	private:
		/** A place of a letter from the field's corner, and its speed, in 64ths of a pixel; in the first part of the fountain in 4096ths. */
		struct FFlight
		{
			int32 X = 0;
			int32 Y = 0;
			int32 SpeedX = 0;
			int32 SpeedY = 0;
		};

		void Begin(const FBox& Field, std::span<const FWrittenLetter> Letters, FRandomNumbers& Luck);
		void BeginSwapped(FRandomNumbers& Luck);
		/** A step towards the letters' places. */
		void Spring(const FBox& Field, std::span<const FWrittenLetter> Letters);
		/** Whether they still fly. */
		bool StepSpiral(const FBox& Field, std::span<const FWrittenLetter> Letters, int32 Passed);
		bool StepSpring(const FBox& Field, std::span<const FWrittenLetter> Letters, FRandomNumbers& Luck, bool bFirst, int32 Passed);
		bool StepFountain(const FBox& Field, std::span<const FWrittenLetter> Letters, FRandomNumbers& Luck);
		/** Draws them zoomed about the middle; false once they are there. */
		bool DrawZoomed(const FDrawContext& C, const FBox& Field, std::span<const FWrittenLetter> Letters);

		EWay Way;
		std::vector<FFlight> Flights;
		std::optional<int32> Since;
		int32 Pictures = 0;
		/** How many bits of Flights' places are parts of a pixel. */
		int32 PartBits = 6;
	};
}
