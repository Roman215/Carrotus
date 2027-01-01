#pragma once

#include "Foundation/Types.h"

#include <array>

namespace Carrotus::Jazz2
{
	/** All that things in a level can do. An object does one of them at a time and may go over to another. */
#define CARROTUS_JAZZ2_BEHAVIOURS(X) \
	X(Idle) X(FlashOfLight) X(Vanishing) \
	X(PinballPaddle) X(PinballBump) X(AirBubble) X(RotatingRock) X(Steam) \
	X(Effect) X(IceShard) X(Debris) X(LandingPiece) X(SinkingPiece) X(SwayingPiece) \
	X(Pickup) X(HoveringPickup) X(ThrownPickup) X(LooseDiamond) \
	X(WalkingEnemy) X(Spring) X(EndSign) X(SaveSign) X(BonusSign) X(Monitor) X(Crate) X(SuperRedGem) X(AmmoCrate) X(BigRock) \
	X(Cheshire1) X(Cheshire2) X(Hatter) X(Caterpillar) X(DoggyDogg) X(Skeleton) X(TurtleShell) X(Turtle) X(Dragon) X(Bat) \
	X(SwingingVine) X(SteadyLight) X(PulsingLight) X(FlickeringLight) X(LabRat) X(Sucker) X(FloatingSucker) X(Sparks) X(Helmut) \
	X(FatChick) X(Fencer) X(Demon) X(Moth) X(DragonFly) X(Bridge) X(FloatLizard) X(Copter) X(Monkey) X(DestructibleScenery) \
	X(TriggerScenery) X(GemStomp) X(Raven) X(GemRing) X(Pole) X(AmbientSound) X(Platform) X(Generator) X(Airboard) X(TubeTurtle) \
	X(Eva) X(Bubbler) X(SpikeBall) X(Fish) X(Rapier) X(Lightning) X(Saucer) X(Warp) X(Bee) X(WitchSpell) X(Witch) X(Butterfly) \
	X(BeeBoy) X(Snow) X(FlagBase) X(FlagPiece) X(BirdCompanion) X(CagedBird) \
	X(Shot) X(PoweredIce) X(Bouncer) X(PoweredBouncer) X(ShieldShot) X(Rocket) X(BurningFlame) X(Flame) X(Bomb) X(ThrownBall) \
	X(Tnt) X(Seeker) X(Pepper) X(Electro) X(FirstShot) \
	X(Crab) X(UterusBall) X(Uterus) X(RobotPiece) X(RobotBoss) X(DevanRobot) X(RocketTurtle) X(TufFlame) X(TufBoss) X(TweedleBoss) \
	X(QueenBoss) X(Bubba) X(DevilDevan) X(BollyRocket) X(BollyPart) X(BollyGun) X(BollyBoss) X(BollyMissile) X(BilsyBoss)

	enum class EBehaviour : uint8
	{
		/** Nobody is there. */
		None,
#define CARROTUS_JAZZ2_ENUMERATOR(Name) Name,
		CARROTUS_JAZZ2_BEHAVIOURS(CARROTUS_JAZZ2_ENUMERATOR)
#undef CARROTUS_JAZZ2_ENUMERATOR
		Count,
	};

	/** What an object is to those who meet it. The low bits say which kind, the rest are switches. */
	namespace ObjectClass
	{
		inline constexpr uint8 KindMask = 0x0f;
		inline constexpr uint8 Enemy = 0;
		inline constexpr uint8 Shot = 1;
		inline constexpr uint8 EnemyShot = 2;
		inline constexpr uint8 Scrap = 3;
		inline constexpr uint8 Vanishing = 4;
		inline constexpr uint8 Pickup = 5;
		/** Something just thrown out, which cannot be picked up yet. */
		inline constexpr uint8 PickupSoon = 6;
		/** Shots hit it, though it is no enemy. */
		inline constexpr uint8 Target = 8;
		/** Broken, but still there. */
		inline constexpr uint8 Broken = 0x0a;
		inline constexpr uint8 Paddle = 0x0b;
		/** Seekers fly after it. */
		inline constexpr uint8 Sought = 0x10;
		/** Explosives go off beside it. */
		inline constexpr uint8 SetsOffTnt = 0x20;
		/** Is never put to sleep. */
		inline constexpr uint8 NeverSleeps = 0x40;
	}

