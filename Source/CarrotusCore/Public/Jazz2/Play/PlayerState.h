#pragma once

#include "Foundation/Types.h"

#include <array>

namespace Carrotus::Jazz2
{
	inline constexpr int32 MostPlayers = 4;
	inline constexpr int32 WeaponCount = 10;

	/** What a player holds down in a step. */
	struct FPlayerInput
	{
		/** -1 left, 1 right. */
		int8 X = 0;
		/** -1 up, 1 down. */
		int8 Y = 0;
		bool bFire = false;
		bool bNextWeapon = false;
		bool bJump = false;
		bool bRun = false;
	};

	/** Who a player is; each is known by the number of its pictures' set. */
	namespace Character
	{
		inline constexpr int32 Bird = 0x08;
		inline constexpr int32 Frog = 0x2f;
		inline constexpr int32 Jazz = 0x37;
		inline constexpr int32 Lori = 0x3d;
		inline constexpr int32 Spaz = 0x59;
		/** The Jazz of the first game, where the player has that too. This game has no set of his number. */
		inline constexpr int32 FirstJazz = 0x7f;
	}

	/** Why a player hangs. */
	namespace Hang
	{
		inline constexpr int32 Vine = 1;
		inline constexpr int32 Hook = 2;
	}

	/** Lines that appear before a player. */
	struct FMessage
	{
		/** Words about something taken; Number says which of the language's texts. */
		static constexpr int32 Words = 1;
		/** A life for a hundred gems. Its time goes down: until LifeArrives it is on its way to the others. */
		static constexpr int32 Life = 3;
		static constexpr int32 LifeArrives = 0x40;
		static constexpr int32 LifeEnds = 0x10;
		/** Coins or gems, which fly from X and Y in the view to their place in the panel; Number says which. */
		static constexpr int32 Coins = 4;
		/** A line of comfort after a death, and one at the death itself; Amount says which. */
		static constexpr int32 Hint = 5;
		static constexpr int32 HintLasts = 280;
		static constexpr int32 Hints = 6;
		static constexpr int32 Death = 7;
		static constexpr int32 Text = 6;

		/** 0 for none. */
		int32 Kind = 0;
		int32 Time = 0;
		int32 Number = 0;
		int32 Amount = 0;
		int32 X = 0;
		int32 Y = 0;
	};

	/** A player. Places and speeds are in 65536ths of a pixel, times in steps. */
	struct FPlayer
	{
		static constexpr int32 MessageCount = 4;
		static constexpr int32 PathLength = 64;
		static constexpr int32 GemKinds = 4;
		/** From here on up Stomp means that no stomp is going on; it counts on to the next that may begin. */
		static constexpr int32 NoStomp = 0x32;
		/** A player who rides nothing, flies by itself or on an airboard; other numbers are an object's plus one. */
		static constexpr int32 RidesNothing = 0;
		static constexpr int32 Flies = 1;
		static constexpr int32 RidesAirboard = -1;

		bool bPlays = false;
		int32 Character = Carrotus::Jazz2::Character::Jazz;
		/** Who it is when no spell is on it. */
		int32 OwnCharacter = Carrotus::Jazz2::Character::Jazz;
		int32 Team = 0;
		/** The numbers that its four ranges of colours begin at, the first in the lowest byte; 0 for those it is painted in. */
		uint32 OwnColours = 0;
		/** What is held down, less what the step has used up or taken away. */
		FPlayerInput Input;

		int32 HomeX = 0;
		int32 HomeY = 0;
		int32 X = 0;
		int32 Y = 0;
		int32 SpeedX = 0;
		int32 SpeedY = 0;
		int32 AccelerationX = 0;
		int32 AccelerationY = 0;
		/** The speeds before this step's collisions. */
		int32 WantedSpeedX = 0;
		int32 WantedSpeedY = 0;
		int32 PushX = 0;
		int32 PushY = 0;
		/** Something draws it towards this X; 0 for nothing. */
		int32 DrawnToX = 0;
		int8 Direction = 1;
		int32 StickX = 0;
		int32 StickY = 0;

		// What is around -------------------------------------------------------------------------------------------------
		bool bRoomAbove = false;
		bool bRoomBelow = false;
		bool bRoomLeft = false;
		bool bRoomRight = false;
		/** Nothing solid for two tiles below its feet. */
		bool bHighUp = false;
		/** 1 when the last step went down with the ground, -1 up. */
		int32 Slope = 0;
		/** Steps it has stood with its toes over an edge. */
		int32 AtEdge = 0;
		bool bUnderWater = false;
		/** What the last tile did or was set to; only the splash of a waterfall looks at it. */
		int32 LastTileEvent = 0;
		/** The tile of the last pole or light that worked, which does not at once again. */
		int32 LastTile = 0;

