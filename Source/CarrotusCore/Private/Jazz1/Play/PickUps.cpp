#include "Jazz1/Play/Contacts.h"
#include "Jazz1/Play/Effects.h"
#include "Jazz1/Play/LevelEnd.h"
#include "Jazz1/Play/Objects.h"

#include <algorithm>

namespace Carrotus::Jazz1
{
	namespace
	{
		constexpr int32 StepsPerSecond = 60;
		constexpr int32 BlastWeapon = 5;
		constexpr int32 ChargeWeapon = 6;

		/** Someone without any ammunition takes up the first weapon they find some for. */
		void Load(FPlayContext& C, int32 Weapon, uint16 Shots, bool bTakesUp)
		{
			constexpr std::array<uint8, 4> Others{1, 2, 3, 4};
			FPlayer& Player = C.S.Player;
			const bool bHasNothing = Player.Weapon == 0 && std::ranges::none_of(Others, [&C](uint8 Other) { return C.HasShots(Other); });
			if (bTakesUp && bHasNothing)
			{
				Player.Weapon = static_cast<uint8>(Weapon);
			}
			uint16& Ammo = Player.Ammo[static_cast<std::size_t>(Weapon)];
			Ammo = static_cast<uint16>(Ammo + Shots);
		}

		void ChangeGuise(FPlayContext& C, std::size_t Guise)
		{
			constexpr std::size_t FlyingOne = 1;
			FPlayer& Player = C.S.Player;
			Player.Animations = C.World.Level.PlayerAnimations[Guise];
			if (Guise == FlyingOne)
			{
				Player.Flying = FlyingGuise;
			}
			else if (Player.Flying == LastingEffect)
			{
				Player.Flying = 0;
			}
		}

		void TakeFastFeet(FPlayContext& C, uint8 Seconds)
		{
			FPlayer& Player = C.S.Player;
			if (Player.FastFeet == 0)
			{
				C.Out.MusicPace = EMusicPace::Fast;
				C.Flash({0, 0x3f, 0x3f}, 0x0f, 10);
			}
			if (Player.FastFeet != EndlessFeet)
			{
				Player.FastFeet = static_cast<int16>(Seconds * StepsPerSecond);
			}
		}

		/** The bird comes to the player along the way from where it was found. */
		void FreeBird(FPlayContext& C, FObject& Object)
		{
			FPlayer& Player = C.S.Player;
			if (Player.Bird != 0)
			{
				return;
			}
			Player.Bird = LastingEffect;
			Player.BirdPlace = static_cast<int16>(Player.BirdTrail.size() - 1);
			// The object's own place becomes pixels here and stays so.
			Object.X = static_cast<int16>(Object.X * 4);
			const int16 WayX = static_cast<int16>(Player.X - Object.X);
			const int16 WayY = static_cast<int16>(Player.Y - Object.Y);
			for (std::size_t Place = 0; Place < Player.BirdTrail.size(); ++Place)
			{
				const int32 Part = static_cast<int32>(Place);
				Player.BirdTrail[Place] = {static_cast<int16>(static_cast<int16>(WayX * Part) / 64 + Object.X),
					static_cast<int16>(static_cast<int16>(WayY * Part) / 64 + Object.Y)};
			}
		}

		void TakeTime(FPlayState& S)
		{
			constexpr int16 MostSeconds = 0x257;
			constexpr int16 Minute = 60;
			S.SecondsLeft = static_cast<int16>(S.SecondsLeft < MostSeconds - Minute ? S.SecondsLeft + Minute : MostSeconds);
			for (int32 Index = 0; Index < S.PlayerCount; ++Index)
			{
				FOwnState& Own = S.Of(Index);
				Own.Message.Y = Own.Player.bOut ? Own.Message.Y : FMessage::Gone;
			}
		}

		/** Two of the sounds of things are Jazz's own voice. */
		bool GuestSaysInstead(const FPlayContext& C, uint8 Sound)
		{
			if (Sound == 0 || Sound > C.World.Level.SoundNames.size())
			{
				return false;
			}
			const std::string& Name = C.World.Level.SoundNames[Sound - std::size_t{1}];
			return (Name == "YUM1" && C.GuestSays(EGuestWord::Eat)) || (Name == "YEAHOO" && C.GuestSays(EGuestWord::Cheer));
		}

	}

	void LoseBoard(FPlayContext& C)
	{
		FPlayer& Player = C.S.Player;
		if (Player.Flying == 0 || Player.Flying == FlyingGuise)
		{
			return;
		}
		Player.Flying = 0;
		AddPiece(C, EPiece::Playing, Player.bFacesRight ? C.World.Level.BoardRight : C.World.Level.BoardLeft, Player.bFacesRight ? 1 : -1, 1,
			Player.Y + 0x1d, Player.Column);
	}

