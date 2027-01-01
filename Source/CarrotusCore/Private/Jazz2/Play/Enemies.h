#pragma once

#include "Jazz2/Play/Objects.h"

#include <algorithm>
#include <array>
#include <cstdlib>
#include <limits>

namespace Carrotus::Jazz2
{
	/** States that several enemies share beside those of ObjectState. */
	namespace EnemyState
	{
		inline constexpr uint8 WalksOn = 5;
		inline constexpr uint8 Leaps = 6;
		inline constexpr uint8 Waits = 0x0c;
		inline constexpr uint8 Attacks = 0x10;
		inline constexpr uint8 Chases = 0x16;
		inline constexpr uint8 Turns = 0x1b;
		inline constexpr uint8 Rests = 0x1c;
		inline constexpr uint8 GoesHome = 0x1e;
	}

	template <std::size_t Count>
	int32 OneSoundOf(FStepContext& C, const std::array<int32, Count>& Sounds)
	{
		static_assert((Count & (Count - 1)) == 0);
		return Sounds[C.Random() & (Count - 1)];
	}

	// Enemies.cpp
	/** The last steps in the ice: it shakes and flickers. Lowest is where an object that shuns the water is held. */
	void ShowInIce(FStepContext& C, int32 Index, int32 Lowest = std::numeric_limits<int32>::max());
	/** The ice melts, and the object goes on. */
	void MeltOut(FStepContext& C, int32 Index);
	/** The same, but it breaks out with shards; true when it has. */
	bool BreakOut(FStepContext& C, int32 Index);

	/** What flies stays above the water. */
	inline int32 LowestPlace(const FStepContext& C)
	{
		return C.S.WaterLevel - 12 * Pixel;
	}
	inline void StayDry(const FStepContext& C, FObject& O)
	{
		O.Y = std::min(O.Y, LowestPlace(C));
	}
	void MeltDry(FStepContext& C, int32 Index);

	/** What enemies do alike when they are beaten, left behind, in the ice or between two walls; false for their own states. */
	bool StepAsUsual(FStepContext& C, int32 Index);
	/** Between two walls it only moves its legs, by the common clock. */
	void MarchInPlace(FStepContext& C, int32 Index);

	/** What lies ahead of one that walks. */
	enum class EWay : uint8
	{
		Free,
		Ends,
		HemmedIn,
	};
	EWay FindWay(FStepContext& C, const FObject& O);

	/** Speeds up towards a place, the more so the harder the game is. */
	void FlyAfter(const FStepContext& C, FObject& O, int32 X, int32 Y, int32 By);
	/** Goes back to where it came from, looking ahead when it is faster than TurnsFrom. */
	void FlyHome(const FStepContext& C, FObject& O, int32 TurnsFrom);
	bool IsAtHome(const FObject& O);

	void PlayLizardStep(FStepContext& C, const FObject& O);
	/** Something an enemy shoots or throws at players; nullptr when there is no room for it. */
	FObject* AddEnemyShot(FStepContext& C, int32 Index, EBehaviour Behaviour, uint16 Animation);
	/** How many steps one may ride a copter or a cat: its event says so in seconds. */
	int32 RideTimeOf(const FStepContext& C, const FObject& O);

	/** Goes on to the next picture after so many steps of its own counter; true when that was the last. */
	inline bool AnimateAfter(const FStepContext& C, FObject& O, int32 Steps)
	{
		if (++O.Counter <= Steps)
		{
			return false;
		}
		O.Counter = 0;
		++O.AnimationStep;
		return O.AnimationStep >= C.FrameCount(O.Animation);
	}

	/** The speed of one that takes a long and a short step by turns; Middle is the picture it is slowest in. */
	inline int32 Lumbering(const FObject& O, int32 Middle, int32 Least)
	{
		return (Sine((std::abs(O.AnimationStep - Middle) & 0xf) * 0x20) + Least) / 2 * O.Direction;
	}

	inline void LookAlong(FObject& O)
	{
		if (O.SpeedX != 0)
		{
			O.Direction = O.SpeedX < 0 ? -1 : 1;
		}
	}

	/** Every eighth step the next picture. */
	inline void AnimateSlowly(const FStepContext& C, FObject& O)
	{
		if ((C.S.Steps & 7) == 0)
		{
			++O.AnimationStep;
		}
		if (O.AnimationStep >= C.FrameCount(O.Animation))
		{
			O.AnimationStep = 0;
		}
		C.ShowStep(O);
	}

	/** The picture its animation shows at a time. */
	inline void ShowAtTime(const FStepContext& C, FObject& O, int32 Time)
	{
		O.AnimationStep = static_cast<int8>(static_cast<uint32>(Time) % static_cast<uint32>(std::max(C.FrameCount(O.Animation), 1)));
		C.ShowStep(O);
	}

	/** Begins another animation of its set. */
	inline void ChangeTo(const FStepContext& C, FObject& O, int32 Set, int32 Number)
	{
		O.Animation = C.AnimationOf(Set, Number);
		O.AnimationStep = 0;
	}

	constexpr int32 Towards(int32 Value, int32 Target, int32 By)
	{
		return Value < Target ? Value + By : Value > Target ? Value - By : Target;
	}

	inline void LookAt(FObject& O, int32 X)
	{
		if (X != O.X)
		{
			O.Direction = X < O.X ? -1 : 1;
		}
	}
	inline bool IsAhead(const FObject& O, int32 X)
	{
		return (O.Direction < 0 && X < O.X) || (O.Direction > 0 && X > O.X);
	}
	inline bool IsLevelWith(const FObject& O, int32 Y)
	{
		return std::abs((Y - O.Y) / Pixel) < 0x40;
	}

	/** How far its picture reaches ahead. */
	inline int32 FrontOf(const FStepContext& C, const FObject& O)
	{
		const FLoadedFrame& Frame = C.FrameOf(O);
		return (Frame.Hot.X + Frame.Width) * (O.Direction < 0 ? -Pixel : Pixel);
	}
	inline int32 FeetOf(const FStepContext& C, const FObject& O)
	{
		const FLoadedFrame& Frame = C.FrameOf(O);
		return (Frame.Height + Frame.Hot.Y) * Pixel;
	}

	/** Falls twice as fast as things do. */
	inline void FallHard(const FStepContext& C, FObject& O)
	{
		O.SpeedY = std::min(O.SpeedY + (O.Y > C.S.WaterLevel ? C.S.Gravity / 2 : C.S.Gravity * 2), 6 * Pixel);
	}

	/** In 64 steps straight to a place. */
	struct FGlide
	{
		static constexpr int32 Steps = 0x40;

		static void Begin(FObject& O, int32 X, int32 Y)
		{
			O.Own[3] = Steps;
			O.Own[4] = (X - O.X) / Steps;
			O.Own[5] = (Y - O.Y) / Steps;
		}
		/** True when it is there. */
		static bool Step(FObject& O)
		{
			O.X += O.Own[4];
			O.Y += O.Own[5];
			--O.Own[3];
			return O.Own[3] < 1;
		}
	};
}
