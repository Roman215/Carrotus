#include "Jazz1/Play/Player.h"

#include "Jazz1/Play/Annex.h"
#include "Jazz1/Play/Camera.h"
#include "Jazz1/Play/Objects.h"
#include "Jazz1/Play/ThingsLeft.h"
#include "Jazz1/Play/Waking.h"

#include <algorithm>

namespace Carrotus::Jazz1
{
	namespace
	{
		constexpr uint8 DeathLength = 0x78;
		constexpr uint16 FadeLength = 0x1f;
		constexpr int16 LastFrameOfSafety = 0x3c;

		/** How the player is drawn this step: where, and whether a board is under them. */
		struct FLook
		{
			uint8 Mode = 0;
			int16 Y = 0;
			uint8 Board = 0;
		};

		FLook StepLook(FPlayContext& C)
		{
			FPlayer& Player = C.S.Player;
			const uint16 FrameSteps = C.World.Tables.FrameSteps[static_cast<std::size_t>(Magnitude(Player.SpeedX)) % 128];
			if (FrameSteps != 0 && C.S.Step % FrameSteps == 0)
			{
				++Player.Frame;
			}
			FLook Look;
			Look.Mode = Player.FastFeet == EndlessFeet ? FPicture::Flash : 0;
			Look.Y = Player.Y;
			if (Player.Flying == LastingEffect && Player.Y < C.S.WaterY)
			{
				Look.Y = static_cast<int16>(std::max(Player.Y - C.World.Tables.SparkColumns[C.S.Step & 0xff], 0));
				Look.Board = Player.bFacesRight ? C.World.Level.BoardRight : C.World.Level.BoardLeft;
				if (!C.ShowsGuest())
				{
					C.ShowAnimation(Look.Mode, Player.X, C.S.Step & 0xff, Look.Y + 0x1d, Player.Column, Look.Board);
				}
			}
			Player.TrailPlace = static_cast<int16>((Player.TrailPlace + 1) & 7);
			Player.Trail[static_cast<std::size_t>(Player.TrailPlace)] = {Player.X, Look.Y};
			return Look;
		}

		void ShowPlayer(FPlayContext& C, uint8 Mode, int32 Shift, int32 Frame, int32 Y, int32 Column, uint8 Animation)
		{
			if (C.ShowsGuest())
			{
				C.ShowGuest();
				return;
			}
			C.ShowAnimation(Mode, Shift, Frame, Y, Column, Animation);
		}

		/** A shadow of the player half way to where they were some steps ago. */
		void ShowGhost(FPlayContext& C, const FLook& Look, int32 StepsAgo)
		{
			const FPlayer& Player = C.S.Player;
			const FPoint& Then = Player.Trail[static_cast<std::size_t>((Player.TrailPlace - StepsAgo) & 7)];
			const int32 Y = static_cast<uint16>(Look.Y + Then.Y) >> 1;
			const int32 X = static_cast<uint16>(Player.X + Then.X);
			ShowPlayer(C, Look.Mode, X, Player.Frame, Y, X >> 3, Player.Animation);
			if (Look.Board != 0)
			{
				ShowPlayer(C, Look.Mode, X, C.S.Step & 0xff, Y + 0x1d, X >> 3, Look.Board);
			}
		}

		void ShowAlive(FPlayContext& C, const FLook& Look)
		{
			const FPlayer& Player = C.S.Player;
			if (IsBlinking(Player))
			{
				const uint8 Mode = C.S.Step % 6 < 3 ? Look.Mode : FPicture::Flash;
				ShowPlayer(C, Mode, Player.X, Player.Frame, Look.Y, Player.Column, Player.Animation);
				return;
			}
			int32 X = Player.X;
			if (Player.FastFeet != 0)
			{
				if (!C.ShowsGuest())
				{
					ShowGhost(C, Look, 2);
				}
			}
			else if (C.World.Level.Physics != 0 && !Player.bIdles && Player.SpeedX == 0 && Player.SpeedY == 0)
			{
				// Shivers with cold.
				X += C.S.Step >> 1 & 1;
			}
			ShowPlayer(C, Look.Mode, X, Player.Frame, Look.Y, static_cast<uint16>(X) >> 2, Player.Animation);
		}

		void ShowDying(FPlayContext& C, const FLook& Look)
		{
			FPlayer& Player = C.S.Player;
			if (Player.bThrown)
			{
				ShowPlayer(C, Look.Mode, Player.X, Player.Frame, Look.Y, Player.Column, Player.Animation);
				Player.Dying = DeathLength;
				Player.DeathFrame = 0;
				return;
			}
			const uint8 Death = Player.Animations[PlayerMove::Death];
			const uint8 Frames = C.Animation(Death).FrameCount;
			ShowPlayer(C, Look.Mode, Player.X, Player.DeathFrame, Look.Y, Player.Column, Death);
			if ((C.S.Step & 7) == 0)
			{
				++Player.DeathFrame;
			}
			if (Player.DeathFrame < Frames)
			{
				Player.Dying = DeathLength;
			}
			else if (Player.Dying == 0)
			{
				Player.DeathFrame = Frames;
			}
			else
			{
				Player.Dying = 1;
			}
		}

