#pragma once

#include "Jazz2/Play/StepContext.h"

namespace Carrotus::Jazz2
{
	// One routine for each behaviour, called once a step with the object's number.
#define CARROTUS_JAZZ2_DECLARE(Name) void Step##Name(FStepContext& C, int32 Index);
	CARROTUS_JAZZ2_BEHAVIOURS(CARROTUS_JAZZ2_DECLARE)
#undef CARROTUS_JAZZ2_DECLARE

	// ObjectBehaviours.cpp
	/** An object does what its behaviour says. */
	void StepBehaviour(FStepContext& C, int32 Index);

	// GameStep.cpp
	/** Every animated tile shows the picture it has at this step. */
	void StepTiles(const FPlayWorld& World, FPlayState& State);

	// ObjectTemplates.cpp
	/** What an object made from an event is to begin with. */
	void MakeTemplates(const FPlayWorld& World, std::span<FObject, 256> Templates);
	/** The set an event's pictures come from; 0 for none. */
	int32 SetOfEvent(int32 Number);
	/** The set of the sign above a warp that costs coins; 0 for none. */
	int32 SetOfWarp(int32 Coins);

	// LevelSets.cpp -----------------------------------------------------------------------------------------------------
	inline constexpr int32 NoSet = -1;
	/** The sets of pictures that every level has, in the order it loads them in. */
	std::span<const int32> UsualSets();
	/** The one that an event of a level needs besides; NoSet for one that needs none. */
	int32 SetOfWord(uint32 Word);
	/** Whether an event is for another difficulty, or for several players. */
	bool IsLeftOut(uint32 Word, const FPlayWorld& World);

	// ObjectList.cpp ----------------------------------------------------------------------------------------------------
	/** Makes an object where a place is free; 0 when none is. */
	int32 AddObject(FStepContext& C, int32 X, int32 Y, int32 Number, int32 Maker);
	/** The same where a picture's gun is, looking where its owner looks. */
	int32 AddAtGun(FStepContext& C, int32 Index, int32 Number);
	void AddEffect(FStepContext& C, int32 X, int32 Y, int32 Animation);
	void AddFlash(FStepContext& C, int32 X, int32 Y);
	/** Takes an object away. Its numbers stay to be read until another takes its place, as many routines go on after it. */
	void DeleteObject(FStepContext& C, int32 Index);
	/** Takes it away and lets its event make another when a player comes near again. */
	void PutToSleep(FStepContext& C, int32 Index);
	/** A defeated object goes over to its last animation; things that are no enemies are simply gone. */
	void Defeat(FStepContext& C, int32 Index);

	bool IsNearPlayers(const FStepContext& C, int32 X, int32 Y);
	bool IsInLevel(const FStepContext& C, int32 X, int32 Y);

	struct FNearest
	{
		/** A player's or an object's number, -1 for none. */
		int32 Index = -1;
		/** The square of how many pixels it is away, or what was asked for. */
		int32 Distance = 0;
	};
	/** The player nearest to an object within a distance, given as its square. */
	FNearest FindPlayer(const FStepContext& C, int32 Index, int32 Distance);
	/** The nearest object made from an event, in any state where State is negative. */
	int32 FindObject(const FStepContext& C, int32 X, int32 Y, int32 Distance, int32 Number, int32 State = -1);

	/** So many tiles to each side of a player are awake. */
	inline constexpr int32 TilesAwake = 20;
	/** Makes all objects around where a player comes to life, or all of the level where players are against one another. */
	void WakeAtStart(FStepContext& C, int32 Player);
	/** Makes those in the rows and columns that came near since the last step. */
	void WakeAround(FStepContext& C, int32 Player);
	/** Makes those besides that a wide view shows. */
	void WakeInSight(FStepContext& C, int32 Player);
	void StepObjects(FStepContext& C);

