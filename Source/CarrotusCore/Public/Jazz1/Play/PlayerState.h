#pragma once

#include "Foundation/Types.h"

#include <array>

namespace Carrotus::Jazz1
{
	/** From this number on there are the weapons of the second game that the first has nothing like, for who fires that one's. */
	inline constexpr uint8 FirstLentWeapon = 14;
	inline constexpr int32 LentWeapons = 4;
	inline constexpr int32 WeaponCount = FirstLentWeapon + LentWeapons;
	inline constexpr int16 LastingEffect = 0x457;
	inline constexpr int16 FlyingGuise = 0x8ae;
	/** Fast feet that never tire, and make their owner shine. */
	inline constexpr int16 EndlessFeet = -0x600;

	struct FPoint
	{
		int16 X = 0;
		int16 Y = 0;
	};

	struct FPlayer
	{
		int16 X = 0;
		/** X in columns of four pixels, the grid everything meets on. */
		int16 Column = 0;
		int16 Y = 0;
		int16 SpeedX = 0;
		int16 SpeedY = 0;
		bool bFacesRight = false;

		// Jumping
		/** The key has been down since the player last rose, and has done its work. */
		bool bJumpKept = false;
		int16 JumpSpeed = 0;
		int16 LevelJumpSpeed = 0;
		int16 JumpLeft = 0;
		int16 JumpLook = 0;
		uint16 JumpStep = 0;
		bool bJumping = false;
		bool bJumpFromStick = false;
		bool bSwimJump = false;

		// What is around
		bool bCanRise = false;
		bool bCanFall = false;
		bool bClearBelow = false;
		bool bHighAbove = false;
		bool bLeftEdgeFree = false;
		bool bRightEdgeFree = false;
		bool bInWall = false;
		bool bCrouches = false;
		/** Who drops goes through the floors above this row of tiles. */
		uint8 DropRow = 0;

		// Fans, belts and tubes
		uint16 TouchedEvent = 0;
		bool bPushed = false;
		int16 PushX = 0;
		int16 PushY = 0;
		int16 PushTakesOver = 0;
		uint16 PushStep = 0;
		/** Steps spent pushing against a wall. */
		uint16 WallTime = 0;

		// Standing on things
		bool bOnPlatform = false;
		int16 PlatformEdge = 0;
		int16 PlatformObject = 0;
		int16 PlatformMoveX = 0;
		int16 PlatformMoveY = 0;
		bool bOnBridge = false;
		/** Nothing carries the player for so many steps more: they go down through what they stood on. */
		uint8 DropTime = 0;

		// Life
		int16 Health = 0;
		uint8 FullHealth = 0;
		int16 Lives = 0;
		/** Has lost the last of them while others play on, and sees what one of those does until the level ends. */
		bool bOut = false;
		uint8 Dying = 0;
		int16 DeathFrame = 0;
		bool bHurt = false;
		bool bThrown = false;
		bool bThrownRight = false;
		int16 BlinkTime = 0;
		int16 SafeTime = 0;
		uint8 SafeSound = 0;
		int16 RespawnWait = 0;
		FPoint Checkpoint;
		FPoint CheckpointCamera;

		// Guises and helpers
		int16 Flying = 0;
		int16 FastFeet = 0;
		int16 SmallShield = 0;
		int16 ShieldHits = 0;
		int16 ShieldAngle = 0;
		int16 Bird = 0;
		uint16 BirdStep = 0;
		int16 BirdColumn = 0;
		int16 BirdY = 0;
		int16 BirdPlace = 0;
		bool bBirdSees = false;
		std::array<FPoint, 32> BirdTrail{};

		// Weapons
		uint8 Weapon = 0;
		std::array<uint16, WeaponCount> Ammo{};
		bool bFiring = false;
		bool bFiredNow = false;
		uint16 FireStep = 0;
		bool bRapidFire = false;
		int16 RapidFireWait = 0;
		int16 BlastAnimation = 0;

		// Looks
		std::array<uint8, 44> Animations{};
		uint8 Animation = 0;
		int16 Frame = 0;
		uint16 IdleTime = 0;
		bool bIdles = false;
		uint8 IdleAnimation = 0;
		int16 LookTime = 0;
		int16 LookOffset = 0;
		std::array<FPoint, 8> Trail{};
		int16 TrailPlace = 0;

		uint32 Score = 0;
		int16 Kills = 0;
		int16 Items = 0;
		bool bBonusStage = false;
	};

	/** The view of the original's size, which play is written around: what wakes, what a shot reaches, how the picture shakes. */
	struct FCamera
	{
		int16 X = 0;
		int16 Column = 0;
		int16 Y = 0;
		int16 MoveX = 0;
		int16 MoveY = 0;
		/** How far it really went this step. */
		int16 MovedX = 0;
		int16 MovedY = 0;
		std::array<int16, 2> MovesY{};
		int16 MovePlace = 0;
		int16 TopSpeed = 0;
		int16 TopSpeedY = 0;
		int16 ShakeTime = 0;
		int16 ShakeX = 0;
		int16 ShakeY = 0;
		int16 TileX = 0;
		int16 TileY = 0;
		int16 WokenTileX = 0;
		int16 WokenTileY = 0;
		/**
		 * Where the picture starts in the original's video memory. When it runs over the end the original swaps its two
		 * pictures, and with them the parity of the step that so much of play goes by.
		 */
		uint16 PictureStart = 0;
	};
}
