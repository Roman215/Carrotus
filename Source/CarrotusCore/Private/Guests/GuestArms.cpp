#include "GuestArms.h"

#include "Guests/WeaponPairs.h"
#include "Jazz2/Play/FirstArms.h"
#include "Jazz2/Play/FlyingShots.h"
#include "Jazz2/Play/Players.h"

#include <algorithm>
#include <cstdlib>

namespace Carrotus::Guests
{
	using Jazz2::Pixel;
	using Jazz2::EBehaviour;
	namespace ObjectState = Jazz2::ObjectState;

	namespace
	{
		constexpr int32 Blaster = 0;
		constexpr int32 Seekers = 3;
		constexpr int32 Rockets = 4;
		constexpr int32 Toaster = 5;
		constexpr int32 Tnt = 6;

		/** Each thing taken for fast fire makes the second game's weapons as much faster as one of its own would. */
		int32 FireDelay(const Jazz1::FPlayer& Now)
		{
			constexpr int32 Usual = 0x23;
			constexpr int32 Faster = 3;
			constexpr int32 Fastest = 6;
			constexpr int32 WaitOfFirst = 0x0f;
			return Now.bRapidFire ? std::max(Usual - Faster * (WaitOfFirst + 1 - Now.RapidFireWait), Fastest) : Usual;
		}

		FBox BoxOf(const Jazz2::FObject& O, const Jazz2::FLoadedFrame& Frame)
		{
			const int32 X = O.X / Pixel;
			return {O.Direction < 0 ? X - Frame.Hot.X - Frame.Width : X + Frame.Hot.X, O.Y / Pixel + Frame.Hot.Y, Frame.Width, Frame.Height};
		}

		/** Those that keep to the height they are fired at. */
		bool FliesLevel(const Jazz2::FObject& Shot)
		{
			if (Shot.Behaviour == EBehaviour::Pepper)
			{
				return std::abs(Shot.SpeedX) > std::abs(Shot.SpeedY);
			}
			constexpr std::array Level{EBehaviour::Shot, EBehaviour::Rocket, EBehaviour::Flame, EBehaviour::Electro};
			return Shot.Direction != 0 && std::ranges::find(Level, Shot.Behaviour) != Level.end();
		}

		bool IsShotInFlight(const Jazz2::FObject& O)
		{
			return O.Kind() == Jazz2::ObjectClass::Shot && O.State != ObjectState::Starts && !Jazz2::Flight::IsOver(O);
		}

		bool IsAnyBeside(const Jazz1::IGuestTargets& Targets, const Jazz2::FObject& O)
		{
			constexpr int32 Reach = 0x40;
			for (int32 Index = 0; Index < Targets.Count(); ++Index)
			{
				const std::optional<Jazz1::FPoint> Middle = Targets.MiddleOf(Index);
				if (Middle && std::abs(O.X / Pixel - Middle->X) < Reach && std::abs(O.Y / Pixel - Middle->Y) < Reach)
				{
					return true;
				}
			}
			return false;
		}

		void Strike(const Jazz2::FStepContext& C, const Jazz2::FBlast& Blast, Jazz1::IGuestTargets& Targets)
		{
			for (int32 Index = 0; Index < Targets.Count(); ++Index)
			{
				if (const std::optional<Jazz1::FPoint> Middle = Targets.MiddleOf(Index))
				{
					if (Blast.InSight != 0)
					{
						if (Jazz2::IsInSight(C, C.S.Players[static_cast<std::size_t>(Blast.Maker - Jazz2::ObjectMaker::FirstPlayer)], Middle->X * Pixel, Middle->Y * Pixel, 0, 0))
						{
							Targets.Hurt(Index, Blast.InSight, *Middle, Middle->X * Pixel >= Blast.X);
						}
						continue;
					}
					const int32 Across = Middle->X - Blast.X / Pixel;
					const int32 Down = Middle->Y - Blast.Y / Pixel;
					const int32 Distance = Across * Across + Down * Down;
					if (Distance < Blast.Reach)
					{
						Targets.Hurt(Index, Jazz2::BlastStrength(Distance, Blast.Reach), *Middle, Across >= 0);
					}
				}
			}
		}

		bool IsOf(int32 Whose, int32 Maker)
		{
			const bool bIsNobodys = Maker < Jazz2::ObjectMaker::FirstPlayer || Maker >= Jazz2::ObjectMaker::FirstPlayer + Jazz2::MostPlayers;
			return Whose == AnyMaker || Maker == Whose || (bIsNobodys && Whose == Jazz2::ObjectMaker::FirstPlayer);
		}

		/** A weapon held higher than Jazz's still hits what his would: a shot that would fly over it goes down to it in time to be seen to. */
		void StepShot(Jazz2::FObject& Shot, const Jazz2::FLoadedFrame& Frame, uint8& Below, Jazz1::IGuestTargets& Targets)
		{
			constexpr int32 RowsAStep = 2;
			FBox Box = BoxOf(Shot, Frame);
			Box.Height += Below;
			if (const int32 Hit = Targets.FirstIn(Box); Hit >= 0)
			{
				if (Shot.Frozen == 0 || !Targets.Freeze(Hit, Shot.Frozen))
				{
					Targets.Hurt(Hit, Shot.Damage(), {static_cast<int16>(Shot.X / Pixel), static_cast<int16>(Shot.Y / Pixel)}, Shot.SpeedX > 0);
				}
				Shot.State = ObjectState::Bursts;
				return;
			}
			if (Below == 0 || Shot.Behaviour == EBehaviour::Flame)
			{
				return;
			}
			const int32 Way = (Below / RowsAStep + 1) * Shot.SpeedX / Pixel;
			Box.X += std::min(Way, 0);
			Box.Width += std::abs(Way);
			FBox Level = Box;
			Level.Height -= Below;
			if (Targets.FirstIn(Box) >= 0 && Targets.FirstIn(Level) < 0)
			{
				const int32 Down = std::min<int32>(RowsAStep, Below);
				Shot.Y += Down * Pixel;
				Below = static_cast<uint8>(Below - Down);
			}
		}
	}

