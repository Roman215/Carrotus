#pragma once

#include "Foundation/Types.h"

#include <span>

namespace Carrotus::Jazz2
{
	/** What a sound's values are multiplied by for either side, in 65536ths; one below 0 turns them round. */
	struct FSideLevels
	{
		int32 Left = 0;
		int32 Right = 0;

		bool IsSilent() const { return Left == 0 && Right == 0; }
	};

	/** A place between the sides. */
	struct FPan
	{
		static constexpr uint16 Middle = 0x4000;
		static constexpr uint16 Mask = 0x7fff;
		/** From all around: the right side is the left one's reverse. */
		static constexpr uint16 Around = 0x8000;
	};

	/** Volume is up to 7fffh; Pan from 0 on the left to 7fffh on the right, and Around may be added. */
	FSideLevels LevelsAt(int32 Volume, int32 Place, bool bAround);

	/** One sound on its way. A plain value that reads the sound it is given, which has to outlast it. */
	struct FSampleVoice
	{
		std::span<const int16> Values;
		bool bSounds = false;
		bool bLoops = false;
		/** Plays its loop forth and back. */
		bool bTurns = false;
		/** Loops only until it is let go. */
		bool bLoopsWhileHeld = false;
		bool bLetGo = false;
		/** Where the loop goes on, and where it is left; the other way round while it is played back. */
		uint32 LoopFrom = 0;
		uint32 LoopTo = 0;
		/** How far it has come, in 65536ths of a value. */
		int64 Place = 0;
		/** What it moves on in a frame, below 0 while it is played back. */
		int32 Step = 0;

		/** Moves on so many values a second from now on. */
		void SetRate(uint32 ValuesInSecond, int32 FramesInSecond);
		/** Goes on from another value, forth; one that has come to its end stays silent. */
		void MoveTo(uint32 Value);

		/**
		 * Adds its next frames, left and right in turn, just as the original does: rounded down with every voice, kept to what
		 * fits, and with the value behind a loop's end sounding once before it goes back.
		 */
		void AddAsOriginal(FSideLevels Levels, std::span<int16> Out);
		/** The same without any of that: Out is full at 32768 and may be more. */
		void AddClean(FSideLevels Levels, std::span<float> Out);

	private:
		bool GoesRound() const { return bLoops && (!bLoopsWhileHeld || !bLetGo || Step < 0); }
		int64 End() const { return GoesRound() ? int64{LoopTo} : static_cast<int64>(Values.size()); }
		int32 ValueAt(int64 Position) const
		{
			return Position >= 0 && Position < static_cast<int64>(Values.size()) ? Values[static_cast<std::size_t>(Position)] : 0;
		}
		int32 ValueAfter(int64 Position) const;
		void Move(int32 Frames);
		void GoRound(int64 Past);
	};
}
