#pragma once

#include "Foundation/Result.h"
#include "Foundation/Types.h"

#include <array>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace Carrotus::Jazz2
{
	/** HiScores.j2h: the best games there have been, best first. */
	struct FHighScores
	{
		static constexpr std::string_view FileName = "HiScores.j2h";
		static constexpr std::size_t Count = 20;
		static constexpr std::size_t MostLetters = 7;

		struct FLine
		{
			std::string Name;
			int32 Score = 0;
		};
		std::array<FLine, Count> Lines;

		/** The line a new score takes, before the first that is no better; none where all are. */
		CARROTUSCORE_API std::size_t PlaceOf(int32 Score) const;
		CARROTUSCORE_API void Insert(std::size_t Place, FLine Line);
	};

	/** The scores before there is a file of them. */
	CARROTUSCORE_API FHighScores FirstHighScores(const std::array<std::string, FHighScores::Count>& Names);
	/** All files the game writes begin with the four letters of its version, and it reads no others. */
	CARROTUSCORE_API TResult<FHighScores> ReadHighScores(std::span<const uint8> Bytes, std::string_view Version);
	CARROTUSCORE_API std::vector<uint8> WriteHighScores(const FHighScores& Scores, std::string_view Version);
}
