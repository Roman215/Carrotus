#pragma once

#include "Foundation/Types.h"

#include <array>
#include <span>

namespace Carrotus::Jazz2
{
	/** Brings sound in stereo from one rate to a higher one, as a card's filter smooths what it plays. */
	class FRateChanger
	{
	public:
		static constexpr std::size_t Taps = 32;

		FRateChanger(int32 InFrom, int32 InTo);

		/** Whether it has to be given another frame before the next can be taken. */
		bool Waits() const { return Behind >= To; }
		void Give(int16 Left, int16 Right);
		void Take(std::span<int16, 2> Out);

	private:
		int32 From = 0;
		int32 To = 0;
		/** How far the next frame to be taken is on the way from one given to the one after, in Toths. */
		int32 Behind = 0;
		std::array<std::array<float, 2>, Taps> Frames{};
	};
}
