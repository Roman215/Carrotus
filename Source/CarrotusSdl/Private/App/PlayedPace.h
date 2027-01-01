#pragma once

#include "Foundation/Types.h"

#include <string>
#include <vector>

namespace Carrotus::Sdl
{
	/** How evenly the game is shown while nobody attends it, told in the log now and then. */
	class FPlayedPace
	{
	public:
		/** A frame took so long, the program's own work so much of it. */
		void Count(double Seconds, double OwnSeconds);
		/** Of all frames. */
		std::string Told() const { return TextOf(All); }

	private:
		static std::string TextOf(std::vector<float> Seconds);

		std::vector<float> All;
		/** The same since it was last told, their time together and the program's part of it. */
		std::vector<float> Lately;
		double LatelyTime = 0.0;
		double LatelyOwn = 0.0;
	};
}
