#pragma once

#include "Jazz2/Play/Game.h"
#include "Jazz2/Play/StepContext.h"

#include <array>
#include <cstdlib>

namespace Carrotus::Jazz2
{
	/** As others know a player: who made a shot, who stands on whom. */
	constexpr int32 MakerOf(int32 Player)
	{
		return Player + ObjectMaker::FirstPlayer;
	}

	inline bool IsBlockedAhead(const FPlayer& P)
	{
		return (P.Direction > 0 && !P.bRoomRight) || (P.Direction < 0 && !P.bRoomLeft);
	}

	inline bool RidesObject(const FPlayer& P)
	{
		return P.Riding > 1;
	}

	/** The object a player rides, who must ride one. */
	inline FObject& RiddenBy(FStepContext& C, const FPlayer& P)
	{
		return C.Object(P.Riding - 1);
	}

	inline bool IsAlone(const FPlayWorld& World)
	{
		return World.Mode == EGameMode::Single;
	}

	inline bool AreFriends(const FPlayWorld& World)
	{
		return World.Mode == EGameMode::Single || World.Mode == EGameMode::Cooperative;
	}

	inline bool IsFirstJazz(const FPlayer& P)
	{
		return P.Character == Character::FirstJazz;
	}

	/**
	 * What somebody meets things with who goes the first game's way, in which it is not looked at how they hold their feet. At its pace, runners would pass over what lies low
	 * between two of their steps.
	 */
	int32 FrameOfFirstWay(const FStepContext& C, const FPlayer& P);

	/** Special moves are this game's, whatever way the player goes otherwise. */
	inline bool MovesFirstWay(const FStepContext& C, const FPlayer& P)
	{
		return C.World.Style == EPlayStyle::FirstGame && P.Special == 0;
	}

	/** Of either game. */
	constexpr bool IsJazz(int32 Character)
	{
		return Character == Character::Jazz || Character == Character::FirstJazz;
	}

	inline bool IsRabbit(const FPlayer& P)
	{
		return IsJazz(P.Character) || P.Character == Character::Spaz || P.Character == Character::Lori;
	}

	/** Goes towards 0 by an amount and stops there. */
	constexpr int32 Slowed(int32 Speed, int32 By)
	{
		return Speed > By ? Speed - By : Speed < -By ? Speed + By : 0;
	}

	/** The original's list of croaks has eight; it goes on into what lies behind it for two more. */
	inline constexpr std::array<int32, 10> FrogCroaks{0xd8, 0xd9, 0xd8, 0xda, 0xd8, 0xdb, 0xd8, 0xdc, 0, 0};

	// PlayerSetup.cpp
	void ResetPlayer(FStepContext& C, int32 Index, int32 Character);
	void StartLevel(FStepContext& C, int32 Index);
	/** Sets a player up for a level in which players are against one another. */
	void StartVersus(FStepContext& C, int32 Index);
	void FindStart(FStepContext& C, int32 Index);
	/** Several players begin at any of all starts, but not at the other team's. */
	void FindStartOfMany(FStepContext& C, int32 Index);
	void ChangeCharacter(FPlayer& P, int32 Character);

	// PlayerControl.cpp
	/** What the keys do to a player before it moves. */
	void ControlPlayer(FStepContext& C, int32 Index);
	void ControlAnimal(FStepContext& C, int32 Index);

	// PlayerMoves.cpp
	void MovePlayer(FStepContext& C, int32 Index);
	/** Spikes and the like hurt with their pixels, wherever they touch. */
	void FeelSpikes(FStepContext& C, int32 Index);
	/** Beyond the reach of two who stand on each other. */
	inline constexpr int32 FarBelow = 0x1c0000;
	/** Players push one another aside, stand on one another and, when they are no friends, stomp one another. */
	void MeetPlayers(FStepContext& C, int32 Index, int32& X, int32& Y);
	/** Special moves, stomps and sugar rushes go through some scenery on the way to a place. */
	void BreakScenery(FStepContext& C, int32 Index, int32 X, int32 Y);

