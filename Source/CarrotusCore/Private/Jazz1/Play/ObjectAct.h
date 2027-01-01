#pragma once

#include "Jazz1/Play/Objects.h"

#include <optional>

namespace Carrotus::Jazz1
{
	/** One object's step: the object, and what its behaviour makes known to the common part. */
	struct FObjectAct
	{
		FPlayContext& C;
		int32 Index;
		FObject& Object;
		uint8 Mode = 0;
		uint8 Shift = 0;
		/** Its behaviour has shown it already, or wants it unseen. */
		bool bShown = false;
		/** What it moved beside whole columns, in pixels. */
		int16 Slide = 0;
		/** Of the picture it shows. */
		uint16 Sprite = 0;
		int32 Height = 0;

		FPlayer& Player() const { return C.S.Player; }
		/** The event of its number: its own, unless another object let it go. */
		FEvent& Event() const { return C.S.Events[Object.Number & 0x7fu]; }
		int32 Width() const { return C.SpriteWidth(Sprite); }
		int32 MiddleColumn() const { return (C.SpriteWidth(Sprite) >> 1) + Object.X; }
		bool IsOnGround() const { return !C.IsFree(Object.Y + 2 + Height, MiddleColumn()); }

		/** Whether its time to move has come, which then starts anew. */
		bool IsDue()
		{
			if (Object.MoveTimer <= Object.MoveWait)
			{
				return false;
			}
			Object.MoveTimer = 0;
			return true;
		}

		int8 DirectionToPlayer() const
		{
			return static_cast<int8>(Object.X < Player().Column ? 1 : Object.X > Player().Column ? -1 : 0);
		}

		void MoveX(int32 By) { Object.X = static_cast<int16>(Object.X + By); }
		void MoveY(int32 By) { Object.Y = static_cast<int16>(Object.Y + By); }
		void Vanish() { C.S.ObjectUsed[static_cast<std::size_t>(Index)] = 0; }

		void Show(uint8 WithMode, int32 WithShift, int32 Frame, uint8 Animation)
		{
			C.ShowAnimation(WithMode, WithShift, Frame, Object.Y, Object.X, Animation);
			bShown = true;
		}
		void PlayOwnSound() { C.PlaySoundAt(Object.X - C.S.Camera.Column, Object.Sound); }
		/** The ground shakes for everybody. */
		void ShakeUpAndDown(uint16 Range) { Shake(&FCamera::ShakeY, Range); }
		void ShakeAside(uint16 Range) { Shake(&FCamera::ShakeX, Range); }
		void Shake(int16 FCamera::*Way, uint16 Range)
		{
			const auto By = static_cast<int16>(C.Random(Range) - Range / 2);
			for (int32 Player = 0; Player < C.S.PlayerCount; ++Player)
			{
				C.S.Of(Player).Camera.*Way = By;
			}
		}
	};

	/** Columns and the pixels beside them, for things that move finer than the grid. */
	struct FAcross
	{
		int16 Columns = 0;
		uint8 Shift = 0;
	};
	FAcross SplitPixels(int32 Pixels);

	/** Puts a block into the level, in sight at once. */
	void PutBlock(FPlayContext& C, uint8 Block, int32 TileY, int32 TileX);
	/** Lets one of a boss's hunters or companions go, which knows whose it is. */
	void SpawnCompanion(FObjectAct& Act, uint8 Angle, int32 Y, int32 Column);
	/** Counts a boss, lets everything sleep and sends the view to the sums. */
	void EndBoss(FObjectAct& Act, int32 CameraX, int32 CameraY);

	/** Does what the object's behaviour says. */
	void Behave(FObjectAct& Act);
	/** The animation it shows while it does nothing; none where it is unseen. */
	std::optional<uint8> LooksAtRest(const FObjectAct& Act);

	// Walkers, flyers and other small things
	void Patrol(FObjectAct& Act);
	void FollowPlayer(FObjectAct& Act, bool bOnlyUnseen);
	void WalkAndFall(FObjectAct& Act, bool bComesBack);
	void FollowPath(FObjectAct& Act, uint8 Path, bool bUnderWater);
	void FlyAcross(FObjectAct& Act);
	void FlyUpAndDown(FObjectAct& Act);
	void SwingAcross(FObjectAct& Act);
	void KeepLevelWithPlayer(FObjectAct& Act);
	void Prowl(FObjectAct& Act);
	void Hop(FObjectAct& Act);
	void Rise(FObjectAct& Act);

	// Things that fall, carry and throw
	void FallToGround(FObjectAct& Act);
	void Sink(FObjectAct& Act);
	void Rain(FObjectAct& Act);
	void Float(FObjectAct& Act);
	void Roll(FObjectAct& Act);
	void SlideAlong(FObjectAct& Act);
	void LoadCannon(FObjectAct& Act);

	// Things on arms and paths
	void Circle(FObjectAct& Act);
	void SwingOnArc(FObjectAct& Act);
	void TurnOnChain(FObjectAct& Act);
	void SwingOnChain(FObjectAct& Act);
	void CrawlInSegments(FObjectAct& Act);
	void SwayBridge(FObjectAct& Act);

	// The big ones
	void FightInShell(FObjectAct& Act);
	void FightFromAir(FObjectAct& Act);
	void FightByStorming(FObjectAct& Act);
	void FightByLeaping(FObjectAct& Act);
	void FightWithFollowers(FObjectAct& Act);
	void FollowLeader(FObjectAct& Act);
	void FightWithTwoWeapons(FObjectAct& Act);
	void FightWithFire(FObjectAct& Act);
	void FightFromBlocks(FObjectAct& Act);
	void HuntPlayer(FObjectAct& Act);
	void FightInWhirl(FObjectAct& Act);
	void CircleBoss(FObjectAct& Act);
	/** The one made of blocks falls apart, which takes the whole step. */
	void CollapseBlocks(FObjectAct& Act);
}
