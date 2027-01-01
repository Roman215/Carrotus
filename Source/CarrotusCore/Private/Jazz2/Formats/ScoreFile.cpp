#include "Jazz2/Formats/ScoreFile.h"

#include "Jazz2/Formats/ByteReader.h"

#include <algorithm>

namespace Carrotus::Jazz2
{
	namespace
	{
		constexpr std::size_t VersionSize = 4;
		constexpr std::size_t NameSize = 12;
	}

	std::size_t FHighScores::PlaceOf(int32 Score) const
	{
		return static_cast<std::size_t>(std::ranges::find_if(Lines, [Score](const FLine& Line) { return Line.Score <= Score; }) - Lines.begin());
	}

	void FHighScores::Insert(std::size_t Place, FLine Line)
	{
		if (Place < Count)
		{
			std::shift_right(Lines.begin() + static_cast<std::ptrdiff_t>(Place), Lines.end(), 1);
			Lines[Place] = std::move(Line);
		}
	}

	FHighScores FirstHighScores(const std::array<std::string, FHighScores::Count>& Names)
	{
		constexpr int32 Apart = 1000;
		FHighScores Scores;
		for (std::size_t Place = 0; Place < Names.size(); ++Place)
		{
			Scores.Lines[Place] = {Names[Place], static_cast<int32>(Names.size() - Place) * Apart};
		}
		return Scores;
	}

	TResult<FHighScores> ReadHighScores(std::span<const uint8> Bytes, std::string_view Version)
	{
		FByteReader Reader(Bytes);
		const bool bIsOurs = Reader.Text(VersionSize) == Version.substr(0, VersionSize);
		FHighScores Scores;
		for (FHighScores::FLine& Line : Scores.Lines)
		{
			Line.Name = Reader.Text(NameSize);
			Line.Score = Reader.S32();
		}
		if (!Reader.Ok() || !bIsOurs)
		{
			return MakeError("these are no high scores of this game");
		}
		return Scores;
	}

	std::vector<uint8> WriteHighScores(const FHighScores& Scores, std::string_view Version)
	{
		std::vector<uint8> Bytes;
		const auto AddText = [&Bytes](std::string_view Text, std::size_t Size)
		{
			for (std::size_t Place = 0; Place < Size; ++Place)
			{
				Bytes.push_back(Place < Text.size() ? static_cast<uint8>(Text[Place]) : uint8{0});
			}
		};
		AddText(Version, VersionSize);
		for (const FHighScores::FLine& Line : Scores.Lines)
		{
			AddText(std::string_view(Line.Name).substr(0, NameSize - 1), NameSize);
			for (int32 Shift = 0; Shift < 32; Shift += 8)
			{
				Bytes.push_back(static_cast<uint8>(static_cast<uint32>(Line.Score) >> Shift));
			}
		}
		return Bytes;
	}
}
