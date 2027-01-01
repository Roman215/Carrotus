#include "Jazz2/Play/Objects.h"
#include "Jazz2/Play/Players.h"

#include <algorithm>
#include <array>

namespace Carrotus::Jazz2
{
	namespace
	{
		constexpr int32 SafeAfterDeath = -0x15e;

		bool IsOver(const FPlayState& S)
		{
			return S.Exit != ELevelExit::None || S.bWaitsForKey;
		}

		void LeaveAfterKey(FPlayState& S, ELevelExit Exit)
		{
			if (!IsOver(S))
			{
				S.Exit = Exit;
				S.bWaitsForKey = true;
			}
		}

		struct FCue
		{
			int32 Step;
			int32 Sound;
			int32 Volume;
			int32 Rate;
			/** Pixels to the right of the player. */
			int32 Aside;
		};

		void PlayCues(FStepContext& C, const FPlayer& P, std::span<const FCue> Cues)
		{
			for (const FCue& Cue : Cues)
			{
				if (IsAtStep(P, Cue.Step))
				{
					C.PlaySoundAt(P.X + Cue.Aside * Pixel, P.Y, Cue.Sound, Cue.Volume, Cue.Rate);
				}
			}
		}
	}

	void PlayDeathSounds(FStepContext& C, const FPlayer& P)
	{
		static constexpr std::array<FCue, 8> Jazz{{
			{0x00, 0x93, 0, 0, 0},
			{0x02, 0x92, 0x14, 0, 0},
			{0x02, 0x45, 0, 0, 0},
			{0x05, 0x42, 0x28, 0, 0},
			{0x09, 0x54, 0, 0, 0},
			{0x0b, 0x6d, 0x32, 0, 0},
			{0x0c, 0x42, 0x80, 0, -100},
			{0x0e, 0x42, 0x80, 14000, 100},
		}};
		static constexpr std::array<FCue, 6> Spaz{{
			{0x01, 0x1ab, 0, 0, 0},
			{0x04, 0xa6, 0x28, 10000, 0},
			{0x07, 0x45, 0, 0, 0},
			{0x0e, 0x51, 0x32, 9000, -100},
			{0x0e, 0xa4, 0x32, 0, 0},
			{0x11, 0x51, 0x1e, 8000, -100},
		}};
		static constexpr std::array<FCue, 1> Lori{{{0x01, 0x121, 0, 0, 0}}};
		if (IsFirstJazz(P))
		{
			const FCue Cries{0x01, C.World.FirstJazz->HurtSound, 0, 0, 0};
			PlayCues(C, P, std::span(&Cries, 1));
			return;
		}
		PlayCues(C, P, P.Character == Character::Jazz ? std::span<const FCue>(Jazz) : P.Character == Character::Spaz ? std::span<const FCue>(Spaz) : std::span<const FCue>(Lori));
	}

	namespace
	{
		int32 FullHealth(const FPlayWorld& World)
		{
			return World.Mode == EGameMode::CaptureTheFlag ? 3 : 5;
		}

		/** The next level begins only when a key is pressed, unless the players are friends. */
		void FinishLevel(FStepContext& C)
		{
			C.S.Exit = ELevelExit::Done;
			C.S.bWaitsForKey = false;
		}

		/** Takes the stage at the end of a level: true once the player stands there. */
		bool TakeStage(FPlayer& P)
		{
			P.Direction = 1;
			P.Riding = FPlayer::RidesNothing;
			if (P.Hanging != 0)
			{
				P.Y += 0x40000;
				P.SpeedY = 0x40000;
			}
			P.SpeedX = 0;
			P.AccelerationX = 0;
			P.AccelerationY = 0;
			P.SpeedY = std::max(P.SpeedY, 0);
			return !P.bRoomBelow;
		}
	}

	void PutAllToSleep(FStepContext& C)
	{
		C.S.bAllFallAsleep = true;
		for (int32 Index = 1; Index < C.S.ObjectEnd; ++Index)
		{
			if (C.Object(Index).Behaviour != EBehaviour::None)
			{
				C.Object(Index).State = ObjectState::FallsAsleep;
				StepBehaviour(C, Index);
				DeleteObject(C, Index);
			}
		}
		for (uint32& Word : C.S.Events)
		{
			Word &= ~EventWord::Awake;
		}
		C.S.bAllFallAsleep = false;
		C.S.Triggers.fill(false);
	}

