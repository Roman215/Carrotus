#pragma once

#include "Foundation/Result.h"
#include "Foundation/Types.h"

#include <array>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace Carrotus::Jazz1
{
	struct FHighScore
	{
		static constexpr std::size_t MostLetters = 7;

		std::string Name;
		/** Ten times the points that play counts. */
		int32 Score = 0;
	};

	/** HISCORES: the best of each episode. */
	struct FHighScores
	{
		static constexpr std::string_view FileName = "HISCORES";
		static constexpr std::size_t Count = 10;
		/** What nobody has beaten yet. */
		static constexpr int32 FirstScore = 10000;

		std::array<FHighScore, Count> Best;
	};

	/** The scores before there is a file of them. */
	CARROTUSCORE_API FHighScores FirstHighScores(const std::array<std::string, FHighScores::Count>& Names);
	CARROTUSCORE_API TResult<FHighScores> ReadHighScores(std::span<const uint8> Bytes);
	CARROTUSCORE_API std::vector<uint8> WriteHighScores(const FHighScores& Scores);
}
