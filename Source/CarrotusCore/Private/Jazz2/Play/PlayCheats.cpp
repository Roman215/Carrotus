#include "Jazz2/Play/Objects.h"
#include "Jazz2/Play/Players.h"

#include <algorithm>

namespace Carrotus::Jazz2
{
	namespace
	{
		constexpr int32 FullLoad = 99;
		/** The original means this for the weapon after, whose number it sets twice. */
		constexpr int32 FifthLoad = 0xc60;
		constexpr std::size_t Fifth = 5;
		constexpr std::size_t LoadedWeapons = 9;
		constexpr int32 SafeFor = 21'000;

		void LoadWeapons(FPlayer& P, bool bPoweredUp)
		{
			std::fill_n(P.Ammo.begin(), LoadedWeapons, FullLoad);
			P.Ammo[Fifth] = FifthLoad;
			if (bPoweredUp)
			{
				std::fill_n(P.PowerUp.begin(), LoadedWeapons, uint8{1});
			}
		}

		void TakeNextShield(FStepContext& C, FPlayer& P)
		{
			constexpr int32 ShieldCount = 5;
			constexpr int32 ShieldTime = 2800;
			constexpr int32 LostSound = 0x9b;
			constexpr int32 FoundSound = 0x98;
			P.Shield = (P.Shield + 1) % ShieldCount;
			P.ShieldTime = P.Shield == 0 ? -1000 : ShieldTime;
			C.PlaySoundAt(P.X, P.Y, P.Shield == 0 ? LostSound : FoundSound);
		}

		/** Flying by itself, then on an airboard, then on foot again. */
		void TakeNextRide(FPlayer& P)
		{
			if (++P.Riding > 1)
			{
				P.Riding = FPlayer::RidesAirboard;
				P.CopterTime = 0;
			}
		}

		void BecomeNext(FPlayer& P)
		{
			switch (P.Character)
			{
			case Character::Jazz:
			case Character::FirstJazz:
				ChangeCharacter(P, Character::Spaz);
				break;
			case Character::Spaz:
				ChangeCharacter(P, Character::Lori);
				break;
			case Character::Lori:
				ChangeCharacter(P, Character::Bird);
				break;
			case Character::Bird:
				ChangeCharacter(P, Character::Frog);
				break;
			default:
				ChangeCharacter(P, Character::Jazz);
				break;
			}
		}

		void TurnSugarRush(FStepContext& C, FPlayer& P)
		{
			constexpr int32 RushTime = 1400;
			constexpr int32 RushSound = 0x198;
			if (P.SugarRush == 0)
			{
				P.SugarRush = RushTime;
				C.Out.Music = EMusicOrder::Stops;
				C.PlaySoundEverywhere(RushSound);
			}
			else
			{
				P.SugarRush = 0;
				C.Out.Music = EMusicOrder::Resumes;
			}
		}

		/** It comes to the first player, whoever it belongs to. */
		void CallBird(FStepContext& C, int32 Index)
		{
			FPlayer& P = C.Player(Index);
			if (P.bHasBird)
			{
				P.bHasBird = false;
				return;
			}
			FPlayer& First = C.Player(0);
			if (const int32 Bird = AddObject(C, First.X, First.Y, Thing::BirdCompanion, MakerOf(Index)); Bird > 0)
			{
				C.Object(Bird).Own[2] = MakerOf(Index);
				First.bHasBird = true;
			}
		}

		void CheatFor(FStepContext& C, int32 Index, ECheat Which)
		{
			FPlayer& P = C.Player(Index);
			switch (Which)
			{
			case ECheat::Everything:
			case ECheat::AllWeapons:
				LoadWeapons(P, false);
				break;
			case ECheat::EverythingSafely:
				P.Invincible = P.Invincible < 1 ? SafeFor : 0;
				LoadWeapons(P, true);
				break;
			case ECheat::Die:
			case ECheat::DieToo:
				P.Health = 0;
				--P.Lives;
				break;
			case ECheat::Safe:
				if (P.Invincible < 1)
				{
					P.Blinking = 0;
				}
				P.Invincible = P.Invincible < 1 ? SafeFor : 0;
				break;
			case ECheat::Fly:
				TakeNextRide(P);
				break;
			case ECheat::FullLight:
				P.bInFullLight = !P.bInFullLight;
				break;
			case ECheat::Riches:
				P.Coins += 10;
				for (int32& Gems : P.Gems)
				{
					Gems += 10;
				}
				break;
			case ECheat::FireFaster:
				--P.FireDelay;
				break;
			case ECheat::SugarRush:
				TurnSugarRush(C, P);
				break;
			case ECheat::Bird:
				CallBird(C, Index);
				break;
			case ECheat::Gems:
				P.Coins += 25;
				break;
			default:
				break;
			}
		}
	}

	void ChooseWeapon(FStepContext& C, int32 Weapon)
	{
		constexpr int32 ChangeSound = 0x71;
		FPlayer& P = C.Player(0);
		if (Weapon == 0 || HasShots(C, P, Weapon))
		{
			P.Weapon = Weapon;
		}
		C.PlaySoundAt(P.X, P.Y, ChangeSound);
	}

	void Cheat(FStepContext& C, ECheat Which)
	{
		for (int32 Index = 0; Index < MostPlayers; ++Index)
		{
			if (C.Player(Index).bPlays)
			{
				CheatFor(C, Index, Which);
			}
		}
		switch (Which)
		{
		case ECheat::NextShield:
			TakeNextShield(C, C.Player(0));
			break;
		case ECheat::NextCharacter:
			BecomeNext(C.Player(0));
			break;
		case ECheat::PassWalls:
			C.S.bPassesWalls = !C.S.bPassesWalls;
			break;
		case ECheat::NextLevel:
		case ECheat::NextLevelToo:
			C.S.Exit = ELevelExit::Done;
			C.S.Destination = EDestination::Next;
			break;
		case ECheat::EndGame:
			C.S.Exit = ELevelExit::GameEnds;
			break;
		default:
			break;
		}
	}
}
