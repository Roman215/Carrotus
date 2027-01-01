#include "Jazz2/Play/Objects.h"

#include <algorithm>

namespace Carrotus::Jazz2
{
	namespace
	{
		constexpr int32 FireSound = 0x4c;

		/** What the level says of the tile the object stands on. */
		int32 ParameterOf(const FStepContext& C, const FObject& O, int32 Shift, int32 Bits)
		{
			return C.EventParameter(TileOf(O.X), TileOf(O.Y), Shift, Bits);
		}

		/** Swells and fades, never quite in the same way. */
		int32 Unsteady(const FStepContext& C)
		{
			return Sine((C.S.Steps * 3 & 0x1ff) * 2) / 0x2000 + Sine(C.S.Steps * 4) / 0x2000;
		}
	}

	void StepSteadyLight(FStepContext& C, int32 Index)
	{
		if (C.Object(Index).State == ObjectState::FallsAsleep)
		{
			PutToSleep(C, Index);
		}
	}

	void StepPulsingLight(FStepContext& C, int32 Index)
	{
		constexpr int32 UsualSpeed = 0x10;
		FObject& O = C.Object(Index);
		int32& Speed = O.Own[2];
		int32& Phase = O.Own[3];
		if (O.State == ObjectState::Starts)
		{
			Speed = ParameterOf(C, O, 0, 8);
			if (Speed == 0)
			{
				Speed = UsualSpeed;
			}
			Phase = ParameterOf(C, O, 8, 4) << 6;
			O.State = ObjectState::Walks;
		}
		O.Light = static_cast<int8>(Sine(Speed * C.S.Steps + Phase) / 6000 + 11);
		if (O.State == ObjectState::FallsAsleep)
		{
			PutToSleep(C, Index);
		}
	}

	void StepFlickeringLight(FStepContext& C, int32 Index)
	{
		FObject& O = C.Object(Index);
		int32& Sounds = O.Own[2];
		if (O.State == ObjectState::FallsAsleep)
		{
			PutToSleep(C, Index);
		}
		if (O.State == ObjectState::Starts)
		{
			Sounds = ParameterOf(C, O, 0, 8);
			O.State = ObjectState::Walks;
		}
		if (Sounds != 0)
		{
			C.HoldSound(O, FireSound, Unsteady(C) + 0x80);
		}
	}

	void StepAmbientSound(FStepContext& C, int32 Index)
	{
		constexpr int32 WindSound = 0x1e3;
		constexpr int32 WaterSound = 0x199;
		FObject& O = C.Object(Index);
		int32& Sample = O.Own[2];
		int32& Volume = O.Own[3];
		int32& IsEverywhere = O.Own[4];
		int32& Fades = O.Own[5];
		switch (O.State)
		{
		case ObjectState::FallsAsleep:
			PutToSleep(C, Index);
			return;
		case ObjectState::Defeated:
			DeleteObject(C, Index);
			return;
		case ObjectState::Starts:
			Sample = ParameterOf(C, O, 0, 8);
			Sample = Sample == 0 ? WindSound : Sample == 1 ? FireSound : Sample == 2 ? WaterSound : Sample;
			Volume = ParameterOf(C, O, 8, 16) / 3;
			IsEverywhere = ParameterOf(C, O, 16, 1);
			Fades = ParameterOf(C, O, 17, 1);
			O.State = ObjectState::Walks;
			return;
		default:
			break;
		}
		const int32 VolumeNow = Volume + (Fades != 0 ? Unsteady(C) : 0);
		if (IsEverywhere != 0)
		{
			O.SoundPlace = static_cast<int8>(C.PlayLastingSoundAt(0, 0, Sample, VolumeNow, 0, O.SoundPlace));
			O.X = C.Player(0).X;
			O.Y = C.Player(0).Y;
			return;
		}
		C.HoldSound(O, Sample, VolumeNow);
	}

	void StepLightning(FStepContext& C, int32 Index)
	{
		FObject& O = C.Object(Index);
		O.State = ObjectState::Flies;
		if (++O.Counter > 3)
		{
			DeleteObject(C, Index);
		}
	}

	namespace
	{
		/** Flakes begin as far beside the picture too. */
		constexpr int32 BesideSnow = 32;

		/** The original has one in every step, however large its screen is. A view with more of the level gets as many more, to be snowed on as thickly. */
		int32 FlakesNow(const FStepContext& C)
		{
			constexpr int64 UsualArea = int64{640 + 2 * BesideSnow} * 480;
			if (C.World.AwakeWidth <= FPlayWorld::UsualWidth)
			{
				return 1;
			}
			const int64 Area = int64{C.World.ScreenWidth + 2 * BesideSnow} * C.World.ScreenHeight;
			const auto Until = [Area](int64 Steps) { return Steps * Area / UsualArea; };
			return static_cast<int32>(Until(int64{C.S.Steps} + 1) - Until(C.S.Steps));
		}
	}

	void StepSnow(FStepContext& C, int32 Index)
	{
		FObject& O = C.Object(Index);
		// After a death it is put to sleep and woken in the same step, takes itself for a second one and is gone for good.
		if (C.S.LastSnow == C.S.Steps)
		{
			if (!C.World.Fixes.bSnowGoesOn)
			{
				DeleteObject(C, Index);
			}
			return;
		}
		C.S.LastSnow = C.S.Steps;
		O.State = ObjectState::Flies;
		O.Frame = 0;
		for (int32 Each = 0; Each < MostPlayers; ++Each)
		{
			const FPlayer& P = C.Player(Each);
			for (int32 Flakes = P.bPlays ? FlakesNow(C) : 0; Flakes > 0; --Flakes)
			{
				const int32 Across = static_cast<int32>(C.Random() & 0x7fff);
				const int32 Down = static_cast<int32>(C.Random() & 0x7fff);
				AddSnowflake(C, P.SpeedX - BesideSnow * Pixel + (C.World.ScreenWidth + 2 * BesideSnow) * Across * 2 + P.CameraX,
					P.CameraY - BesideSnow * Pixel + Down * C.World.ScreenHeight * 2);
			}
		}
	}
}