	// ObjectMoves.cpp ---------------------------------------------------------------------------------------------------
	/** Lowers an object until its lower edge meets something solid. */
	void PutOnGround(FStepContext& C, int32 Index);
	/** The same by the spot its picture stands on, from a little above. */
	void StandOnGround(FStepContext& C, int32 Index);
	/** Walks, falls, and turns at walls and edges. */
	void Walk(FStepContext& C, int32 Index);
	/** Bobs up and down in its place. */
	void Hover(FStepContext& C, int32 Index);
	/** Flies in a curve and bounces until it lies still. */
	void Tumble(FStepContext& C, int32 Index);
	/** A step of the last animation, after which it is gone. */
	void Vanish(FStepContext& C, int32 Index);
	/** The same with a light that dies away. */
	void Explode(FStepContext& C, int32 Index);
	/** The ice melts a little; when it is gone the object goes on with what it did. */
	inline void Thaw(FObject& O)
	{
		if (O.Frozen != 0)
		{
			--O.Frozen;
		}
		if (O.Frozen == 0)
		{
			O.State = O.StateBefore;
		}
	}
	/** Falls through the air as light things do under water. */
	int32 GravityAt(const FStepContext& C, int32 Y, int32 LessUnderWater = 4);

	/** Breaks the ice around an object or, from ObjectMaker::FirstPlayer on, a player. */
	enum class EShards : uint8
	{
		Some,
		Many,
		Few,
	};
	void AddIceShards(FStepContext& C, int32 Who, EShards Count);
	/** The shards alone, wherever the ice was. */
	void ScatterIce(FStepContext& C, int32 X, int32 Y, EShards Count);

	// Credit goes to the player whose shot or foot it was.
	void GivePoints(FStepContext& C, int32 Maker, int32 Index);
	/** The sound of taking things: one after another it climbs and comes down again. */
	void PlayTakingSound(FStepContext& C, int32 X, int32 Y);

	// Contacts ----------------------------------------------------------------------------------------------------------
	/** A shot looks for whom it hits. */
	void StepShotContacts(FStepContext& C, int32 Index);
	/** The players who touch an object take it, are hurt by it or hurt it. */
	void StepPlayerContacts(FStepContext& C, int32 Index);
	struct FHit
	{
		/** Who fired it. */
		int32 Maker = 0;
		/** 0 for blasts and blows, which come without one. */
		int32 Shot = 0;
		/** Of a blast; a shot brings its own. */
		int32 Strength = 0;
		bool bTnt = false;
	};
	void HitObject(FStepContext& C, int32 Index, const FHit& Hit);
	/** The shots of two shields burst into many. */
	inline bool IsOfShield(const FObject& Shot)
	{
		return Shot.Number == Thing::PlasmaBall || Shot.Number == Thing::FireBall;
	}
	void ScatterSparks(FStepContext& C, const FObject& Shot, int32 Count);
	/** A shot flies back with sparks. */
	void TurnBack(FStepContext& C, FObject& Shot);
	/** False when nothing happened to the player, who may be safe for a while. */
	bool HurtPlayer(FStepContext& C, int32 Player, int32 By);

	// Blasts.cpp --------------------------------------------------------------------------------------------------------
	/** An object that goes off throws back the players who are near, and hurts others than its maker. Reach is a square of pixels. */
	void BlastPlayers(FStepContext& C, int32 Index, int32 Reach);
	/** The same with all objects around, which it hits. */
	void BlastAll(FStepContext& C, int32 Index, int32 Reach);
	/** Those who play feel what goes off there, up to twice as far as it reaches. */
	void LetBlastBeFelt(FStepContext& C, int32 X, int32 Y, int32 Reach);
	/** Whether what one player blows up hurts another. */
	bool BlastHurts(const FStepContext& C, int32 By, int32 Player);

	// Tnt.cpp
	/** The light of a blast alone. */
	void AddBlastLight(FStepContext& C, int32 X, int32 Y);
	/** How hard it hits at a distance, given as its square. */
	inline int32 BlastStrength(int32 Distance, int32 Reach)
	{
		return (Reach - Distance) * 8 / Reach + 1;
	}
}