	void RestorePlayer(FStepContext& C, int32 Index)
	{
		FPlayer& P = C.Player(Index);
		P.Health = FullHealth(C.World);
		P.JumpSpeed = FPlayer::UsualJump;
		P.FireDelay = 0x23;
		ChangeCharacter(P, P.OwnCharacter);
		P.Invincible = SafeAfterDeath;
		P.Blinking = SafeAfterDeath;
		P.VPoleTime = -0x23;
		P.HPoleTime = -0x23;
		P.CameraTravel = 0;
		P.CameraTravelX = 0;
		P.CameraTravelY = 0;
		P.Dying = 0;
		P.StandsOn = 0;
		P.StandsHow = 0;
		P.Carries = 0;
		P.SugarRush = 0;
		P.Ammo = P.AmmoAtStart;
		P.PowerUp = P.PowerUpAtStart;
		P.Ammo[0] = 100;
		for (int32 Weapon = WeaponCount - 1; Weapon >= 0; --Weapon)
		{
			if (P.Ammo[static_cast<std::size_t>(Weapon)] != 0 || C.World.IsEndless(Weapon))
			{
				P.Weapon = Weapon;
				break;
			}
		}
		P.Coins = P.CoinsAtStart;
		P.Gems = P.GemsAtStart;
		P.PushX = 0;
		P.PushY = 0;
		P.BossSong = 0;
		P.Boss = 0;
		P.bHasBird = false;
		P.LeftEnd = 0;
		P.CameraJumps = 1;
		P.LightNow = C.World.Level.LeastLight;
		P.LightStart = C.World.Level.StartLight;
		P.LightTarget = P.LightStart;
		P.Finished = 0;
	}

	void BeginDeath(FStepContext& C, FPlayer& P)
	{
		if (P.Finished != 0)
		{
			return;
		}
		if (P.DeathTime == 0)
		{
			P.DeathTime = 0x15e;
		}
		P.Messages.fill({});
		P.Messages[0].Kind = FMessage::Death;
		P.Messages[0].Amount = static_cast<int32>(C.Random() & 7);
		C.S.MusicLoss = 0;
		if (C.World.Fixes.bFlagDrops)
		{
			DropFlag(C, static_cast<int32>(&P - C.S.Players.data()));
		}
	}

	void EndDeath(FStepContext& C, int32 Index)
	{
		FPlayer& P = C.Player(Index);
		const EGameMode Mode = C.World.Mode;
		const bool bHunts = Mode == EGameMode::Battle || Mode == EGameMode::TreasureHunt || Mode == EGameMode::CaptureTheFlag;
		if (C.World.PlayerCount > 1 && C.S.LevelEnd != ELevelEnd::NotYet)
		{
			LeaveAfterKey(C.S, ELevelExit::Done);
			return;
		}
		if (P.Lives < 0)
		{
			if (IsAlone(C.World))
			{
				P.DeathTime = 0;
				LeaveAfterKey(C.S, ELevelExit::Died);
			}
			return;
		}
		if (P.Finished != 0 && bHunts)
		{
			return;
		}
		P.DeathTime = 0;
		P.Messages.fill({});
		P.PanelStep = C.S.Steps;
		if (AreFriends(C.World))
		{
			P.Messages[0] = {FMessage::Hint, FMessage::HintLasts, 0, static_cast<int32>((C.Random() & 0xff) % FMessage::Hints)};
			// There is one line for all: what another player still sees of the last one changes with it.
			for (FPlayer& Other : C.S.Players)
			{
				for (FMessage& Message : Other.Messages)
				{
					Message.Amount = Message.Kind == FMessage::Hint ? P.Messages[0].Amount : Message.Amount;
				}
			}
		}
		if (C.World.PlayerCount == 1)
		{
			C.Out.Music = EMusicOrder::LevelSong;
		}
		if (IsAlone(C.World))
		{
			PutAllToSleep(C);
		}
		const bool bWasFrog = P.Character == Character::Frog;
		RestorePlayer(C, Index);
		if (!bWasFrog && (Mode == EGameMode::Battle || Mode == EGameMode::CaptureTheFlag))
		{
			FindStartOfMany(C, Index);
		}
		else
		{
			P.X = P.HomeX;
			P.Y = P.HomeY;
		}
		P.CameraJumps = 1;
		WakeAtStart(C, Index);
	}

	void StepRabbitDeath(FStepContext& C, int32 Index)
	{
		constexpr int32 FadesBy = 4;
		FPlayer& P = C.Player(Index);
		P.SpeedX = 0;
		P.AccelerationX = 0;
		P.AccelerationY = 0;
		P.SpeedY = std::max(P.SpeedY, 0);
		if (!Shows(C, P, Pose::Dies))
		{
			P.AnimationHolds = 0;
			ShowOnce(C, P, Pose::Dies, 6);
			BeginDeath(C, P);
			return;
		}
		if (C.World.PlayerCount == 1)
		{
			C.S.MusicLoss += FadesBy;
		}
		PlayDeathSounds(C, P);
		if (P.AnimationHolds == 0)
		{
			C.S.MusicLoss = 0;
			ShowStill(C, P, Pose::Dies, LastStepOf(C, Character::Jazz, Pose::Dies));
			EndDeath(C, Index);
		}
	}