		/** Bubbles rise from who is under water; someone who waited long may let go a whole swarm. */
		void Breathe(FPlayContext& C)
		{
			constexpr int32 WorldWithBubbles = 33;
			constexpr int32 BubbleEvent = 0x12;
			constexpr int32 SwarmSize = 16;
			FPlayer& Player = C.S.Player;
			if (C.World.World != WorldWithBubbles || !C.IsInWater() || (C.S.Step & 0x3f) != 0)
			{
				return;
			}
			const auto Free = std::find(C.S.ObjectUsed.begin(), C.S.ObjectUsed.end(), uint8{0});
			if (Free == C.S.ObjectUsed.end())
			{
				return;
			}
			const int32 Place = static_cast<int32>(Free - C.S.ObjectUsed.begin());
			const int32 Column = Player.Column - Sine(Player.Y + C.S.Step * 0x10 + Place * 0x80 - 0x1e, 8) / 4;
			const int8 Direction = static_cast<int8>(Player.SpeedX);
			if (Player.IdleTime <= C.World.Level.IdleLimit)
			{
				SpawnObject(C, Direction, Player.Y - 0x1e, Column + (Player.bFacesRight ? 8 : 0), BubbleEvent);
				return;
			}
			Player.IdleTime = 0;
			if (C.Random(10) != 0)
			{
				return;
			}
			for (int32 Bubble = 0; Bubble < SwarmSize; ++Bubble)
			{
				const int32 Aside = Column + 2 + C.Random(2);
				const int32 Above = Player.Y - 0x14 + C.Random(10);
				SpawnObject(C, Direction, Above, Aside, BubbleEvent);
			}
		}

		/** The music goes at its own pace again, unless somebody else still runs. */
		void SlowMusic(FPlayContext& C)
		{
			for (int32 Index = 0; Index < C.S.PlayerCount; ++Index)
			{
				const FPlayer& Player = C.S.Of(Index).Player;
				if (Index != C.S.Turn && !Player.bOut && Player.FastFeet != 0)
				{
					return;
				}
			}
			C.Out.MusicPace = EMusicPace::Normal;
		}

		void CountDownTimes(FPlayContext& C)
		{
			FPlayer& Player = C.S.Player;
			if (Player.BlinkTime > 0 && --Player.BlinkTime < LastFrameOfSafety)
			{
				Player.bThrown = false;
			}
			if (Player.FastFeet != 0 && static_cast<uint16>(Player.FastFeet) < static_cast<uint16>(EndlessFeet) && --Player.FastFeet == 0)
			{
				SlowMusic(C);
			}
			Player.bHurt = false;
			if (Player.Health < 0)
			{
				Player.Health = 0;
				if (Player.Dying == 0)
				{
					Player.Dying = DeathLength;
				}
			}
		}

		/** The last minute is shown, and its end is deadly, where the game is hard. */
		void WatchTheClock(FPlayContext& C)
		{
			FPlayState& S = C.S;
			if (C.World.bEndlessTime)
			{
				if (S.Message.Text == EMessage::SecondsLeft)
				{
					S.Message.Y = FMessage::Gone;
				}
				return;
			}
			if (S.Difficulty < EDifficulty::Hard || S.End.Phase != EEndPhase::None || S.SecondsLeft >= 60 || S.SecondsLeft < 0)
			{
				return;
			}
			if (S.SecondsLeft > 0)
			{
				S.Message = {EMessage::SecondsLeft, 10, FMessage::Stays};
				return;
			}
			if (S.Player.Dying == 0)
			{
				S.Player.Dying = DeathLength;
				S.Player.DeathFrame = 0;
			}
			S.Message = FMessage::New(EMessage::TimeUp);
		}

		/** The level's tiles, but for those whose enemy or item is gone. */
		void ReloadGridWithoutWhatIsGone(FPlayContext& C)
		{
			const FLevel& Level = C.World.Level;
			const auto EventOf = [](uint16 Word) { return static_cast<std::size_t>((Word & Tile::EventMask) >> 8); };
			for (std::size_t Place = 0; Place < C.S.Grid.size(); ++Place)
			{
				uint16& Word = C.S.Grid[Place];
				const bool bStaysGone = EventOf(Word) == 0 && IsCounted(Level.Events[EventOf(Level.Grid[Place])]);
				Word = static_cast<uint16>(Level.Grid[Place] & (bStaysGone ? ~Tile::EventMask : 0xffff));
			}
		}

