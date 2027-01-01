#include "Guests/FirstStep.h"
#include "Jazz2/Play/Game.h"
#include "Jazz2/Play/Objects.h"
#include "Jazz2/Play/Players.h"

#include <algorithm>

namespace Carrotus::Jazz2
{
	void StepTiles(const FPlayWorld& World, FPlayState& State)
	{
		constexpr int64 StepsPerSecond = 70;
		const int64 Milliseconds = State.Steps * int64{1000} / StepsPerSecond;
		for (std::size_t Index = 0; Index < State.TileCycles.size(); ++Index)
		{
			if (const std::vector<uint16>& Cycle = State.TileCycles[Index]; !Cycle.empty())
			{
				State.TilesNow[Index] = Cycle[static_cast<std::size_t>(World.Level.AnimatedTiles[Index].Rate * Milliseconds / 1000) % Cycle.size()];
			}
		}
	}

	namespace
	{
		void SoundShield(FStepContext& C, FPlayer& P)
		{
			constexpr int32 HummingSound = 0x4e;
			constexpr int32 WarningSound = 0x43;
			constexpr int32 LastWarningSound = 0x44;
			if (P.ShieldTime <= 0)
			{
				return;
			}
			if (P.ShieldTime < 420)
			{
				P.SoundPlace = C.PlayLastingSoundAt(P.X, P.Y, HummingSound, 0, 0, P.SoundPlace);
			}
			if (P.ShieldTime < 280 && (C.S.Steps & 7) == 0)
			{
				C.PlaySoundAt(P.X, P.Y, WarningSound);
			}
			if (P.ShieldTime < 140 && (C.S.Steps & 15) == 0)
			{
				C.PlaySoundAt(P.X, P.Y, LastWarningSound);
			}
		}

		void StepOnePlayer(FStepContext& C, int32 Index, const FPlayerInput& Input)
		{
			FPlayer& P = C.Player(Index);
			P.Input = Input;
			ControlPlayer(C, Index);
			if (C.S.CamerasHurry > 0)
			{
				StepCamera(C, Index);
			}
			StepPlayer(C, Index);
			WakeAround(C, Index);
			StepCamera(C, Index);
			WakeInSight(C, Index);
			if (P.Finished != 0)
			{
				++P.Finished;
			}
			if (C.S.LevelEndSteps != 0)
			{
				for (FMessage& Message : P.Messages)
				{
					Message.Kind = 0;
				}
			}
			SoundShield(C, P);
		}

		void StepLevelEndSteps(FStepContext& C)
		{
			constexpr int32 LoudVolume = 0x80;
			constexpr int32 JazzWords = 0xc9;
			constexpr int32 LoriWords = 0xca;
			constexpr int32 SpazWords = 0xcb;
			if (C.S.LevelEndSteps == 0)
			{
				return;
			}
			if (C.S.LevelEndSteps == 1)
			{
				const int32 Who = C.Player(C.S.LevelEndPlayer).Character;
				C.Out.Music = EMusicOrder::Stops;
				C.PlaySoundAt(0, 0, Who == Character::Spaz ? SpazWords : Who == Character::Lori ? LoriWords : Who == Character::FirstJazz ? C.World.FirstJazz->EndSound : JazzWords,
					LoudVolume);
			}
			++C.S.LevelEndSteps;
		}

		/** The water goes a pixel at most towards its place, which goes up and down a little. */
		void StepWater(FPlayState& S)
		{
			if (S.WaterLevel == FPlayState::NoWater)
			{
				return;
			}
			const int32 Wanted = Wrapped(int64{S.WaterTarget} + Sine(S.Steps) * 8);
			if (S.WaterLevel + Pixel < Wanted)
			{
				S.WaterLevel += Pixel;
			}
			else if (S.WaterLevel - Pixel > Wanted)
			{
				S.WaterLevel -= Pixel;
			}
		}
	}

	void TakeRequest(const FPlayWorld& World, FPlayState& State, FPlayOutput& Out, FPlayRequest Request)
	{
		FStepContext C{World, State, Out};
		if (World.PlayerCount == 1 && Request.Weapon != 0)
		{
			ChooseWeapon(C, Request.Weapon - 1);
		}
		if (World.Mode == EGameMode::Single && Request.Cheat != ECheat::None)
		{
			Cheat(C, Request.Cheat);
		}
	}

	void StepGame(const FPlayWorld& World, FPlayState& State, FPlayOutput& Out, std::span<const FPlayerInput> Inputs, FPlayRequest Request)
	{
		Out.Clear();
		FStepContext C{World, State, Out};
		++State.Steps;
		State.Random.Deal(World.Tables.Luck, static_cast<uint32>(State.Steps));
		C.FreeFinishedSounds();
		// What stands there is the length of the last number the panel wrote or an address of the stack: near, either way.
		State.LastDown = 1;
		TakeRequest(World, State, Out, Request);
		for (int32 Index = 0; Index < MostPlayers; ++Index)
		{
			if (C.Player(Index).bPlays)
			{
				const auto Slot = static_cast<std::size_t>(Index);
				StepOnePlayer(C, Index, Slot < Inputs.size() ? Inputs[Slot] : FPlayerInput{});
			}
		}
		StepLevelEndSteps(C);
		Guests::NoteShotsAtFirstThings(C);
		StepObjects(C);
		Guests::StepFirstThings(C);
		for (int32 Index = 0; Index < MostPlayers; ++Index)
		{
			if (C.Player(Index).bPlays)
			{
				ShowPlayer(C, Index);
			}
		}
		Out.Pictures.insert(Out.Pictures.end(), Out.OverPlayers.begin(), Out.OverPlayers.end());
		StepTiles(World, State);
		StepParticles(C);
		StepWater(State);
		C.StepSounds();
		State.CamerasHurry = std::max(State.CamerasHurry - 1, 0);
		for (int32 Index = 0; Index < MostPlayers; ++Index)
		{
			if (C.Player(Index).bPlays)
			{
				StepView(C, Index);
			}
		}
	}
}