		// Moves ---------------------------------------------------------------------------------------------------------
		/** 0 to 32: how long it has been running. */
		int32 RunCharge = 0;
		/** Tapping the run key winds it up; below 0 the dash that follows is on. */
		int32 Dash = 0;
		int32 SinceRun = 0;
		int32 CrouchTime = 0;
		int32 LastCrouch = 0;
		/** Steps the ears still carry. */
		int32 CopterTime = 0;
		int32 Riding = RidesNothing;
		/** 0 to 14 while the airboard turns round. */
		int32 BoardTurn = 0;
		int32 LookOffset = 0;
		int32 Hanging = 0;
		/** The swinging vine it holds on to; 0 for none. */
		int32 Swinging = 0;
		int32 SinceJump = 0;
		bool bDoubleJumped = false;
		/** A jump of the first game's Jazz: what is left of its speed, the step it began in, and the speed he got by his own rules last. */
		int16 JumpLeft = 0;
		uint16 JumpStep = 0;
		int32 JumpGave = 0;
		/** How far a special move has come; 0 for none. */
		int32 Special = 0;
		static constexpr int32 UsualJump = -0xa0000;
		int32 JumpSpeed = UsualJump;
		int32 Stomp = 0;
		int32 SinceStomp = 0;
		/** Thrown up by a spring, which letting go of jump does not cut short. */
		int32 Spring = 0;
		int32 SpringStep = 0;
		int32 HPoleTime = 0;
		int32 VPoleTime = 0;
		int32 PoleSpeed = 0;
		/** Steps it still whirls after a pole has let it go. */
		int32 Whirling = 0;
		/** Steps without weight. */
		int32 Weightless = 0;
		/** Steps the keys left and right do nothing. */
		int32 Helpless = 0;
		int32 TubeTime = 0;
		int32 TubeTile = 0;
		/** The other player it carries, from ObjectMaker::FirstPlayer on, or steps since it threw one up. */
		int32 Carries = 0;
		/** The object, or player from ObjectMaker::FirstPlayer on, it stands on; and how. */
		int32 StandsOn = 0;
		int32 StandsHow = 0;
		int32 StandsX = 0;
		int32 StandsY = 0;
		/** The object it pushes or stands at. */
		int32 TouchedObject = 0;
		int32 SinceReversed = 0;
		/** Left is right and up is down for so long. */
		int32 ReversedTime = 0;

		// Warping -------------------------------------------------------------------------------------------------------
		/** The target's number plus one. */
		int32 WarpTarget = 0;
		int32 Warping = 0;
		/** It vanishes or appears in the air, not on the ground. */
		bool bWarpsInAir = false;
		int32 WarpX = 0;
		int32 WarpY = 0;
		/** Goes round among several targets of one number. */
		int32 NextWarp = 0;

		// Weapons -------------------------------------------------------------------------------------------------------
		bool bFireHeld = false;
		int32 FireDelay = 0;
		/** Weapons that fire once wait for the key to be let go. */
		bool bFiredOnce = false;
		int32 SinceFire = 0;
		int32 Weapon = 0;
		/** 8 when it shoots upwards. */
		int32 Aim = 0;
		int32 PepperAngle = 0;
		bool bNextWeaponHeld = false;
		std::array<int32, WeaponCount> Ammo{};
		std::array<int32, WeaponCount> AmmoAtStart{};
		std::array<uint8, WeaponCount> PowerUp{};
		std::array<uint8, WeaponCount> PowerUpAtStart{};
		int32 Shield = 0;
		int32 ShieldTime = 0;
		/** Where it ran out, and shrinks away. One that is broken by a hit does so where the last one ran out. */
		int32 ShieldEndX = 0;
		int32 ShieldEndY = 0;
		/** While its player cannot be hurt, the shield in the panel trembles: by pixels, and by how much it is darker. */
		std::array<int32, 2> ShieldTrembles{};

