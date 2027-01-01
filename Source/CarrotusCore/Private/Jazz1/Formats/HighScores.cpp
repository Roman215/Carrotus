#include "Jazz1/Formats/HighScores.h"

#include "Foundation/LittleEndian.h"
#include "Jazz1/Formats/PackedFile.h"

#include <algorithm>

namespace Carrotus::Jazz1
{
	namespace
	{
		constexpr std::size_t NameField = FHighScore::MostLetters + 1;
		constexpr std::size_t EntrySize = NameField + 4;
	}

	FHighScores FirstHighScores(const std::array<std::string, FHighScores::Count>& Names)
	{
		FHighScores Scores;
		for (std::size_t Index = 0; Index < Names.size(); ++Index)
		{
			Scores.Best[Index] = {Names[Index], FHighScores::FirstScore};
		}
		return Scores;
	}

	TResult<FHighScores> ReadHighScores(std::span<const uint8> Bytes)
	{
		FPackedFile File(Bytes);
		FHighScores Scores;
		for (FHighScore& Entry : Scores.Best)
		{
			Entry.Name = File.Text(NameField);
			std::array<uint8, 4> Score{};
			File.Raw(Score);
			Entry.Score = LittleEndian::ReadS32(Score, 0);
		}
		if (File.HasFailed())
		{
			return MakeError("the high scores are damaged");
		}
		return Scores;
	}

	std::vector<uint8> WriteHighScores(const FHighScores& Scores)
	{
		std::vector<uint8> Bytes(FHighScores::Count * EntrySize);
		for (std::size_t Index = 0; Index < Scores.Best.size(); ++Index)
		{
			const FHighScore& Entry = Scores.Best[Index];
			const std::span<uint8> Field = std::span(Bytes).subspan(Index * EntrySize, EntrySize);
			const std::size_t Length = std::min(Entry.Name.size(), FHighScore::MostLetters);
			Field[0] = static_cast<uint8>(Length);
			std::copy_n(Entry.Name.begin(), Length, Field.begin() + 1);
			LittleEndian::WriteU32(Field, NameField, static_cast<uint32>(Entry.Score));
		}
		return Bytes;
	}
}
