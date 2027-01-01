#include "AnnexGifts.h"

#include "Guests/WeaponPairs.h"
#include "Jazz1/Play/Contacts.h"
#include "Jazz1/Play/Places.h"
#include "Jazz2/Play/StepContext.h"

#include <algorithm>

namespace Carrotus::Guests
{
	using Jazz2::FPlayer;
	using Jazz2::Pixel;

	namespace
	{
		constexpr int32 MostHearts = 5;
		constexpr int32 HealthOfHeart = 8;
		constexpr int32 UsualFireDelay = 0x23;
		constexpr int32 Blaster = 0;

		int32 HeartsMissing(const Jazz1::FPlayer& Now) { return (Now.FullHealth - Now.Health + HealthOfHeart - 1) / HealthOfHeart; }

		/** The first game's weapon that one of the second's stands for. Ice, seekers, pepper and electricity are only for who fires them; the others get what comes nearest. */
		std::size_t FirstWeaponFor(const Jazz1::FPlayContext& C, int32 Weapon)
		{
			constexpr std::array<uint8, Jazz2::WeaponCount> Nearest{0, 3, 3, 2, 2, 1, 5, 1, 2, 0};
			for (uint8 First = 0; First < Jazz1::WeaponCount; ++First)
			{
				if (SecondWeaponOf(First) == Weapon && (First < Jazz1::FirstLentWeapon || (C.Guest != nullptr && C.Guest->Fires(First))))
				{
					return First;
				}
			}
			return Nearest[static_cast<std::size_t>(Weapon)];
		}

		void GiveAmmo(Jazz1::FPlayContext& C, const FPlayer& Before, const FPlayer& Is)
		{
			Jazz1::FPlayer& Now = C.S.Player;
			for (int32 Weapon = Blaster + 1; Weapon < Jazz2::WeaponCount; ++Weapon)
			{
				const auto Place = static_cast<std::size_t>(Weapon);
				const int32 More = Is.Ammo[Place] - Before.Ammo[Place];
				if (More <= 0)
				{
					continue;
				}
				const std::size_t First = FirstWeaponFor(C, Weapon);
				const bool bHadNone = Now.Weapon == 0 && Is.Weapon == Weapon;
				Now.Ammo[First] = static_cast<uint16>(Now.Ammo[First] + (More + AmmoOfShot(Weapon) - 1) / AmmoOfShot(Weapon));
				Now.Weapon = bHadNone ? static_cast<uint8>(First) : Now.Weapon;
			}
		}

		void GiveSafety(Jazz1::FPlayer& Now, FPlayer& Is)
		{
			constexpr int16 ShieldOfFirst = 4;
			// Below 0 it is only the moment after a stomp or a kick.
			const int32 Safe = std::max({Is.Invincible, -Is.Invincible, Is.SugarRush});
			Now.SafeTime = static_cast<int16>(std::max<int32>(Now.SafeTime, Safe > 1 ? Safe : 0));
			if (Is.Shield != 0)
			{
				Now.ShieldHits = ShieldOfFirst;
				Is.Shield = 0;
				Is.ShieldTime = 0;
			}
		}

		void GiveRide(Jazz1::FPlayContext& C, const FPlayer& Before, FPlayer& Is)
		{
			if (Is.Riding == Before.Riding)
			{
				return;
			}
			if (Is.Riding == FPlayer::Flies || Is.Riding == FPlayer::RidesAirboard)
			{
				// Who flies without anything does it on a board there.
				Is.Riding = FPlayer::RidesAirboard;
				Jazz1::TakeBoard(C.S.Player);
			}
			else if (Before.Riding == FPlayer::RidesAirboard)
			{
				Jazz1::LoseBoard(C);
			}
		}

		/** A sign counts for all, as in the first game. */
		void GivePlace(Jazz1::FPlayContext& C, const FPlayer& Is)
		{
			constexpr int32 AsideOfPlayer = 16;
			constexpr int32 AbovePlayer = 10;
			constexpr int32 LeftOfPlayer = 0x92;
			const Jazz1::FPoint Place{static_cast<int16>(Is.HomeX / Pixel - AsideOfPlayer), static_cast<int16>(Is.HomeY / Pixel - AbovePlayer)};
			const Jazz1::FPoint View{static_cast<int16>(std::max(Place.X - LeftOfPlayer, 0)), static_cast<int16>(std::max(Place.Y - Jazz1::ViewAbovePlayer, 0))};
			for (int32 Index = 0; Index < C.S.PlayerCount; ++Index)
			{
				C.S.Of(Index).Player.Checkpoint = Place;
				C.S.Of(Index).Player.CheckpointCamera = View;
			}
		}
	}

	void Equip(FPlayer& Visitor, const Jazz1::FPlayer& Now)
	{
		Visitor.Health = std::clamp(MostHearts - HeartsMissing(Now), 1, MostHearts);
		Visitor.Lives = std::max<int32>(Now.Lives, 1);
		Visitor.Score = 0;
		Visitor.Shield = 0;
		Visitor.ShieldTime = 0;
		Visitor.FireDelay = UsualFireDelay;
		Visitor.Invincible = Now.SafeTime != 0 ? -1 : 0;
		Visitor.Weapon = std::max(SecondWeaponOf(Now.Weapon), Blaster);
		for (uint8 First = 1; First < Jazz1::WeaponCount; ++First)
		{
			if (const int32 Weapon = SecondWeaponOf(First); Weapon != NoPair)
			{
				Visitor.Ammo[static_cast<std::size_t>(Weapon)] = Now.Ammo[First] * AmmoOfShot(Weapon);
			}
		}
	}

	void GiveWhatWasTaken(Jazz1::FPlayContext& C, const FPlayer& Before, FPlayer& Is)
	{
		Jazz1::FPlayer& Now = C.S.Player;
		Now.Score += static_cast<uint32>(std::max(Is.Score - Before.Score, 0));
		Now.Lives = static_cast<int16>(Now.Lives + std::max(Is.Lives - Before.Lives, 0));
		if (Is.Health > Before.Health)
		{
			Now.Health = static_cast<int16>(std::min<int32>(Now.Health + (Is.Health - Before.Health) * HealthOfHeart, Now.FullHealth));
		}
		GiveAmmo(C, Before, Is);
		for (int32 Delay = Is.FireDelay; Delay < Before.FireDelay; Delay += 3)
		{
			Jazz1::FireFaster(Now);
		}
		GiveSafety(Now, Is);
		GiveRide(C, Before, Is);
		if (Is.HomeX != Before.HomeX || Is.HomeY != Before.HomeY)
		{
			GivePlace(C, Is);
		}
	}
}
