#pragma once

#include "Jazz2/Play/Objects.h"

namespace Carrotus::Jazz2
{
	/** What the maker of a hit has of it. */
	enum class EReward : uint8
	{
		None,
		/** The object breaks, and may leave something behind. */
		Defeat,
		/** The same, but the object is not broken yet. */
		DefeatLater,
		/** It breaks and gives its points, no more. */
		Points,
	};

	/** An object at the moment it is hit. */
	struct FObjectHit
	{
		FStepContext& C;
		const FHit& By;
		int32 Index;
		FObject& O;
		/** Blasts stand for a shot in which every number is 0. */
		FObject& Shot;
		/** The player who fired it; null when it was no player. */
		FPlayer* Player;
		int32 Strength;
		EReward Reward = EReward::None;
		/** The shot does not burst. */
		bool bShotFliesOn = false;

		bool IsShot() const { return By.Shot > 0; }
		bool IsWithout(int32 ShotTraits) const { return (Shot.ShotTraits() & ShotTraits) == 0; }
	};

	enum class EAfterHit : uint8
	{
		/** The reward is due, if there is one. */
		Rewards,
		/** There is no reward, but the shot has done its work. */
		EndsShot,
		/** Nothing more happens, not even to the shot. */
		Ends,
	};

	/** The rules of the objects that are no common enemies. */
	EAfterHit HitTarget(FObjectHit& Hit);
	/** Shots that neither burn nor are a beam fly back from some objects; soon after a first time they burst instead. */
	void ThrowBackOrBurst(FObjectHit& Hit);
	void ThrowBack(FObjectHit& Hit);
}
