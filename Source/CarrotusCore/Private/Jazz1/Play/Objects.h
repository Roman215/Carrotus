#pragma once

#include "Jazz1/Play/PlayContext.h"
#include "Presentation/Box.h"

#include <optional>

namespace Carrotus::Jazz1
{
	/** What an object is to the player who touches it: 0 an enemy, the rest things that help, hinder or carry. */
	namespace ObjectKind
	{
		inline constexpr uint8 Enemy = 0;
		inline constexpr uint8 Invulnerability = 1;
		inline constexpr uint8 SmallHealth = 2;
		inline constexpr uint8 FullHealth = 3;
		inline constexpr uint8 Life = 4;
		inline constexpr uint8 HighJump = 5;
		inline constexpr uint8 Platform = 6;
		inline constexpr uint8 Hidden = 7;
		inline constexpr uint8 Boss = 8;
		inline constexpr uint8 Time = 9;
		inline constexpr uint8 Checkpoint = 0x0a;
		inline constexpr uint8 Item = 0x0b;
		inline constexpr uint8 RapidFire = 0x0c;
		inline constexpr uint8 Warp = 0x0d;
		inline constexpr uint8 ManyCharges = 0x0e;
		inline constexpr uint8 FirstWeapon = 0x0f;
		inline constexpr uint8 FirstAmmo = 0x12;
		inline constexpr uint8 Charge = 0x15;
		inline constexpr uint8 FirstGuise = 0x16;
		inline constexpr uint8 LastGuise = 0x19;
		inline constexpr uint8 FastFeet = 0x1a;
		inline constexpr uint8 EndSign = 0x1b;
		inline constexpr uint8 Belt = 0x1c;
		inline constexpr uint8 Spring = 0x1d;
		inline constexpr uint8 Blast = 0x1e;
		inline constexpr uint8 WaterLevel = 0x1f;
		inline constexpr uint8 Fan = 0x20;
		inline constexpr uint8 SmallShield = 0x21;
		inline constexpr uint8 Bird = 0x22;
		inline constexpr uint8 Board = 0x23;
		inline constexpr uint8 FullShield = 0x24;
		inline constexpr uint8 BonusStage = 0x25;
		inline constexpr uint8 LoseBoard = 0x26;
		inline constexpr uint8 FourthWeapon = 0x27;
		inline constexpr uint8 FourthAmmo = 0x28;
		inline constexpr uint8 Exit = 0x29;
		inline constexpr uint8 QuietSpring = 0x2b;
	}

