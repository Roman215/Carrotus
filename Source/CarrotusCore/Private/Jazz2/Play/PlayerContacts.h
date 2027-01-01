#pragma once

#include "Jazz2/Play/Objects.h"
#include "Jazz2/Play/Players.h"

namespace Carrotus::Jazz2
{
	inline constexpr int32 FirstDefeatSound = 0x9e;
	inline constexpr int32 AfterStomp = -0x46;

	/** How a player meets an object. */
	enum class EManner : uint8
	{
		Touches,
		/** Comes down on it, or rushes with sugar. */
		Stomps,
		SpecialMove,
		/** Runs fast into something frozen. */
		Rams,
	};

	struct FTouch
	{
		FStepContext& C;
		int32 Index;
		int32 Player;
		FObject& O;
		FPlayer& P;
		EManner Manner;
		/** The player bounces off what it has hit. */
		bool bBounces = false;
		bool bBreaks = false;
		/** 0 for none; what breaks without one sounds as the enemies do. */
		int32 Sound = 0;

		bool IsBlow() const { return Manner != EManner::Touches; }
		int32 Maker() const { return MakerOf(Player); }
	};

	inline void Hurt(FTouch& Touch)
	{
		HurtPlayer(Touch.C, Touch.Player, Touch.Index);
	}

	/** Faster than this a player breaks the ice around something by running into it. */
	inline constexpr int32 RamsIceFrom = 12 * Pixel;

	inline void Thaw(FTouch& Touch)
	{
		if (Touch.O.Frozen != 0)
		{
			AddIceShards(Touch.C, Touch.Index, EShards::Many);
		}
	}

	inline void Break(FTouch& Touch)
	{
		Touch.bBreaks = true;
		GivePoints(Touch.C, Touch.Maker(), Touch.Index);
	}

	inline void BounceSafely(FTouch& Touch, int32 SafeTime)
	{
		Touch.P.Invincible = SafeTime;
		Touch.bBounces = true;
	}

	inline void HopOff(FPlayer& P, int32 Speed)
	{
		P.SpeedY = -Speed - P.SpeedY / 2;
		P.AccelerationY = 0;
	}

	inline void HopOffStomp(FPlayer& P)
	{
		P.Stomp = FPlayer::NoStomp;
		HopOff(P, 8 * Pixel);
	}

	// EnemyContacts.cpp
	void TouchEnemy(FTouch& Touch);
	void TouchEnemyShot(FTouch& Touch);
	void TouchToughEnemy(FTouch& Touch);
	void TouchShell(FTouch& Touch);
	void TouchBoss(FTouch& Touch);
	void TouchRunner(FTouch& Touch);
	void TouchTurtle(FTouch& Touch);
	void TouchFencer(FTouch& Touch);
	void TouchUterus(FTouch& Touch);
	void TouchDevilDevan(FTouch& Touch);

	// ThingContacts.cpp
	void TouchCrate(FTouch& Touch);
	void TouchAmmoBox(FTouch& Touch);
	void TouchSpring(FTouch& Touch);
	void TouchMorph(FTouch& Touch);
	void TouchShield(FTouch& Touch);
	void TouchSaveSign(FTouch& Touch);
	void TouchCheshire(FTouch& Touch);
	void TouchCopter(FTouch& Touch);
	void TouchRock(FTouch& Touch);
	void TouchWeaponPower(FTouch& Touch);
	void TouchSwayingPiece(FTouch& Touch);
}
