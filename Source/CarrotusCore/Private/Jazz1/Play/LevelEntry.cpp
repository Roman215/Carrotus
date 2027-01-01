#include "Jazz1/Play/Objects.h"
#include "Jazz1/Play/Places.h"
#include "Jazz1/Play/Player.h"
#include "Jazz1/Play/Waking.h"

#include <algorithm>
#include <cstdlib>
#include <utility>

namespace Carrotus::Jazz1
{
	namespace
	{
		constexpr uint8 PlainSky = 0;
		constexpr int16 LivesAtStart = 3;
		/** The rows from a player's place down to the ground they stand on. */
		constexpr int32 Feet = 0x1f;

		/** The difficulty's own events: tougher bosses, and each knows its number. */
		void PrepareEvents(FPlayState& S, const FLevel& Level)
		{
			constexpr std::array<int8, 4> BossHealth{0, 20, 30, 40};
			constexpr std::size_t LastPrepared = 0x7e;
			S.Events = Level.Events;
			for (std::size_t Number = 1; Number <= LastPrepared; ++Number)
			{
				FEvent& Event = S.Events[Number];
				if (Event.Kind == ObjectKind::Boss)
				{
					Event.Health = static_cast<int8>(Event.Health + BossHealth[static_cast<std::size_t>(S.Difficulty)]);
				}
				if (Event.Direction == 0 && Event.Kind != ObjectKind::Fan && Event.Behaviour != ObjectBehaviour::TubeBehind
					&& Event.Behaviour != ObjectBehaviour::TubeInFront)
				{
					Event.Direction = -1;
				}
				if (S.Difficulty == EDifficulty::Turbo && Event.Kind == ObjectKind::Enemy && Event.Health > 0)
				{
					++Event.Health;
				}
				Event.Frame = 0;
				Event.FrameTimer = 0;
				Event.MoveTimer = 0;
				Event.Number = static_cast<uint8>(Number);
				Event.Mode = Event.Mode != 0 ? FPicture::InFront : 0;
				if (Event.Behaviour == ObjectBehaviour::BreakingBlock)
				{
					Event.AnimationLeft = WholeBlockAnimation;
					Event.AnimationRight = WholeBlockAnimation;
				}
			}
		}

		struct FRules
		{
			int16 TopSpeed;
			int16 TopSpeedY;
			uint8 FullHealth;
			int16 Seconds;
		};

		constexpr std::array<FRules, 4> RulesOf{{{8, 7, 0x20, 600}, {10, 8, 0x18, 480}, {12, 8, 0x10, 360}, {12, 8, 0x10, 240}}};

		/** Everything a level starts without. */
		void ClearLevel(FPlayState& S)
		{
			S.Awake.fill(0);
			S.BreakingUsed.fill(0);
			S.ObjectUsed.fill(0);
			S.Shots.fill({});
			S.Effects.fill({});
			S.Pieces.fill({});
			S.End.Phase = EEndPhase::None;
			S.End.TimeBonus = 0;
			S.LeaveTime = 0;
			S.Step = 0;
		}

		/** The same of a player. */
		void ClearOwn(FOwnState& Own)
		{
			FPlayer& Player = Own.Player;
			Player.Dying = 0;
			Player.SafeTime = 0;
			Player.FastFeet = 0;
			Player.Flying = 0;
			Player.SmallShield = 0;
			Player.bBonusStage = false;
			Player.Items = 0;
			Player.Kills = 0;
			Player.IdleTime = 0;
			Player.bHurt = false;
			Player.bThrown = false;
			Player.bOnBridge = false;
			Player.SpeedX = 0;
			Player.SpeedY = 0;
			Player.JumpLeft = 0;
			Player.LookTime = 0;
			Player.RespawnWait = 0;
			Player.FireStep = 0;
			Player.bFacesRight = true;
			Player.BirdStep = 0;
			Player.bBirdSees = false;
			Own.Camera.ShakeX = 0;
			Own.Camera.ShakeY = 0;
			Own.Camera.MovesY.fill(0);
			Own.Camera.MovePlace = 0;
			Own.WarpWait = 0;
			Own.bWarps = false;
			Own.Stick = {};
			Own.KeysDown = 0;
			Own.HeldKeys = 0;
			if (std::exchange(Player.bOut, false))
			{
				Player.Lives = LivesAtStart;
			}
		}