	/** States that mean the same to all; the others are each behaviour's own. */
	namespace ObjectState
	{
		inline constexpr uint8 Starts = 0;
		inline constexpr uint8 Walks = 1;
		inline constexpr uint8 Defeated = 3;
		/** Far from everybody or out of the level. */
		inline constexpr uint8 FallsAsleep = 4;
		inline constexpr uint8 Flies = 8;
		inline constexpr uint8 Bursts = 0x0a;
		inline constexpr uint8 Hovers = 0x0d;
		inline constexpr uint8 Settles = 0x10;
		inline constexpr uint8 Falls = 0x13;
		inline constexpr uint8 Thrown = 0x14;
		inline constexpr uint8 Frozen = 0x17;
		/** Walls on both sides. */
		inline constexpr uint8 HemmedIn = 0x1f;
	}

	/** Who made an object: the level, a player, or another object by its number. */
	namespace ObjectMaker
	{
		inline constexpr int32 Level = 0x4000;
		inline constexpr int32 FirstPlayer = 0x8000;
	}

	/** Everything in a level that is no player: enemies, things to take, springs, shots, lights. Places are in 65536ths of a pixel. */
	struct FObject
	{
		static constexpr std::size_t OwnCount = 13;

		int32 HomeX = 0;
		int32 HomeY = 0;
		int32 X = 0;
		int32 Y = 0;
		int32 SpeedX = 0;
		int32 SpeedY = 0;
		int32 AccelerationX = 0;
		int32 AccelerationY = 0;
		int32 Counter = 0;
		/** The picture it shows and is touched by, among all that are loaded. */
		int32 Frame = 0;
		int32 Maker = 0;
		/** What each behaviour needs to remember for itself. Some numbers others look at too: they are named below. */
		std::array<int32, OwnCount> Own{};
		uint16 Animation = 0;
		/** With most the set its pictures come from. */
		uint16 SecondAnimation = 0;
		/** Shown when it is defeated; 0 for none. */
		uint16 LastAnimation = 0;
		uint16 Points = 0;
		EBehaviour Behaviour = EBehaviour::None;
		/** The event it was made from. */
		uint8 Number = 0;
		uint8 Class = 0;
		uint8 State = 0;
		uint8 StateBefore = 0;
		/** Steps left in the ice. */
		uint8 Frozen = 0;
		/** Steps it still flashes from a hit. */
		uint8 JustHit = 0;
		uint8 Traits = 0;
		uint8 LightType = 0;
		int8 Light = 0;
		int8 AnimationStep = 0;
		int8 Health = 0;
		/** 1 looks to the right, -1 to the left. */
		int8 Direction = 0;
		/** Where among the sounds its lasting one plays. */
		int8 SoundPlace = 0;
		/** Steps a shot flies. */
		uint8 Range = 0;

		uint8 Kind() const { return Class & ObjectClass::KindMask; }

		/** What a shot does to those it hits. */
		int32& Damage() { return Own[0]; }
		int32 Damage() const { return Own[0]; }
		/** What a shot can do beside flying: ObjectShot's bits. */
		int32& ShotTraits() { return Own[8]; }
		int32 ShotTraits() const { return Own[8]; }
		/** How often a shot was thrown back, and the steps since. */
		int32& Rebounds() { return Own[11]; }
		int32& SinceRebound() { return Own[12]; }
	};

	namespace ShotTrait
	{
		/** Burns what it hits, or blows it up; nothing throws it back. */
		inline constexpr int32 Burns = 2;
		/** Hits all that is on its side, wherever it is. */
		inline constexpr int32 Beam = 4;
		inline constexpr int32 Powered = 8;
	}

	namespace ObjectTrait
	{
		/** Which of its hits an object leaves to the common rules: all, none, or those of shots alone. */
		inline constexpr uint8 HitsMask = 3;
		/** Nothing can be done to it. */
		inline constexpr uint8 Untouched = 1;
		/** Shots burst at it. */
		inline constexpr uint8 StopsShots = 2;
		/** What becomes of it is its own affair. */
		inline constexpr uint8 HasOwnHits = 3;
		/** Shots fly back from it. */
		inline constexpr uint8 ThrowsBack = 4;
		/** The ice of shots does nothing to it. */
		inline constexpr uint8 NeverFreezes = 8;
		/** Blasts pass it by. */
		inline constexpr uint8 Blastproof = 0x10;
	}
}
