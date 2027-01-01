#include "Jazz1/Play/Play.h"

#include "Jazz1/Play/Annex.h"
#include "Jazz1/Play/Camera.h"
#include "Jazz1/Play/Contacts.h"
#include "Jazz1/Play/DropThrough.h"
#include "Jazz1/Play/Effects.h"
#include "Jazz1/Play/LevelEnd.h"
#include "Jazz1/Play/Objects.h"
#include "Jazz1/Play/Panel.h"
#include "Jazz1/Play/Places.h"
#include "Jazz1/Play/Player.h"
#include "Jazz1/Play/Shots.h"
#include "Jazz1/Play/Waking.h"

#include <algorithm>

namespace Carrotus::Jazz1
{
	namespace
	{
		constexpr int16 SafeAtStart = 0x78;

		/** A recording shows whether a second is over; the clock of the original ticks once a step. */
		void TickClock(const FPlayWorld& World, FPlayState& S)
		{
			constexpr int16 StepsPerSecond = 69;
			++S.Ticks;
			if (--S.TimerCount < 1)
			{
				S.SecondsLeft = static_cast<int16>(S.SecondsLeft - (World.bEndlessTime && S.SecondsLeft <= 0 ? 0 : 1));
				S.TimerCount = StepsPerSecond;
			}
		}

		void MakeSafe(FPlayer& Player)
		{
			Player.SafeTime = SafeAtStart;
			Player.BlinkTime = SafeAtStart + 1;
		}

		/** The next life begins, or for who is out the view of somebody else's. */
		void ReturnToLevel(FPlayContext& C)
		{
			FPlayState& S = C.S;
			C.Out.bViewPut = true;
			C.FadeTo(EFadeTo::LevelFromBlack, FadeInLength);
			if (S.Player.bOut)
			{
				return;
			}
			PlacePlayer(S.Player, S.Player.Checkpoint);
			PlaceView(S.Camera, S.Player.CheckpointCamera.X, S.Player.CheckpointCamera.Y);
			S.Camera.ShakeX = 0;
			S.Camera.ShakeY = 0;
			WakeWindow(C);
			if (!C.IsAnotherStanding())
			{
				S.SecondsLeft = S.LevelSeconds;
			}
			MakeSafe(S.Player);
		}

		/** Play stands still behind a fade: the next life begins, or a warp opens elsewhere. */
		void Reappear(FPlayContext& C)
		{
			FPlayState& S = C.S;
			if (S.Player.RespawnWait > 0)
			{
				if (--S.Player.RespawnWait == 0)
				{
					ReturnToLevel(C);
				}
			}
			else if (S.WarpWait > 0 && --S.WarpWait == 0)
			{
				if (S.bWarps)
				{
					PlacePlayer(S.Player, S.WarpTo);
					PlaceView(S.Camera, S.WarpTo.X - 0x92, S.WarpTo.Y - ViewAbovePlayer);
					C.Out.bViewPut = true;
					WakeWindow(C);
					S.bWarps = false;
					MakeSafe(S.Player);
				}
				C.FadeTo(EFadeTo::Level, FadeInLength);
			}
		}

		void RaiseWater(FPlayState& S)
		{
			S.WaterRest = static_cast<int16>(S.WaterRest + std::clamp(S.WaterGoal - S.WaterRest, -2, 2));
		}

		void SwingWater(FPlayContext& C)
		{
			constexpr int32 Height = 15;
			if (C.World.Level.HasWater())
			{
				C.S.WaterY = static_cast<int16>(C.S.WaterRest + Sine(C.S.Step * 8, Height) + Height + 1);
			}
		}