		void FillWater(FPlayState& S, int16 WaterY)
		{
			constexpr int16 Dry = 0x8a6;
			S.WaterY = WaterY > 0x7ff ? Dry : WaterY;
			S.LevelWater = S.WaterY;
			S.WaterRest = S.WaterY;
			S.WaterGoal = S.WaterY;
		}

		/** As if there were no ground below. */
		constexpr int32 Deepest = 0x140;

		/** How deep a player falls from a place, down to the ground. */
		int32 HeightOver(const FPlayContext& C, int32 Column, int32 Y)
		{
			constexpr int32 LeftFoot = 3;
			constexpr int32 RightFoot = 5;
			int32 Down = 0;
			while (Down < Deepest && C.IsFree(Y + Feet + Down, Column + LeftFoot) && C.IsFree(Y + Feet + Down, Column + RightFoot))
			{
				Down += PixelsPerColumn;
			}
			return Down;
		}

		/** How far aside a player can begin, up to the furthest: no wall may stand between them and the first, who falls as deep as they do. */
		int32 FreeWay(const FPlayContext& C, const FPoint& From, int32 Way, int32 Furthest)
		{
			constexpr int32 LastCell = 7;
			constexpr int32 SameGround = 0x20;
			const int32 Height = HeightOver(C, From.X / PixelsPerColumn, From.Y);
			int32 Free = 0;
			if (Height == Deepest)
			{
				// Something in the air catches them, and only here.
				return Free;
			}
			for (int32 Aside = PixelsPerColumn; Aside <= Furthest; Aside += PixelsPerColumn)
			{
				const int32 Column = (From.X + Way * Aside) / PixelsPerColumn;
				bool bIsFree = From.X + Way * Aside >= 0;
				for (int32 Row = 0; Row < Feet; Row += 4)
				{
					bIsFree = bIsFree && C.IsFree(From.Y + Row, Column) && C.IsFree(From.Y + Row, Column + LastCell);
				}
				if (!bIsFree || std::abs(HeightOver(C, Column, From.Y) - Height) > SameGround)
				{
					break;
				}
				Free = Aside;
			}
			return Free;
		}

		/** The first player begins where the level says, the others to the right and left of that as far as there is room. */
		FPoint StartOf(const FPlayContext& C, int32 Index)
		{
			constexpr int32 Between = 20;
			constexpr int32 Others = FPlayState::MostPlayers - 1;
			const FPoint First{static_cast<int16>(C.World.Level.StartColumn << 2), C.World.Level.StartY};
			int32 Left = Index;
			for (int32 Place = 1; Left > 0 && Place <= Others; ++Place)
			{
				for (const int32 Way : {1, -1})
				{
					const int32 Aside = Place * Between;
					if (FreeWay(C, First, Way, Aside) >= Aside && --Left == 0)
					{
						return {static_cast<int16>(First.X + Way * Aside), First.Y};
					}
				}
			}
			return First;
		}

		/** Puts whose turn it is into the level, with what its difficulty gives them. */
		void EnterLevel(FPlayContext& C, const FRules& Rules)
		{
			const FLevel& Level = C.World.Level;
			FPlayState& S = C.S;
			FPlayer& Player = S.Player;
			Player.Animations = Level.PlayerAnimations[0];
			Player.JumpSpeed = Level.JumpSpeed;
			Player.LevelJumpSpeed = Level.JumpSpeed;

			PlacePlayer(Player, StartOf(C, S.Turn));
			PlaceView(S.Camera, Player.X, std::max(Level.StartY - ViewAbovePlayer, 0));
			S.Camera.PictureStart = 0x0ad4;
			Player.Checkpoint = {Player.X, Player.Y};
			Player.CheckpointCamera = {S.Camera.X, S.Camera.Y};
			WakeWindow(C);

			S.Camera.TopSpeed = Rules.TopSpeed;
			S.Camera.TopSpeedY = Rules.TopSpeedY;
			Player.FullHealth = Rules.FullHealth;
			Player.Health = Rules.FullHealth;
			S.Panel.Weapon = Player.Weapon;
			S.Panel.bEndless = C.IsEndless(Player.Weapon);
			S.Panel.bEndlessTime = C.World.bEndlessTime;
			S.Panel.WeaponTurn = 0x21;
			if (C.World.Demo.empty())
			{
				S.Message = FMessage::New(EMessage::GetReady);
			}
			else
			{
				// Recordings are of a stick, and the original looks at it before their first byte: where there is none, that is a step to the left.
				S.Stick.X = -1;
			}
			C.FadeTo(EFadeTo::Level, FadeInLength);
		}
	}