	/** What an object does by itself. */
	namespace ObjectBehaviour
	{
		inline constexpr uint8 FacesPlayer = 0;
		inline constexpr uint8 Drops = 1;
		inline constexpr uint8 Patrols = 2;
		inline constexpr uint8 Follows = 3;
		inline constexpr uint8 WalksAndFalls = 4;
		inline constexpr uint8 OnPath = 6;
		inline constexpr uint8 Segmented = 7;
		inline constexpr uint8 TakesAim = 8;
		inline constexpr uint8 Falls = 0x0b;
		inline constexpr uint8 FliesAcross = 0x0c;
		inline constexpr uint8 FliesUpAndDown = 0x0d;
		inline constexpr uint8 SwingsAcross = 0x0e;
		inline constexpr uint8 KeepsLevel = 0x0f;
		inline constexpr uint8 PassesBy = 0x10;
		inline constexpr uint8 Waits = 0x14;
		inline constexpr uint8 BreakingBlock = 0x15;
		inline constexpr uint8 Rains = 0x16;
		inline constexpr uint8 Reviving = 0x18;
		inline constexpr uint8 Scenery = 0x19;
		inline constexpr uint8 HangingSpring = 0x1a;
		inline constexpr uint8 Floats = 0x1b;
		inline constexpr uint8 Bridge = 0x1c;
		inline constexpr uint8 TurnsOnChain = 0x1d;
		inline constexpr uint8 SwingsOnChain = 0x1e;
		inline constexpr uint8 Circles = 0x1f;
		inline constexpr uint8 SwingsOnArc = 0x20;
		inline constexpr uint8 Prowls = 0x21;
		inline constexpr uint8 Hops = 0x22;
		inline constexpr uint8 FollowsUnseen = 0x23;
		inline constexpr uint8 WalksAndComesBack = 0x24;
		inline constexpr uint8 TubeBehind = 0x25;
		inline constexpr uint8 TubeInFront = 0x26;
		inline constexpr uint8 Sinks = 0x27;
		inline constexpr uint8 Shades = 0x28;
		inline constexpr uint8 InShell = 0x29;
		inline constexpr uint8 Mirror = 0x2a;
		inline constexpr uint8 OtherMirror = 0x2b;
		inline constexpr uint8 FromAir = 0x2c;
		inline constexpr uint8 Glass = 0x2d;
		inline constexpr uint8 Storms = 0x2e;
		inline constexpr uint8 Slides = 0x2f;
		inline constexpr uint8 HasFollowers = 0x30;
		inline constexpr uint8 HasTwoWeapons = 0x31;
		inline constexpr uint8 Rolls = 0x32;
		inline constexpr uint8 FollowsLeader = 0x33;
		inline constexpr uint8 Leaps = 0x34;
		inline constexpr uint8 PatrolsUnderWater = 0x35;
		inline constexpr uint8 OnPathUnderWater = 0x36;
		inline constexpr uint8 TurnsSlowly = 0x37;
		inline constexpr uint8 Cannon = 0x38;
		inline constexpr uint8 ShootsUnderWater = 0x39;
		inline constexpr uint8 Rises = 0x3a;
		inline constexpr uint8 BreathesFire = 0x3b;
		inline constexpr uint8 OfBlocks = 0x3c;
		inline constexpr uint8 Hunts = 0x3d;
		inline constexpr uint8 InWhirl = 0x3e;
		inline constexpr uint8 CirclesBoss = 0x3f;
	}

	/** Health of an object that is no more. */
	inline constexpr int8 NoHealth = -99;

	inline uint8 ShownAnimation(const FObject& Object)
	{
		return Object.Direction < 0 ? Object.AnimationLeft : Object.AnimationRight;
	}

	/** How the blow that ended an object looks and sounds where the object says nothing of its own. */
	struct FHit
	{
		uint8 EffectAnimation = 0;
		int32 EffectY = 0;
		int32 EffectColumn = 0;
		int32 SoundColumn = 0;
		int32 PieceSpeedX = 0;
	};

	/** An object's health is gone: it dies, loses a segment, breaks open or comes back. */
	void DefeatObject(FPlayContext& C, int32 Index, const FHit& Hit);
	/** Takes some of an object's health, and all that follows from it. In the ice it is hurt more, and is out of it then. */
	void HurtObject(FPlayContext& C, int32 Index, int32 Strength, const FHit& Hit);
	/** Whether it can stand in ice: an enemy that has a place of its own to stand still at. */
	bool CanFreeze(const FObject& Object);
	/** Where the picture lies that an object shows, in pixels; none where it has no picture. */
	std::optional<Carrotus::FBox> PictureOf(const FPlayWorld& World, const FObject& Object);
	/** The middle of it. */
	std::optional<FPoint> MiddleOf(const FPlayContext& C, const FObject& Object);
	/** A breaking block shows its cracks; false for any other object. */
	bool DamageBlock(FPlayContext& C, FObject& Object);
	/** The tile an object came from forgets its event. */
	void ClearTile(FPlayContext& C, const FObject& Object);

	/** One object goes to sleep until the view comes back to its tile. */
	void PutToSleep(FPlayContext& C, int32 Index);
	/** Sends every object to sleep and gives breaking blocks and bridges back. */
	void ReleaseObjects(FPlayContext& C);

	void HangBridge(FPlayContext& C, FObject& Object);
	void ReleaseBridge(FPlayContext& C, const FObject& Object);

	void StepObjects(FPlayContext& C);
}
