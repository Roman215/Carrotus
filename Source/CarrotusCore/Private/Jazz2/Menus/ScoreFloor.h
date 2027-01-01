#pragma once

#include "Jazz2/Formats/ScoreFile.h"
#include "Jazz2/Picture/DrawContext.h"

#include <vector>

namespace Carrotus::Jazz2
{
	/** The high scores, written on a floor that comes out of the dark towards the player. */
	class FScoreFloor
	{
	public:
		/** The place of a line on the floor when it stands right before the player. */
		static constexpr int32 PlaceOfLine(int32 Line) { return (Line + 1) * PerLine; }
		static constexpr int32 PerLine = 0x400;

		void Write(const FDrawContext& C, const FHighScores& Scores);
		void WriteLine(const FDrawContext& C, int32 Line, const FHighScores::FLine& Score);
		void Draw(const FDrawContext& C, int32 Place) const;

	private:
		static constexpr int32 Side = 128;
		static constexpr int32 RowsOfLine = 32;
		static constexpr int32 RowCount = static_cast<int32>(FHighScores::Count) * RowsOfLine;
		/** Letters have shades below this one, and the floor itself none. */
		static constexpr int32 Clear = 0xf;

		void WriteLetters(const FDrawContext& C, int32 Animation, std::string_view Text, int32 X, int32 Row, int32 Closer);
		int32 ShadeAt(int32 Column, int32 Row) const;
		int32 SmoothShadeAt(int32 U, int32 V) const;

		std::vector<uint8> Shades;
	};
}
