#include "App/PlayedPace.h"

#include <SDL3/SDL_log.h>
#include <SDL3/SDL_stdinc.h>

#include <algorithm>
#include <numeric>

namespace Carrotus::Sdl
{
	namespace
	{
		constexpr double ToldSeconds = 10.0;
		constexpr double MillisecondsPerSecond = 1000.0;
	}

	std::string FPlayedPace::TextOf(std::vector<float> Seconds)
	{
		if (Seconds.empty())
		{
			return "no frames";
		}
		std::ranges::sort(Seconds);
		const double Together = std::accumulate(Seconds.begin(), Seconds.end(), 0.0);
		const auto At = [&Seconds](std::size_t InHundred) { return static_cast<double>(Seconds[(Seconds.size() - 1) * InHundred / 100]) * MillisecondsPerSecond; };
		char Text[160];
		SDL_snprintf(Text, sizeof(Text), "%d frames, %.1f a second, half of them within %.1f ms, 99 of 100 within %.1f ms, the longest %.1f ms",
			static_cast<int>(Seconds.size()), static_cast<double>(Seconds.size()) / Together, At(50), At(99), At(100));
		return Text;
	}

	void FPlayedPace::Count(double Seconds, double OwnSeconds)
	{
		All.push_back(static_cast<float>(Seconds));
		Lately.push_back(static_cast<float>(Seconds));
		LatelyOwn += OwnSeconds;
		LatelyTime += Seconds;
		if (LatelyTime >= ToldSeconds)
		{
			SDL_Log("%s; %.2f ms of each the program's own", TextOf(Lately).c_str(), LatelyOwn / static_cast<double>(Lately.size()) * MillisecondsPerSecond);
			Lately.clear();
			LatelyTime = LatelyOwn = 0.0;
		}
	}
}