	void TakeBoard(FPlayer& Player)
	{
		if (Player.Flying != FlyingGuise)
		{
			Player.Flying = LastingEffect;
		}
	}

	void FireFaster(FPlayer& Player)
	{
		if (!Player.bRapidFire)
		{
			Player.RapidFireWait = 0x0f;
			Player.bRapidFire = true;
		}
		else if (Player.RapidFireWait > 6)
		{
			--Player.RapidFireWait;
		}
	}

	void PickUp(FPlayContext& C, FObject& Object)
	{
		FPlayState& S = C.S;
		FPlayer& Player = S.Player;
		Player.Score += Object.Points;
		if (!GuestSaysInstead(C, Object.Sound))
		{
			C.PlaySoundAt(Object.X - S.Camera.Column, Object.Sound);
		}
		switch (Object.Kind)
		{
		case ObjectKind::Invulnerability:
			Player.SafeTime = static_cast<int16>(Object.A * StepsPerSecond);
			Player.SafeSound = Object.Sound;
			break;
		case ObjectKind::SmallHealth:
			Player.Health = static_cast<int16>(std::min<int32>(Player.Health + 8, Player.FullHealth));
			break;
		case ObjectKind::FullHealth:
			Player.Health = Player.FullHealth;
			break;
		case ObjectKind::Life:
			++Player.Lives;
			break;
		case ObjectKind::HighJump:
			--Player.JumpSpeed;
			break;
		case ObjectKind::Time:
			TakeTime(S);
			break;
		case ObjectKind::Checkpoint:
			// It is there for one of them alone, and so it counts for all.
			for (int32 Index = 0; Index < S.PlayerCount; ++Index)
			{
				S.Of(Index).Player.CheckpointCamera = {S.Camera.X, S.Camera.Y};
				S.Of(Index).Player.Checkpoint = {static_cast<int16>(Object.X * 4), static_cast<int16>(Object.Y - 0x28)};
			}
			break;
		case ObjectKind::Item:
			++Player.Items;
			break;
		case ObjectKind::RapidFire:
			FireFaster(Player);
			break;
		case ObjectKind::Warp:
			C.Flash({0, 0x3f, 0x3f}, 0x0f, 0x0f);
			S.bWarps = true;
			S.WarpTo = {static_cast<int16>(Object.A << 5), static_cast<int16>(Object.B << 5)};
			break;
		case ObjectKind::ManyCharges:
			Load(C, ChargeWeapon, 10, false);
			break;
		case ObjectKind::Charge:
			Load(C, ChargeWeapon, 1, false);
			break;
		case ObjectKind::FirstWeapon:
		case ObjectKind::FirstWeapon + 1:
		case ObjectKind::FirstWeapon + 2:
			Load(C, Object.Kind - ObjectKind::FirstWeapon + 1, 15, true);
			break;
		case ObjectKind::FirstAmmo:
		case ObjectKind::FirstAmmo + 1:
		case ObjectKind::FirstAmmo + 2:
			Load(C, Object.Kind - ObjectKind::FirstAmmo + 1, 2, true);
			break;
		case ObjectKind::FourthWeapon:
			Load(C, 4, 15, false);
			break;
		case ObjectKind::FourthAmmo:
			Load(C, 4, 2, false);
			break;
		case ObjectKind::FirstGuise:
		case ObjectKind::FirstGuise + 1:
		case ObjectKind::FirstGuise + 2:
		case ObjectKind::LastGuise:
			ChangeGuise(C, Object.Kind - std::size_t{ObjectKind::FirstGuise});
			break;
		case ObjectKind::FastFeet:
			TakeFastFeet(C, Object.A);
			break;
		case ObjectKind::EndSign:
			StartLevelEnd(C, Object.X * 4 - 0x94, Object.Y - 0x64);
			break;
		case ObjectKind::Blast:
			Load(C, BlastWeapon, 1, false);
			Player.BlastAnimation = Object.A;
			break;
		case ObjectKind::SmallShield:
			Player.SmallShield = LastingEffect;
			break;
		case ObjectKind::Bird:
			FreeBird(C, Object);
			break;
		case ObjectKind::Board:
			TakeBoard(Player);
			break;
		case ObjectKind::FullShield:
			Player.ShieldHits = 4;
			break;
		case ObjectKind::BonusStage:
			C.PlaySound(C.World.Level.BonusSound);
			Player.bBonusStage = true;
			C.Flash({0x3f, 0x3f, 0}, 0x0f, 10);
			break;
		case ObjectKind::LoseBoard:
			LoseBoard(C);
			break;
		case ObjectKind::Exit:
			LeaveFor(C, static_cast<uint8>(Object.A), static_cast<uint8>(Object.B));
			break;
		default:
			break;
		}
	}
}
