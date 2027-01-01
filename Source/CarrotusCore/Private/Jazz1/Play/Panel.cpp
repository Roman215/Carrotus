#include "Jazz1/Play/Panel.h"

#include <algorithm>

namespace Carrotus::Jazz1
{
	EWeaponPicture TurnIn(FPanel& Panel, uint8 Weapon)
	{
		if (Panel.Weapon != Weapon)
		{
			Panel.WeaponTurn = 0;
			Panel.Weapon = Weapon;
		}
		else if (Panel.WeaponTurn < FPanel::WeaponTurned)
		{
			++Panel.WeaponTurn;
			return EWeaponPicture::TurnsIn;
		}
		return EWeaponPicture::Stays;
	}

	namespace
	{
		constexpr int16 WeaponTurned = FPanel::WeaponTurned;

		void StepScore(FPlayState& S)
		{
			const int32 Score = static_cast<int32>(S.Player.Score);
			int32& Shown = S.Panel.Score;
			if (Score < Shown)
			{
				Shown -= 10;
			}
			else if (S.bOddStep && Shown < Score)
			{
				Shown += Shown + 50 < Score ? 50 : 1;
			}
		}

		void StepAmmo(FPlayContext& C)
		{
			constexpr uint16 MostShown = 999;
			FPlayState& S = C.S;
			uint16& Shown = S.Panel.Ammo;
			uint16& Ammo = S.Player.Ammo[S.Player.Weapon];
			S.Panel.bEndless = C.IsEndless(S.Player.Weapon);
			if (S.Player.Weapon == 0 || S.Panel.bEndless)
			{
				Shown = 0;
			}
			else if (Ammo != Shown)
			{
				Ammo = std::min(Ammo, MostShown);
				Shown = static_cast<uint16>(std::clamp<int32>(Ammo, Shown - 2, Shown + 2));
			}
		}

		/** The picture of a weapon turns in from the side; asked for what is there already, it answers with noise. */
		void StepWeapon(FPlayContext& C)
		{
			constexpr uint8 LastNoise = 0xf2;
			constexpr uint8 FirstNoise = 0xff;
			constexpr uint16 NoisePlaces = 0x3f80;
			constexpr uint16 NoiseKinds = 20000;
			const uint8 Weapon = C.S.Player.Weapon;
			FPanel& Panel = C.S.Panel;
			const auto DrawNoise = [&] {
				C.Out.WeaponPicture = EWeaponPicture::Noise;
				C.Out.Noise[0] = C.Random(NoisePlaces);
				C.Out.Noise[1] = C.Random(NoiseKinds);
			};
			if (Panel.Weapon >= LastNoise)
			{
				--Panel.Weapon;
				if (Panel.WeaponTurn < WeaponTurned || Panel.Weapon < LastNoise)
				{
					Panel.Weapon = Weapon;
					Panel.WeaponTurn = WeaponTurned;
					C.Out.WeaponPicture = EWeaponPicture::Whole;
				}
				else
				{
					DrawNoise();
				}
			}
			else if (Panel.WeaponTurn == -1)
			{
				DrawNoise();
				Panel.Weapon = FirstNoise;
				Panel.WeaponTurn = 0x1e;
			}
			else
			{
				C.Out.WeaponPicture = TurnIn(Panel, Weapon);
			}
		}
	}

	namespace
	{
		/** A hit sets the bar moving. */
		int32 BarFrameOf(const FPlayState& S)
		{
			const bool bIsHit = S.ObjectFlash[static_cast<std::size_t>(S.Boss.Object)] > 1;
			return S.Boss.BarFrame == 0 && bIsHit ? 1 : S.Boss.BarFrame;
		}
	}

	void StepPanel(FPlayContext& C)
	{
		constexpr int16 MostSeconds = 599;
		FPlayState& S = C.S;
		if (S.End.Phase == EEndPhase::None && S.Player.RespawnWait == 0)
		{
			S.SecondsLeft = std::min(S.SecondsLeft, MostSeconds);
		}
		S.Panel.bEndlessTime = C.World.bEndlessTime;
		StepScore(S);
		StepAmmo(C);
		StepWeapon(C);
	}

	void StepBossBar(FPlayContext& C)
	{
		FBoss& Boss = C.S.Boss;
		if (Boss.Health > 0)
		{
			const int32 Next = BarFrameOf(C.S) + 1;
			const bool bGoesOn = Next > 1 && Next <= C.Animation(C.World.Level.BossBarAnimation).FrameCount;
			Boss.BarFrame = static_cast<decltype(Boss.BarFrame)>(bGoesOn ? Next : 0);
		}
	}

	void ShowBossBar(FPlayContext& C)
	{
		constexpr int32 LowestInView = 0x8c;
		constexpr int32 ColumnInView = 0x46;
		const FBoss& Boss = C.S.Boss;
		if (Boss.Health <= 0)
		{
			return;
		}
		const int32 First = C.Out.PictureCount;
		C.ShowsNow(ShownBy::Nothing);
		C.ShowAnimation(FPicture::InFront, C.S.Camera.X, BarFrameOf(C.S), C.S.Camera.Y + LowestInView - Boss.Health,
			C.S.Camera.Column + ColumnInView, C.World.Level.BossBarAnimation);
		for (int32 Index = First; Index < C.Out.PictureCount; ++Index)
		{
			C.Out.Pictures[static_cast<std::size_t>(Index)].bOnScreen = true;
		}
	}

	void StepMessage(FPlayContext& C)
	{
		C.Out.bMessageStepped = true;
		if (C.S.DemoPlace < 0)
		{
			Pass(C.S.Message, C.S.bOddStep);
		}
	}

	void Pass(FMessage& Message, bool bOddStep)
	{
		if (Message.Y <= FMessage::Gone || Message.Speed == FMessage::Stays)
		{
			return;
		}
		Message.Speed = static_cast<int16>(Message.Speed - (bOddStep ? 1 : 0));
		if (Message.Speed < 0)
		{
			Message.Y = static_cast<int16>(Message.Y + Message.Speed);
		}
		Message.Y = std::max(Message.Y, FMessage::Gone);
	}
}