	// PlayerTiles.cpp
	/** The event of the tile the player is in does its work. */
	void MeetTile(FStepContext& C, int32 Index);
	/** All rocks that wait for this number begin to roll. */
	void RollRocks(FStepContext& C, int32 Number);
	/** A player pays for a warp and sets out, or is told how many coins are missing. */
	void EnterWarp(FStepContext& C, FPlayer& P, int32 TileX, int32 TileY, bool bBySign);

	// PlayerStep.cpp
	void StepPlayer(FStepContext& C, int32 Index);
	/** Finds what a player shows for what they do. */
	void AnimatePlayer(FStepContext& C, int32 Index);
	/** Goes on with what a player shows. */
	void StepAnimation(FStepContext& C, FPlayer& P);
	void StepCamera(FStepContext& C, int32 Index);

	// Flags.cpp
	/** The flag a player carries is back at its base. */
	void DropFlag(FStepContext& C, int32 Player);

	// PlayerShown.cpp
	void ShowPlayer(FStepContext& C, int32 Index);
	/** How far the airboard sways up and down now, with who rides it. */
	int32 BoardSway(const FStepContext& C, const FPlayer& P);

	// PlayerPickups.cpp
	void TakePickup(FStepContext& C, int32 Index, int32 Player);
	/** Shots for a weapon, which the player takes up if there were none; false where there can be no more. */
	bool TakeShots(FStepContext& C, FPlayer& P, int32 Weapon, int32 Shots);
	void FireFaster(FPlayer& P);

	// PlayerMessages.cpp
	/** The place for a line of a kind: where one of it stands already, or a free one. */
	FMessage& MessageOf(FPlayer& P, int32 Kind, int32* Slot = nullptr);
	void TellPowerUp(FPlayer& P);
	void TellFasterFire(FPlayer& P);
	/** Something taken flies to its place in the panel. */
	void TellTaken(FPlayer& P, int32 Kind, int32 Number, const FObject& Taken);
	/** Tells of gems that came to those there were Before, and gives the life there may be for them. */
	void TellGems(const FPlayWorld& World, FPlayer& P, int32 Before, int32 Kind, const FObject& Taken);
	/** Behind something that covers the level the line that cheers a player on stands still. */
	void PassMessages(const FPlayWorld& World, FPlayer& P, int32 Passed, bool bBehind);

	// PlayerViews.cpp
	/** What goes by only while a player's view shows it: the panel's lines and light, a death, the end of a level. */
	void StepView(FStepContext& C, int32 Index);

	// PlayerAnimals.cpp, RabbitLooks.cpp, PlayerIdle.cpp
	void AnimateBird(FStepContext& C, int32 Index);
	void AnimateFrog(FStepContext& C, int32 Index);
	void AnimateRabbit(FStepContext& C, int32 Index);
	/** What Jazz, Spaz and Lori do when nobody plays with them. */
	void AnimateIdle(FStepContext& C, int32 Index);

	// PlayCheats.cpp
	/** The first player takes a weapon by its number. */
	void ChooseWeapon(FStepContext& C, int32 Weapon);
	/** For everyone who plays, but for a few that are the first player's alone. */
	void Cheat(FStepContext& C, ECheat Which);

	inline bool Shows(const FStepContext& C, const FPlayer& P, int32 Pose)
	{
		return P.Animation == C.AnimationOf(P.Character, Pose);
	}

	/** Goes on with a pose from the picture it is at, unless one is still held. */
	inline void Show(const FStepContext& C, FPlayer& P, int32 Pose, int32 StepsPerFrame)
	{
		if (P.AnimationHolds == 0)
		{
			P.Animation = C.AnimationOf(P.Character, Pose);
			P.StepsPerFrame = StepsPerFrame;
		}
	}