	bool FGuestArms::Fires(uint8 Weapon) const
	{
		return bOn && SecondWeaponOf(Weapon) != NoPair;
	}

	std::optional<int32> FGuestArms::WaitToFire(const Jazz1::FPlayer& Now) const
	{
		const int32 Weapon = SecondWeaponOf(Now.Weapon);
		return Weapon == Rockets || Weapon == Seekers || Weapon == Tnt ? std::nullopt : std::optional<int32>(FireDelay(Now));
	}

	void FGuestArms::EnterLevel(std::size_t Room)
	{
		FlamesUsed = 0;
		RowsBelow.assign(Room, 0);
	}

	void FGuestArms::Load(Jazz2::FPlayer& P, const Jazz1::FPlayer& Now) const
	{
		constexpr int32 Always = 100;
		const int32 Weapon = SecondWeaponOf(Now.Weapon);
		const int32 Left = Now.Ammo[Now.Weapon] * AmmoOfShot(Weapon) - (Weapon == Toaster ? FlamesUsed : 0);
		P.Ammo.fill(0);
		P.Ammo[Blaster] = Always;
		P.Weapon = Weapon;
		P.Ammo[static_cast<std::size_t>(Weapon)] = Weapon == Blaster ? Always : std::max(Left, 0);
		P.FireDelay = FireDelay(Now);
	}

	void FGuestArms::Unload(const Jazz2::FPlayer& P, Jazz1::FPlayer& Now)
	{
		const int32 Weapon = SecondWeaponOf(Now.Weapon);
		if (Weapon == Blaster)
		{
			return;
		}
		const int32 Left = P.Ammo[static_cast<std::size_t>(Weapon)];
		const int32 Shots = (Left + AmmoOfShot(Weapon) - 1) / AmmoOfShot(Weapon);
		Now.Ammo[Now.Weapon] = static_cast<uint16>(Shots);
		if (Weapon == Toaster)
		{
			FlamesUsed = Shots * AmmoOfShot(Weapon) - Left;
		}
	}

	void FGuestArms::FindQuarry(const Jazz2::FPlayState& State, const Jazz1::IGuestTargets& Targets, std::vector<Jazz2::FQuarry>& Quarry)
	{
		const auto Objects = std::span(State.Objects).first(static_cast<std::size_t>(State.ObjectEnd));
		if (std::ranges::find(Objects, EBehaviour::Seeker, &Jazz2::FObject::Behaviour) == Objects.end())
		{
			return;
		}
		for (int32 Index = 0; Index < Targets.Count(); ++Index)
		{
			if (const std::optional<Jazz1::FPoint> Middle = Targets.MiddleOf(Index); Middle && Targets.IsFoe(Index))
			{
				Quarry.push_back({Middle->X * Pixel, Middle->Y * Pixel});
			}
		}
	}

	void NoteShots(const Jazz2::FStepContext& C, int32 Whose, int32 YOfJazz, std::span<uint8> RowsBelow)
	{
		constexpr int32 Most = 24;
		for (int32 Index = 1; Index < C.S.ObjectEnd; ++Index)
		{
			const auto Place = static_cast<std::size_t>(Index);
			if (const Jazz2::FObject& O = C.S.Objects[Place]; O.Behaviour != EBehaviour::None && O.State == ObjectState::Starts && IsOf(Whose, O.Maker))
			{
				RowsBelow[Place] = static_cast<uint8>(FliesLevel(O) ? std::clamp(YOfJazz - O.Y / Pixel, 0, Most) : 0);
			}
		}
	}

	void ShootAt(Jazz2::FStepContext& C, Jazz1::IGuestTargets& Targets, int32 Whose, std::span<uint8> RowsBelow)
	{
		for (int32 Index = 1; Index < C.S.ObjectEnd; ++Index)
		{
			Jazz2::FObject& O = C.Object(Index);
			if (O.Behaviour == EBehaviour::None || !IsOf(Whose, O.Maker))
			{
				continue;
			}
			if (IsShotInFlight(O))
			{
				StepShot(O, C.FrameOf(O), RowsBelow[static_cast<std::size_t>(Index)], Targets);
			}
			else if (O.Behaviour == EBehaviour::Tnt && O.State == ObjectState::Walks && (O.Counter & 3) == 0 && IsAnyBeside(Targets, O))
			{
				O.Counter = 0;
				O.State = ObjectState::Bursts;
			}
		}
		for (const Jazz2::FBlast& Blast : C.Out.Blasts)
		{
			if (IsOf(Whose, Blast.Maker))
			{
				Strike(C, Blast, Targets);
			}
		}
	}
}