		/** All is where it was when the level began. */
		void ResetLevel(FPlayContext& C)
		{
			FPlayState& S = C.S;
			ReleaseObjects(C);
			C.World.bKeepsProgress ? ReloadGridWithoutWhatIsGone(C) : ReloadGrid(C);
			if (C.Annex != nullptr && !C.World.bKeepsProgress)
			{
				C.Annex->EnterLevel(C.World, S, C.Guests);
			}
			C.Out.bGridReloaded = true;
			S.Boss.Health = 0;
			S.WaterRest = S.LevelWater;
			S.WaterGoal = S.LevelWater;
			S.SecondsLeft = S.LevelSeconds;
			for (int32 Index = 0; Index < S.PlayerCount; ++Index)
			{
				FPlayer& Player = S.Of(Index).Player;
				Player.Kills = C.World.bKeepsProgress ? Player.Kills : 0;
				Player.Items = C.World.bKeepsProgress ? Player.Items : 0;
				Player.bBonusStage = false;
			}
		}

		/** The next life starts as bare as the first, from the last checkpoint. */
		void LoseAll(FPlayContext& C)
		{
			FPlayState& S = C.S;
			FPlayer& Player = S.Player;
			if (Player.FastFeet != 0)
			{
				SlowMusic(C);
			}
			Player.Animations = C.World.Level.PlayerAnimations[0];
			Player.SafeTime = 0;
			S.Sparks.fill({});
			Player.bRapidFire = false;
			Player.RapidFireWait = 0x0f;
			Player.Health = Player.FullHealth;
			Player.FastFeet = 0;
			Player.Bird = 0;
			if (Player.Flying == LastingEffect)
			{
				Player.Flying = 0;
			}
			Player.ShieldHits = 0;
			Player.LookOffset = 0;
			Player.bFacesRight = true;
			Player.JumpSpeed = Player.LevelJumpSpeed;
			S.Message = {EMessage::None, -0x1e, S.Message.Speed};
			Player.IdleTime = 0;
			Player.Ammo.fill(0);
			Player.Weapon = 0;
			S.Panel.Weapon = 0;
			C.Out.bBlasterShown = true;
		}

		bool IsAnotherInPlay(const FPlayState& S)
		{
			for (int32 Index = 0; Index < S.PlayerCount; ++Index)
			{
				if (Index != S.Turn && !S.Of(Index).Player.bOut)
				{
					return true;
				}
			}
			return false;
		}

		/** The level goes on without who has no life left. */
		void GoOut(FPlayContext& C)
		{
			constexpr int16 Row = 10;
			FPlayState& S = C.S;
			S.Player.bOut = true;
			S.Player.Lives = 0;
			S.Player.Flying = 0;
			S.Message = {EMessage::GameOver, Row, FMessage::Stays};
			C.FadeTo(EFadeTo::Black, FadeLength);
			S.Player.RespawnWait = FadeLength;
		}

		void Die(FPlayContext& C)
		{
			FPlayState& S = C.S;
			constexpr uint8 LeavesAfterLastLife = 0x2d;
			const bool bIsLastLife = --S.Player.Lives < 0;
			if (bIsLastLife && !IsAnotherInPlay(S))
			{
				S.Exit = ELevelExit::Lost;
				S.LeaveTime = LeavesAfterLastLife;
				S.Player.Flying = 0;
				C.FadeTo(EFadeTo::Black, FadeLength);
				return;
			}
			if (!C.IsAnotherStanding())
			{
				ResetLevel(C);
			}
			LoseAll(C);
			if (bIsLastLife)
			{
				GoOut(C);
				return;
			}
			if (C.World.Level.DeathFade == 1)
			{
				C.FadeTo(EFadeTo::Colour, FadeLength, {0x3f, 0, 0});
			}
			else
			{
				C.FadeTo(EFadeTo::Black, FadeLength);
			}
			S.Player.RespawnWait = FadeLength;
		}

		void StepDying(FPlayContext& C)
		{
			constexpr int16 Bottom = 0x7ff;
			FPlayer& Player = C.S.Player;
			if (Player.Dying == 0)
			{
				return;
			}
			--Player.Dying;
			if (Player.bCanFall)
			{
				++Player.Y;
			}
			if (Player.Y > Bottom)
			{
				Player.Dying = 0;
				Player.Y = Bottom;
			}
			if (Player.Dying == 0)
			{
				Die(C);
			}
		}
	}

	void LivePlayer(FPlayContext& C)
	{
		const FPlayer& Player = C.S.Player;
		C.ShowsNowOfPlayer(ShownBy::Player);
		const FLook Look = StepLook(C);
		if ((C.S.LeaveTime != 0 && C.S.Exit == ELevelExit::Lost) || Player.RespawnWait > 0)
		{
			const uint8 Death = Player.Animations[PlayerMove::Death];
			ShowPlayer(C, 0, Player.X, C.Animation(Death).FrameCount - 1, Look.Y, Player.Column, Death);
			return;
		}
		Breathe(C);
		if (Player.Dying == 0)
		{
			ShowAlive(C, Look);
		}
		else
		{
			ShowDying(C, Look);
		}
		CountDownTimes(C);
		WatchTheClock(C);
		StepDying(C);
	}
}