	void ReloadGrid(FPlayContext& C)
	{
		C.S.Grid = C.World.Level.Grid;
	}

	void StartGame(FPlayState& State, EDifficulty Difficulty, int16 BlastAnimation, int32 PlayerCount)
	{
		State = {};
		State.PlayerCount = std::clamp(PlayerCount, 1, FPlayState::MostPlayers);
		State.Difficulty = Difficulty;
		State.bOddStep = true;
		for (int32 Index = 0; Index < FPlayState::MostPlayers; ++Index)
		{
			FPlayer& Player = State.Of(Index).Player;
			ResetPlayer(Player);
			Player.BlastAnimation = BlastAnimation;
			Player.Animation = 1;
			Player.bFacesRight = true;
		}
	}

	void ResetPlayer(FPlayer& Player)
	{
		constexpr int16 Health = 0x20;
		Player.Ammo.fill(0);
		Player.bRapidFire = false;
		Player.RapidFireWait = 10;
		Player.Weapon = 0;
		Player.Score = 0;
		Player.Lives = LivesAtStart;
		Player.FullHealth = Health;
		Player.Health = Health;
		Player.FastFeet = 0;
		Player.SmallShield = 0;
		Player.ShieldHits = 0;
		Player.Bird = 0;
		Player.Flying = 0;
		Player.bOut = false;
	}

	void ResetPlayers(FPlayState& State)
	{
		for (int32 Index = 0; Index < FPlayState::MostPlayers; ++Index)
		{
			ResetPlayer(State.Of(Index).Player);
		}
	}

	void StartLevel(const FPlayWorld& World, FPlayState& S)
	{
		const FLevel& Level = World.Level;
		FPlayOutput Output;
		FPlayContext C{World, S, Output};
		S.GiveTurn(0);
		ClearLevel(S);
		for (int32 Index = 0; Index < S.PlayerCount; ++Index)
		{
			ClearOwn(S.Of(Index));
		}
		if (S.LastWorld != World.World)
		{
			S.LastWorld = static_cast<int16>(World.World);
			++S.Worlds;
		}
		PrepareEvents(S, Level);
		ReloadGrid(C);
		if (Level.Background == PlainSky)
		{
			for (uint16& Tile : S.Grid)
			{
				Tile &= static_cast<uint16>(~Tile::DarkSky);
			}
		}
		for (std::size_t Block = 0; Block < S.BlockPictures.size(); ++Block)
		{
			S.BlockPictures[Block] = static_cast<uint8>(Block < FirstBreakingBlock ? Block : 0);
		}
		for (std::size_t Slot = 0; Slot < S.BreakingMasks.size(); ++Slot)
		{
			S.BreakingMasks[Slot] = Level.Masks[FirstBreakingBlock + Slot];
		}
		FillWater(S, Level.WaterY);
		S.NextLevel = Level.NextLevel;
		S.NextWorld = Level.NextWorld;

		const FRules& Rules = RulesOf[static_cast<std::size_t>(S.Difficulty)];
		S.LevelSeconds = Rules.Seconds;
		S.SecondsLeft = Rules.Seconds;
		S.DemoPlace = World.Demo.empty() ? -1 : 0;
		C.ForEachView([&] { EnterLevel(C, Rules); });
		S.RandomSeed = 0;
	}
}
