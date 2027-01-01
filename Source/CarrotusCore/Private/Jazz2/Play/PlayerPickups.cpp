#include "Jazz2/Play/Objects.h"
#include "Jazz2/Play/Players.h"

#include <algorithm>

namespace Carrotus::Jazz2
{
	namespace
	{
		constexpr int32 ShotsInThing = 3;
		constexpr int32 CoinSound = 0x4f;
		constexpr int32 AmmoSound = 0x8b;
		constexpr int32 LifeSound = 0x6c;
		constexpr int32 FirstDrinkSound = 0x55;
		constexpr int32 FirstFoodSound = 0x59;

		/** What stands for a sound's number: it stays where it is, the usual sound that climbs, none. */
		constexpr int32 NotTaken = -1;
		constexpr int32 Climbs = -2;
		constexpr int32 Silent = 0;

		int32 OneOfFour(FStepContext& C, int32 First)
		{
			return First + static_cast<int32>(C.Random() & 3);
		}

		void TakeGem(FStepContext& C, FPlayer& P, const FObject& O)
		{
			const int32 Kind = O.Own[2];
			const int32 Before = P.Gems[0];
			const int32 Worth = Kind == 2 ? 5 : Kind == 3 ? 10 : 1;
			if (C.World.Mode == EGameMode::TreasureHunt)
			{
				P.Gems[0] += Worth;
				TellTaken(P, FMessage::Coins, Kind, O);
				return;
			}
			// All gems are counted by their kind, and green and blue ones as red ones besides.
			if (Kind == 2 || Kind == 3)
			{
				P.Gems[0] += Worth;
			}
			++P.Gems[static_cast<std::size_t>(Kind - 1)];
			TellGems(C.World, P, Before, Kind, O);
		}

		int32 TakeCarrot(FStepContext& C, FPlayer& P, bool bFull)
		{
			const int8 Most = C.World.Mode == EGameMode::CaptureTheFlag ? 3 : 5;
			if (P.Health >= Most)
			{
				P.Health = Most;
				return NotTaken;
			}
			P.Health = bFull ? Most : static_cast<int8>(P.Health + 1);
			P.Invincible = bFull ? 0x15e : 0x46;
			if (bFull && P.Character == Character::Spaz)
			{
				return 0x1b0;
			}
			return bFull && P.Character == Character::Jazz ? 0x115 : OneOfFour(C, FirstFoodSound);
		}

		int32 Eat(FStepContext& C, FPlayer& P, int32 FirstSound)
		{
			constexpr int32 RushEvery = 100;
			constexpr int32 RushTime = 0x578;
			constexpr int32 RushSound = 0x198;
			++P.Eaten;
			if (P.Eaten % RushEvery != 0 || P.BossSong != 0)
			{
				return OneOfFour(C, FirstSound);
			}
			P.SugarRush = RushTime;
			C.Out.Music = EMusicOrder::Stops;
			C.PlaySoundEverywhere(RushSound);
			return FirstSound == FirstDrinkSound ? OneOfFour(C, FirstSound) : Silent;
		}

		int32 Take(FStepContext& C, FPlayer& P, const FObject& O)
		{
			switch (O.Number)
			{
			case Thing::ThrownPickup:
			case Thing::RedGem:
			case Thing::GreenGem:
			case Thing::BlueGem:
			case Thing::PurpleGem:
			case Thing::RedSquareGem:
			case Thing::GreenSquareGem:
			case Thing::BlueSquareGem:
				TakeGem(C, P, O);
				return Climbs;
			case Thing::IceAmmo:
			case Thing::BouncerAmmo:
			case Thing::SeekerAmmo:
			case Thing::RocketAmmo:
			case Thing::FlameAmmo:
			case Thing::TntAmmo:
			case Thing::PepperAmmo:
			case Thing::ElectroAmmo:
				return TakeShots(C, P, O.Own[5], ShotsInThing) ? AmmoSound : NotTaken;
			case Thing::SilverCoin:
				++P.Coins;
				TellTaken(P, FMessage::Coins, 0, O);
				return CoinSound;
			case Thing::GoldCoin:
				P.Coins += 5;
				TellTaken(P, FMessage::Coins, 5, O);
				return CoinSound;
			case Thing::FastFire:
				FireFaster(P);
				return AmmoSound;
			case Thing::Carrot:
				return TakeCarrot(C, P, false);
			case Thing::FullEnergy:
				return TakeCarrot(C, P, true);
			case Thing::ExtraLife:
				++P.Lives;
				return LifeSound;
			case Thing::Invincibility:
				P.Invincible = 0x41a;
				return Climbs;
			case Thing::FreezeEnemies:
				// Meant for the enemies, but it is the player who freezes.
				P.Frozen = 0xd2;
				return Climbs;
			case Thing::FastFeet:
			case Thing::ExtraTime:
				return Climbs;
			case Thing::FlyCarrot:
				P.Riding = FPlayer::Flies;
				return Climbs;
			case Thing::HoveringPickup:
				P.Riding = FPlayer::RidesAirboard;
				return Climbs;
			case Thing::Stopwatch:
				if (P.ShieldTime != 0 && P.Shield != 0)
				{
					P.ShieldTime += 700;
				}
				return Climbs;
			case Thing::SoftDrink:
			case Thing::SodaPop:
			case Thing::Milk:
				return Eat(C, P, FirstDrinkSound);
			default:
				break;
			}
			const bool bFood = (O.Number >= Thing::Apple && O.Number <= Thing::Strawberry) || (O.Number >= Thing::Lemon && O.Number <= Thing::Cheese);
			return bFood ? Eat(C, P, FirstFoodSound) : NotTaken;
		}
	}

	bool TakeShots(FStepContext& C, FPlayer& P, int32 Weapon, int32 Shots)
	{
		constexpr int32 FlameWeapon = 5;
		constexpr int32 FlamesOfShot = 32;
		const bool bFlame = Weapon == FlameWeapon;
		const int32 Most = C.World.IsVersus() ? (bFlame ? 1600 : 50) : bFlame ? 3168 : 99;
		int32& Ammo = P.Ammo[static_cast<std::size_t>(Weapon)];
		if (Ammo == 0 && !C.World.IsEndless(Weapon) && (P.Shield == 0 || P.Weapon != 0))
		{
			P.Weapon = Weapon;
		}
		if (Ammo >= Most)
		{
			Ammo = Most;
			return false;
		}
		Ammo = std::min(Ammo + Shots * (bFlame ? FlamesOfShot : 1), Most);
		return true;
	}

	void FireFaster(FPlayer& P)
	{
		constexpr int32 Fastest = 6;
		P.FireDelay -= 3;
		if (P.FireDelay < Fastest)
		{
			P.FireDelay = Fastest;
		}
		else
		{
			TellFasterFire(P);
		}
	}

	void PlayFoodSound(FStepContext& C, const FPlayer& P)
	{
		C.PlaySoundAt(P.X, P.Y, OneOfFour(C, FirstFoodSound));
	}

	void TakePickup(FStepContext& C, int32 Index, int32 Player)
	{
		FObject& O = C.Object(Index);
		const int32 Sound = Take(C, C.Player(Player), O);
		if (Sound == NotTaken)
		{
			return;
		}
		O.AnimationStep = 0;
		O.Behaviour = EBehaviour::Vanishing;
		if (Sound == Climbs)
		{
			PlayTakingSound(C, O.X, O.Y);
		}
		else if (Sound != Silent)
		{
			C.PlaySoundAt(O, Sound);
		}
		GivePoints(C, MakerOf(Player), Index);
	}
}