		void ShowMoon(FPlayContext& C)
		{
			constexpr uint8 NightView = 1;
			if (C.World.Level.View == NightView)
			{
				const FCamera& Camera = C.S.Camera;
				C.ShowsNow(ShownBy::Nothing);
				C.ShowSprite(0, 0, C.World.Level.MoonSprite + (Camera.X & 3), Camera.Y + 0x14, Camera.Column + 0x40);
				FPicture& Moon = C.Out.Pictures[static_cast<std::size_t>(C.Out.PictureCount - 1)];
				Moon.Kind = EPicture::BehindAll;
				Moon.bOnScreen = true;
			}
		}

		void StepPlayer(FPlayContext& C)
		{
			FPlayer& Player = C.S.Player;
			TouchBlocks(C);
			Player.bIdles = false;
			Player.bCrouches = false;
			Player.bFiredNow = false;
			if (Player.bThrown && Player.Flying != 0 && Player.BlinkTime < SafeAtStart / 2)
			{
				Player.bThrown = false;
			}
			const bool bSteered = !Player.bThrown && Player.Dying == 0;
			if (bSteered)
			{
				DropThrough(C);
			}
			if (C.Guest != nullptr)
			{
				StepGuest(C, bSteered);
				return;
			}
			if (bSteered)
			{
				SteerPlayer(C);
			}
			MovePlayer(C);
		}

		/** What the step shows besides the level's things, in the order the original adds it. */
		void StepOverlays(FPlayContext& C)
		{
			C.ForEachView([&] { ShowMoon(C); });
			C.ForEachPlayer(
				[&]
				{
					StepSparks(C);
					if (C.S.Player.Bird != 0)
					{
						StepBird(C);
					}
				});
			C.ForEachView([&] { ShowBossBar(C); });
			StepBossBar(C);
			if (C.S.End.Phase == EEndPhase::Counting)
			{
				CountLevelEnd(C);
			}
			else
			{
				C.ForEachView([&] { StepMessage(C); });
			}
		}

		void StepFade(FFade& Fade)
		{
			if (Fade.bRuns && ++Fade.Step > Fade.Length)
			{
				Fade.bRuns = false;
			}
		}

	}

	void LeavePlay(FPlayState& State, ELevelExit Exit, uint8 LeaveTime, uint16 FadeLength)
	{
		State.Exit = Exit;
		State.LeaveTime = LeaveTime;
		for (int32 Index = 0; Index < State.PlayerCount; ++Index)
		{
			State.Of(Index).Fade = {true, EFadeTo::Black, {}, 0, FadeLength};
		}
	}

	bool StepLastFade(FPlayState& State)
	{
		bool bRuns = false;
		for (int32 Index = 0; Index < State.PlayerCount; ++Index)
		{
			FFade& Fade = State.Of(Index).Fade;
			StepFade(Fade);
			bRuns = bRuns || Fade.bRuns;
		}
		return bRuns;
	}

	namespace
	{
		/** Wakes what has come into sight since so much was awake. */
		void WakeMore(const FPlayWorld& World, FPlayState& S, int32 WidthBefore, int32 RowsBefore)
		{
			if (World.AwakeWidth > WidthBefore || World.AwakeHeight + World.AwakeBelow > RowsBefore)
			{
				FPlayOutput Output;
				FPlayContext C{World, S, Output};
				C.ForEachView([&] { WakeWindow(C); });
			}
		}
	}

	void ChangeView(FPlayWorld& World, FPlayState& S, int32 Width, int32 Height, bool bAllAwake, int32 Below)
	{
		const int32 WidthBefore = World.AwakeWidth;
		const int32 RowsBefore = World.AwakeHeight + World.AwakeBelow;
		World.SetView(Width, Height, bAllAwake, Below);
		WakeMore(World, S, WidthBefore, RowsBefore);
	}

	void GoOnFrom(const FPlayWorld& World, FPlayState& S, const FPlayState& Kept, int32 AwakeWidth, int32 AwakeRows)
	{
		std::array<FFade, FPlayState::MostPlayers> Fades;
		for (int32 Index = 0; Index < FPlayState::MostPlayers; ++Index)
		{
			Fades[static_cast<std::size_t>(Index)] = S.Of(Index).Fade;
		}
		S = Kept;
		for (int32 Index = 0; Index < FPlayState::MostPlayers; ++Index)
		{
			S.Of(Index).Fade = Fades[static_cast<std::size_t>(Index)];
		}
		WakeMore(World, S, AwakeWidth, AwakeRows);
	}