	void StepPlayerWarp(FStepContext& C, int32 Index)
	{
		constexpr int32 Vanishes = 1;
		constexpr int32 Arrives = 2;
		constexpr int32 Appears = -1;
		FPlayer& P = C.Player(Index);
		const int32 Away = P.bWarpsInAir ? Pose::WarpsAwayInAir : Pose::WarpsAway;
		if (P.Warping == 0)
		{
			P.AnimationHolds = 0;
			C.PlaySoundAt(P.X, P.Y, 0xaf, 0x80);
			ShowOnce(C, P, Away, 5);
			P.Warping = Vanishes;
		}
		else if (P.Warping == Vanishes)
		{
			P.SpeedX = 0;
			P.SpeedY = 0;
			P.AccelerationX = 0;
			P.AccelerationY = 0;
			if (P.AnimationHolds == 0)
			{
				ShowStill(C, P, Away, LastStepOf(C, P.Character, Away));
				P.X = P.WarpX;
				P.Y = P.WarpY;
				P.Warping = Arrives;
				P.CameraJumps = 1;
			}
		}
		else if (P.Warping == Arrives)
		{
			P.AnimationHolds = 0;
			P.bWarpsInAir = P.bRoomBelow && P.bHighUp;
			ShowOnce(C, P, P.bWarpsInAir ? Pose::WarpsInInAir : Pose::WarpsIn, 5);
			C.PlaySoundAt(P.X, P.Y, 0x4a, 10);
			C.PlaySoundAt(P.X, P.Y, 0xb0, 0x80, 0x5622);
			P.Warping = Appears;
		}
		else if (P.AnimationHolds != 0)
		{
			P.SpeedX = 0;
			P.SpeedY /= 2;
			P.AccelerationX = 0;
			P.AccelerationY = 0;
		}
		else if (!P.bWarpsInAir)
		{
			ShowStill(C, P, Pose::WarpsIn, LastStepOf(C, P.Character, Pose::WarpsIn));
			P.WarpTarget = 0;
			P.Warping = 0;
		}
		else if (!P.bRoomBelow || P.CopterTime != 0)
		{
			P.bWarpsInAir = false;
			P.WarpTarget = 0;
			P.Warping = 0;
		}
		else
		{
			Show(C, P, Pose::FallsFromWarp, 5);
		}
	}

	void EndLevel(FPlayState& S, ELevelEnd End, EDestination Destination)
	{
		S.LevelEnd = End;
		S.LevelEndSteps = 1;
		S.Destination = Destination;
	}

	void LeaveForSideLevel(FStepContext& C, ELevelEnd End)
	{
		C.Out.Left = std::make_shared<FPlayState>(C.S);
		EndLevel(C.S, End, EDestination::SideLevel);
	}

	void EndLevelAt(FStepContext& C, const FPlayer& P, EDestination Destination)
	{
		if (C.S.LevelEnd == ELevelEnd::NotYet)
		{
			EndLevel(C.S, ELevelEnd::Finished, P.Health > 0 && P.Lives > 0 ? Destination : C.S.Destination);
		}
	}

	bool StepLevelEnd(FStepContext& C, int32 Index)
	{
		FPlayer& P = C.Player(Index);
		if (C.S.LevelEnd == ELevelEnd::NotYet || C.S.LevelEndSteps <= FPlayState::ScoreIsTold)
		{
			return false;
		}
		if (!TakeStage(P))
		{
			return true;
		}
		const bool bWarps = C.S.LevelEnd == ELevelEnd::Warped;
		const int32 Last = bWarps ? Pose::WarpsAway : Pose::Bows;
		if (!Shows(C, P, Last))
		{
			P.AnimationHolds = 0;
			ShowOnce(C, P, Last, 6);
			return true;
		}
		if (!bWarps)
		{
			static constexpr std::array<FCue, 2> Bow{{{0x01, 0x95, 0x80, 0, -64}, {0x0a, 0x0c, 0x7f, 0, 64}}};
			PlayCues(C, P, Bow);
		}
		if (P.AnimationHolds != 0)
		{
			return true;
		}
		if (AreFriends(C.World) || (!bWarps && C.World.PlayerCount == 1))
		{
			FinishLevel(C);
		}
		else
		{
			LeaveAfterKey(C.S, bWarps ? ELevelExit::Done : ELevelExit::None);
		}
		if (bWarps)
		{
			// It is still in the warp when the next level begins, and comes out of it there.
			P.Warping = 2;
			P.WarpTarget = 1;
		}
		ShowStill(C, P, Last, LastStepOf(C, P.Character, Last));
		return true;
	}
}