	/** Begins a pose that is held until its last picture, unless another is. */
	inline void ShowOnce(const FStepContext& C, FPlayer& P, int32 Pose, int32 StepsPerFrame)
	{
		if (P.AnimationHolds == 0)
		{
			Show(C, P, Pose, StepsPerFrame);
			P.AnimationStep = 0;
			P.SinceFrame = 0;
			P.AnimationHolds = 1;
		}
	}

	/** One picture of a pose, whatever was held. */
	inline void ShowStill(const FStepContext& C, FPlayer& P, int32 Pose, int32 Step)
	{
		P.Animation = C.AnimationOf(P.Character, Pose);
		P.StepsPerFrame = 0x100;
		P.AnimationStep = static_cast<int8>(Step);
		P.SinceFrame = 0;
		P.AnimationHolds = 0;
	}

	inline int32 LastStepOf(const FStepContext& C, int32 Set, int32 Pose)
	{
		return C.FrameCount(C.AnimationOf(Set, Pose)) - 1;
	}

	/** Whether a pose has just come to one of its pictures. */
	inline bool IsAtStep(const FPlayer& P, int32 Step)
	{
		return P.SinceFrame == 0 && P.AnimationStep == Step;
	}

	/** One step nearer to 0. */
	inline int32 Nearer(int32 Time)
	{
		return Time > 0 ? Time - 1 : Time < 0 ? Time + 1 : 0;
	}

	/** Kicks and flights that strike whatever is in their way. */
	inline bool IsInSpecialMove(const FPlayer& P)
	{
		return (P.Character == Character::Spaz && P.Special > 10) || (IsJazz(P.Character) && P.Special > 16) ||
			(P.Character == Character::Lori && P.Special > 1);
	}

	// PlayerEnds.cpp
	void PlayDeathSounds(FStepContext& C, const FPlayer& P);
	/** A death from its first cry to the way back to the last sign. */
	void StepRabbitDeath(FStepContext& C, int32 Index);
	void BeginDeath(FStepContext& C, FPlayer& P);
	/** The player gives up a life's place: comes back, or the game is over. */
	void EndDeath(FStepContext& C, int32 Index);
	void StepPlayerWarp(FStepContext& C, int32 Index);
	void EndLevel(FPlayState& S, ELevelEnd End, EDestination Destination);
	/** The level is kept as it is now, for when they come back. */
	void LeaveForSideLevel(FStepContext& C, ELevelEnd End);
	/** A sign ends the level; for one who is just dying the way leads to where it did before. */
	void EndLevelAt(FStepContext& C, const FPlayer& P, EDestination Destination);
	/** The bow at the end of a level; true while it goes on. */
	bool StepLevelEnd(FStepContext& C, int32 Index);
	void PutAllToSleep(FStepContext& C);
	/** From now on a player comes back with what they have now (Signs.cpp). */
	void KeepBelongings(FPlayer& P);
	/** Sets a player up again as it was at the last sign. */
	void RestorePlayer(FStepContext& C, int32 Index);