		// Life ----------------------------------------------------------------------------------------------------------
		int32 Health = 0;
		int32 Lives = 0;
		int32 Dying = 0;
		/** Above 0 it shines, below 0 it is only safe. */
		int32 Invincible = 0;
		int32 Blinking = 0;
		uint8 Frozen = 0;
		int32 SugarRush = 0;
		/** Every hundredth thing to eat is one too many. */
		int32 Eaten = 0;
		/** Every eighth enemy leaves something behind. */
		int32 Defeats = 0;
		int32 Score = 0;
		/** What the panel shows of it, which runs after it. */
		int32 ScoreShown = 0;
		int32 Coins = 0;
		std::array<int32, GemKinds> Gems{};
		/** What it comes back with after a death. */
		int32 CoinsAtStart = 0;
		std::array<int32, GemKinds> GemsAtStart{};
		std::array<FMessage, MessageCount> Messages{};
		/** The same as the panel shows them: some are gone after they have been seen for the last time. */
		std::array<FMessage, MessageCount> MessagesShown{};
		/** The step the panel was last shown in: the messages' time goes by that. */
		int32 PanelStep = 0;
		/** A bird it has freed flies with it, and takes one hit in its place. */
		bool bHasBird = false;

		// Looks ---------------------------------------------------------------------------------------------------------
		int32 Animation = 0;
		int8 AnimationStep = 0;
		int32 Frame = 0;
		int32 IdleTime = 0;
		/** Which way of waiting it shows next or now. */
		int32 IdleKind = 0;
		/** Spaz has been taken by the saucer, and when. */
		int32 SaucerTime = 0;
		int32 SinceSaucer = 0;
		int32 SkidTime = 0;
		int32 PushTime = 0;
		int32 LastPush = 0;
		int32 LookTime = 0;
		int32 LastLook = 0;
		/** Counts down from a death until the player is back. */
		int32 DeathTime = 0;
		/** What it was when the view was last shown, which shows nothing of the level until it is 0. */
		int32 DeathShown = 0;
		/** Shows its last picture until the player moves. */
		int32 AnimationHolds = 0;
		int32 StepsPerFrame = 0;
		int32 SinceFrame = 0;
		/** Counts to 0 while one character becomes another: from above, or to its own from below. */
		int32 Changing = 0;
		int32 FrogTime = 0;
		/** Where its lasting sounds play. */
		int32 SoundPlace = 0;
		int32 ShieldSoundPlace = 0;

		// Around it -----------------------------------------------------------------------------------------------------
		/** Its places of the last steps, for what follows it: whole pixels, X below and Y above bit 16. */
		std::array<int32, PathLength> Path{};
		/** How many of them shine after a fast player in the dark. */
		int32 LightTrail = 0;
		int32 WokenTileX = 0;
		int32 WokenTileY = 0;
		int32 LightNow = 0;
		int32 LightTarget = 0;
		int32 LightStart = 0;
		/** Sees dark levels as if they were not. */
		bool bInFullLight = false;

		// The view's left upper corner ------------------------------------------------------------------------------------
		int32 CameraX = 0;
		int32 CameraY = 0;
		int32 CameraXBefore = 0;
		int32 CameraYBefore = 0;
		/** How far it looks ahead. */
		int32 CameraAhead = 0;
		/** Steps in which it does not move smoothly. */
		int32 CameraJumps = 0;
		/** Above 0 it goes to a place, below 0 back to the player. */
		int32 CameraTravel = 0;
		int32 CameraTravelX = 0;
		int32 CameraTravelY = 0;
		/** Above 0 the picture shakes, below 0 it does only while the player does not look up or down. */
		int32 Shaking = 0;
		/** Counts the steps in which the view closes about the player at the end of a level. */
		int32 ViewCloses = 0;
		int32 ShakeX = 0;
		int32 ShakeY = 0;
		/** The player and the view cannot go further left than this, and the view's own limit on its way there. */
		int32 LeftEnd = 0;
		int32 CameraLeftEnd = 0;

		// Against others --------------------------------------------------------------------------------------------------
		/** The base whose flag it has taken; 0 for none. */
		int32 TakenFlag = 0;
		/** In battles how many others it has beaten. */
		int32 Laps = 0;
		int32 LapStart = 0;
		static constexpr int32 RaceLaps = 5;
		std::array<int32, RaceLaps> LapTimes{};
		/** Counts from 1 when it has finished; 0 before. From LeavesLevel on its view shows the level no more. */
		static constexpr int32 LeavesLevel = 70;
		int32 Finished = 0;
		/** The level's song has given way to a boss's. */
		int32 BossSong = 0;
		/** The object whose strength the panel shows; 0 for none. */
		int32 Boss = 0;
		/** From here on down the panel's sign of the boss leaves. */
		static constexpr int32 BossBeaten = -1;
	};
}
