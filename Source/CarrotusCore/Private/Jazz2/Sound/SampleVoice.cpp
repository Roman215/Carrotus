#include "Jazz2/Sound/SampleVoice.h"

#include <algorithm>
#include <cstdlib>
#include <limits>
#include <utility>

namespace Carrotus::Jazz2
{
	namespace
	{
		constexpr int32 FractionBits = 16;
		constexpr int64 One = int64{1} << FractionBits;
		constexpr int64 FractionMask = One - 1;

		int16 Fitting(int32 Value)
		{
			return static_cast<int16>(std::clamp<int32>(Value, std::numeric_limits<int16>::min(), std::numeric_limits<int16>::max()));
		}
	}

	FSideLevels LevelsAt(int32 Volume, int32 Place, bool bAround)
	{
		FSideLevels Levels;
		Levels.Right = Place * Volume >> 15;
		Levels.Left = Volume - Levels.Right;
		Levels.Right = bAround ? -Levels.Right : Levels.Right;
		return Levels;
	}

	void FSampleVoice::SetRate(uint32 ValuesInSecond, int32 FramesInSecond)
	{
		const auto Forward = static_cast<int32>(uint64{ValuesInSecond} * One / static_cast<uint64>(FramesInSecond));
		Step = LoopTo < LoopFrom ? -Forward : Forward;
	}

	void FSampleVoice::MoveTo(uint32 Value)
	{
		Place = int64{Value} << FractionBits;
		if (LoopTo < LoopFrom)
		{
			std::swap(LoopFrom, LoopTo);
			Step = -Step;
		}
	}

	/** Goes back to the loop's start, or turns at its end, having gone some values too far. */
	void FSampleVoice::GoRound(int64 Past)
	{
		if (bTurns)
		{
			std::swap(LoopFrom, LoopTo);
			Step = -Step;
		}
		Place = (int64{LoopFrom} + Past) * One + (Place & FractionMask);
	}

	void FSampleVoice::Move(int32 Frames)
	{
		Place += int64{Frames} * Step;
		const int64 Beyond = (Place >> FractionBits) - End();
		const int64 Past = Step < 0 ? -Beyond : Beyond;
		if (Past < 0)
		{
			return;
		}
		if (GoesRound())
		{
			// A loop shorter than a step would never catch up with it.
			const int64 Length = std::max<int64>(std::abs(int64{LoopTo} - int64{LoopFrom}), 1);
			GoRound(Past % Length);
		}
		else
		{
			bSounds = false;
		}
	}

	void FSampleVoice::AddAsOriginal(FSideLevels Levels, std::span<int16> Out)
	{
		// The original's multiplications have no room for the last bit of these.
		constexpr int64 Even = ~int64{1};
		auto Left = static_cast<int32>(Out.size() / 2);
		while (bSounds && Step != 0 && Left > 0)
		{
			const int64 Distance = std::clamp<int64>(End() - (Place >> FractionBits), -Left, Left);
			const int64 ToEnd = (Distance * One - (Place & FractionMask)) / Step + 1;
			const auto Frames = static_cast<int32>(std::clamp<int64>(ToEnd, 0, Left));
			if (!Levels.IsSilent())
			{
				int64 Here = Place & Even;
				for (std::size_t Frame = 0; Frame < static_cast<std::size_t>(Frames); ++Frame, Here += Step & Even)
				{
					const auto Share = static_cast<int32>((Here & FractionMask) >> 1);
					const int64 Position = Here >> FractionBits;
					const int32 Value = Fitting((ValueAt(Position) * (0x7fff - Share) + ValueAt(Position + 1) * Share) >> 15);
					Out[Frame * 2] = Fitting(Out[Frame * 2] + (Value * Levels.Left >> 16));
					Out[Frame * 2 + 1] = Fitting(Out[Frame * 2 + 1] + (Value * Levels.Right >> 16));
				}
			}
			Out = Out.subspan(static_cast<std::size_t>(Frames) * 2);
			Left -= Frames;
			Move(Frames);
		}
	}

	/** The value that is heard after another, which behind a loop's end is that of its start. */
	int32 FSampleVoice::ValueAfter(int64 Position) const
	{
		if (Step > 0 && GoesRound() && Position + 1 >= End())
		{
			return ValueAt(bTurns ? Position : int64{LoopFrom});
		}
		return ValueAt(Position + 1);
	}

	void FSampleVoice::AddClean(FSideLevels Levels, std::span<float> Out)
	{
		const float LeftLevel = static_cast<float>(Levels.Left) / One;
		const float RightLevel = static_cast<float>(Levels.Right) / One;
		auto Left = static_cast<int32>(Out.size() / 2);
		while (bSounds && Step != 0 && Left > 0)
		{
			// Forth it is past the end at the end itself, back only in front of it.
			const int64 Distance = Step > 0 ? End() * One - Place + Step - 1 : Place - (End() + 1) * One - Step;
			const auto Frames = static_cast<int32>(std::clamp<int64>(Distance / std::abs(int64{Step}), 0, Left));
			int64 Here = Place;
			for (std::size_t Frame = 0; Frame < static_cast<std::size_t>(Frames); ++Frame, Here += Step)
			{
				const int64 Position = Here >> FractionBits;
				const float Share = static_cast<float>(Here & FractionMask) / One;
				const auto First = static_cast<float>(ValueAt(Position));
				const float Value = First + (static_cast<float>(ValueAfter(Position)) - First) * Share;
				Out[Frame * 2] += Value * LeftLevel;
				Out[Frame * 2 + 1] += Value * RightLevel;
			}
			Out = Out.subspan(static_cast<std::size_t>(Frames) * 2);
			Left -= Frames;
			Move(Frames);
		}
	}
}