	/** What the poses of Jazz, Spaz and Lori are called: their sets are laid out alike. */
	namespace Pose
	{
		inline constexpr int32 FliesBoard = 0x00;
		inline constexpr int32 LandsFromStomp = 0x02;
		inline constexpr int32 Dies = 0x04;
		inline constexpr int32 Crouches = 0x05;
		inline constexpr int32 CrouchedAfterShot = 0x06;
		inline constexpr int32 CrouchedShoots = 0x07;
		inline constexpr int32 ClimbsAlong = 0x09;
		inline constexpr int32 Bows = 0x0a;
		inline constexpr int32 Falls = 0x0b;
		inline constexpr int32 Stomps = 0x0c;
		inline constexpr int32 Lands = 0x0d;
		inline constexpr int32 Shoots = 0x0e;
		inline constexpr int32 ShootsUp = 0x0f;
		inline constexpr int32 AfterShotUp = 0x10;
		inline constexpr int32 LeavesFrog = 0x11;
		inline constexpr int32 HangsAfterShotUp = 0x12;
		inline constexpr int32 HangsShootsUp = 0x14;
		inline constexpr int32 HangsOne = 0x15;
		inline constexpr int32 HangsTwo = 0x16;
		inline constexpr int32 HangsAfterShot = 0x17;
		inline constexpr int32 HangsShoots = 0x18;
		inline constexpr int32 Copters = 0x19;
		inline constexpr int32 CoptersAfterShot = 0x1a;
		inline constexpr int32 CoptersShoots = 0x1b;
		inline constexpr int32 RoundHPole = 0x1c;
		inline constexpr int32 IsHurt = 0x1d;
		inline constexpr int32 FirstIdle = 0x1e;
		inline constexpr int32 AirAfterShot = 0x23;
		inline constexpr int32 AirShoots = 0x24;
		inline constexpr int32 Rises = 0x27;
		inline constexpr int32 Balances = 0x28;
		inline constexpr int32 Carries = 0x29;
		inline constexpr int32 ThrowsUp = 0x2a;
		inline constexpr int32 LooksUp = 0x2c;
		inline constexpr int32 WalksDizzy = 0x2d;
		inline constexpr int32 Pushes = 0x2e;
		inline constexpr int32 AfterShot = 0x2f;
		inline constexpr int32 BeginsDash = 0x30;
		inline constexpr int32 WindsDash = 0x31;
		inline constexpr int32 Dashes = 0x32;
		inline constexpr int32 FallsAhead = 0x33;
		inline constexpr int32 JumpsAhead = 0x34;
		inline constexpr int32 Whirls = 0x35;
		inline constexpr int32 Walks = 0x36;
		inline constexpr int32 Runs = 0x37;
		inline constexpr int32 RunsFast = 0x38;
		inline constexpr int32 Skids = 0x39;
		inline constexpr int32 BeginsSkid = 0x3a;
		inline constexpr int32 EndsSkid = 0x3b;
		inline constexpr int32 Tumbles = 0x3c;
		inline constexpr int32 Stands = 0x3d;
		inline constexpr int32 SpecialFlies = 0x3e;
		inline constexpr int32 SpecialBegins = 0x40;
		inline constexpr int32 StandsDizzy = 0x41;
		inline constexpr int32 SwimsDown = 0x42;
		inline constexpr int32 Swims = 0x43;
		inline constexpr int32 TurnsDown = 0x44;
		inline constexpr int32 TurnsUp = 0x45;
		inline constexpr int32 SwimsUp = 0x46;
		inline constexpr int32 Swings = 0x47;
		inline constexpr int32 WarpsAway = 0x48;
		inline constexpr int32 WarpsInInAir = 0x49;
		inline constexpr int32 FallsFromWarp = 0x4a;
		inline constexpr int32 WarpsAwayInAir = 0x4b;
		inline constexpr int32 WarpsIn = 0x4c;
		inline constexpr int32 RoundVPole = 0x4d;
	}

	/** What a player aims at, where it is not ahead. */
	inline constexpr int32 AimsUp = 8;

	/** The weapon does what the trigger, pulled so many steps ago, asks of it. */
	void StepWeapon(FStepContext& C, int32 Index);

	// PlayerShots.cpp
	void FirePlayer(FStepContext& C, int32 Index);
	/** Whether somebody can fire a weapon: with something left, or one that never runs out. */
	inline bool HasShots(const FStepContext& C, const FPlayer& P, int32 Weapon)
	{
		return P.Ammo[static_cast<std::size_t>(Weapon)] > 0 || C.World.IsEndless(Weapon);
	}
	/** A shot of a weapon, which may be more than one object. Its number, or 0. */
	int32 AddShot(FStepContext& C, int32 X, int32 Y, int32 Player, int32 Weapon, bool bPowered);
	void PlayHurtSound(FStepContext& C, const FPlayer& P);

	// PlayerHurt.cpp
	/** What Jazz, Spaz and Lori say to a blow. */
	void Cry(FStepContext& C, const FPlayer& P, bool bBehindShield);

	// PlayerPickups.cpp
	void PlayFoodSound(FStepContext& C, const FPlayer& P);
}