	namespace
	{
		void ClearOutput(FPlayOutput& Output, const FPlayInput& Input)
		{
			Output.PictureCount = 0;
			Output.SoundCount = 0;
			Output.bGridReloaded = false;
			Output.bPauses = Input.bPauses;
			Output.Turn = 0;
			static_cast<FOwnOutput&>(Output) = {};
			Output.Others.fill({});
		}

		void ReadKeys(FPlayState& S, const FPlayInput& Input)
		{
			const uint32 Keys = Input.KeysOf(S.Turn);
			const uint32 Changed = Keys ^ S.HeldKeys;
			S.KeysDown = (S.KeysDown & ~Changed) | (Keys & Changed);
			S.HeldKeys = Keys;
		}

		/** Where the views go after all has moved. */
		void StepViews(FPlayContext& C)
		{
			FPlayState& S = C.S;
			C.ForEachPlayer(
				[&]
				{
					ChooseAnimation(C);
					CarryPlayer(C);
					AimCamera(C);
				});
			S.bOddStep = !S.bOddStep;
			C.ForEachPlayer(
				[&]
				{
					ScrollCamera(C);
					S.Player.Column = static_cast<int16>(static_cast<uint16>(S.Player.X) >> 2);
					C.FindViewTile();
				});
			C.ForEachView(
				[&]
				{
					if (S.Player.bOut && S.Player.RespawnWait == 0)
					{
						WatchAnother(C);
					}
				});
		}

		/** The players meet what is around them. */
		void StepContacts(FPlayContext& C)
		{
			const FPlayState& S = C.S;
			C.ForEachPlayer(
				[&]
				{
					TouchSpikes(C);
					WakeEdges(C);
					ShowGuestShots(C);
				});
			C.ForEachView(
				[&]
				{
					if (!S.Player.bOut)
					{
						LivePlayer(C);
					}
				});
			C.ForEachPlayer(
				[&]
				{
					if (S.End.Phase < EEndPhase::Counting && S.Player.Dying == 0)
					{
						TouchObjects(C);
					}
				});
		}
	}

	void StepPlay(const FPlayWorld& World, FPlayState& S, const FPlayInput& Input, FPlayOutput& Output, std::span<IGuest* const> Guests, IAnnex* Annex)
	{
		ClearOutput(Output, Input);
		FPlayContext C{World, S, Output};
		C.Guests = Guests;
		C.Annex = Annex;
		C.Others = Annex;
		C.GiveTurn(0);
		TickClock(World, S);
		C.ForEachView([&] { ReadKeys(S, Input); });
		C.ForEachView([&] { Reappear(C); });
		RaiseWater(S);
		C.ForEachPlayer([&] { StepPlayer(C); });
		StepObjects(C);
		if (Annex != nullptr)
		{
			Annex->Step(C);
		}
		StepViews(C);
		++S.Step;
		S.bFourthStep = (S.Step & 3) == 0;
		if (S.LeaveTime != 0)
		{
			++S.LeaveTime;
		}
		StepContacts(C);
		StepShots(C);
		C.ForEachPlayer([&] { StepGuestShots(C); });
		StepAnnexShots(C);
		StepEffects(C);
		StepPieces(C);
		C.ForEachView([&] { StepPanel(C); });
		StepOverlays(C);
		SwingWater(C);
		C.ForEachView([&] { StepFade(S.Fade); });
	}

	void StepPlay(const FPlayWorld& World, FPlayState& S, const FPlayInput& Input, FPlayOutput& Output, IGuest* Guest)
	{
		StepPlay(World, S, Input, Output, std::span<IGuest* const>(&Guest, 1));
	}
}
