#pragma once

#include "Jazz2/Play/ObjectHits.h"

namespace Carrotus::Jazz2
{
	/** States that things have beside those every object has, once they are hit or touched. */
	namespace TargetState
	{
		inline constexpr uint8 IsHit = 0x0e;
		inline constexpr uint8 Springs = 0x0f;
		inline constexpr uint8 Opens = 0x10;
		inline constexpr uint8 Ends = 0x11;
		inline constexpr uint8 Attacks = 0x1d;
	}

	/** Steps for which a thing shines after a hit. */
	inline constexpr uint8 HitFlash = 5;
	inline constexpr int32 BreakingSound = 0x6a;

	// EnemyHits.cpp
	EAfterHit HitUterusBall(FObjectHit& Hit);
	void HitTurtleShell(FObjectHit& Hit);
	void HitBoss(FObjectHit& Hit);
	void HitSkeleton(FObjectHit& Hit);
	void HitDoggy(FObjectHit& Hit);
	void HitTurtle(FObjectHit& Hit);
	void HitQueen(FObjectHit& Hit);
	void HitFloatingSucker(FObjectHit& Hit);
	void HitFloatLizard(FObjectHit& Hit);
	void HitUterus(FObjectHit& Hit);
	EAfterHit HitDevilDevan(FObjectHit& Hit);
	void HitRobot(FObjectHit& Hit);

	// SceneryHits.cpp
	void HitBarrel(FObjectHit& Hit);
	EAfterHit HitTnt(FObjectHit& Hit);
	void HitSuperRedGem(FObjectHit& Hit);
	EAfterHit HitCage(FObjectHit& Hit);
	void HitRock(FObjectHit& Hit);
	EAfterHit HitShotScenery(FObjectHit& Hit);
	EAfterHit HitBombScenery(FObjectHit& Hit);
	EAfterHit HitCollapsingScenery(FObjectHit& Hit);
	void HitStompScenery(FObjectHit& Hit);
	void HitPole(FObjectHit& Hit);
	void PushPlatform(FObjectHit& Hit);
}
