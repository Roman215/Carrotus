#include "Jazz2/Play/FirstArms.h"

#include "Jazz2/Play/Explosives.h"
#include "Jazz2/Play/FirstJazz.h"
#include "Jazz2/Play/FlyingShots.h"
#include "Jazz2/Play/Players.h"

#include <algorithm>
#include <cstdlib>

namespace Carrotus::Jazz2
{
	using namespace Flight;

	namespace
	{
		constexpr int32 NoWeapon = -1;
		constexpr int32 Toaster = 1;
		constexpr int32 Tnt = 4;
		/** By this game's numbers, those of the first one's in the order they have there: ice, seekers, pepper and electricity it does not know. */
		constexpr std::array<int32, WeaponCount> StandsIn{0, 3, NoWeapon, NoWeapon, 2, Toaster, Tnt, NoWeapon, NoWeapon};

		int32 FirstWeaponOf(const FPlayer& P)
		{
			return StandsIn[static_cast<std::size_t>(P.Weapon)];
		}

		int32& Bounces(FObject& Shot)
		{
			return Shot.Own[2];
		}
		int32& WeaponOf(FObject& Shot)
		{
			return Shot.Own[3];
		}

		/** The first game's shots end where who fired them does not see them any more, or a little above. */
		bool IsOutOfSight(const FStepContext& C, const FObject& Shot)
		{
			constexpr int32 RowsAbove = 0x20;
			return !IsInSight(C, C.S.Players[static_cast<std::size_t>(Shot.Maker - ObjectMaker::FirstPlayer)], Shot.X, Shot.Y, C.FrameOf(Shot).Width / 2, RowsAbove);
		}

		/** The end that goes first. */
		FSpot FrontOf(const FStepContext& C, const FObject& Shot)
		{
			const FLoadedFrame& Frame = C.FrameOf(Shot);
			const bool bUpright = std::abs(Shot.SpeedY) > std::abs(Shot.SpeedX);
			const int32 Side = Frame.Width / 2 - 1;
			const int32 End = Frame.Height / 2 - 1;
			return {static_cast<int16>(bUpright ? 0 : Shot.SpeedX < 0 ? -Side : Side), static_cast<int16>(!bUpright ? 0 : Shot.SpeedY < 0 ? -End : End)};
		}

		void FlyOn(FStepContext& C, FObject& Shot)
		{
			const FSpot Front = FrontOf(C, Shot);
			const int32 Met = C.TestPoint(Shot.X + Front.X * Pixel, Shot.Y + Front.Y * Pixel);
			if (Met == FStepContext::OutsideLevel)
			{
				Shot.State = ObjectState::Defeated;
				return;
			}
			if (Met == 1)
			{
				if ((Shot.ShotTraits() & ShotTrait::Burns) != 0 || !Ricochets(C, Shot))
				{
					C.PlaySoundAt(Shot, C.World.FirstJazz->Weapons[static_cast<std::size_t>(WeaponOf(Shot))].WallSound);
					Shot.State = ObjectState::Bursts;
					return;
				}
				Ricochet(C, Shot);
			}
			++Shot.SinceRebound();
			// At home shots go along with the view, so that nobody runs past their own.
			Shot.X += Shot.SpeedX + (Shot.Rebounds() == 0 ? C.Player(Shot.Maker - ObjectMaker::FirstPlayer).SpeedX : 0);
			Shot.Y += Shot.SpeedY;
		}

		void Bounce(FStepContext& C, FObject& Shot)
		{
			constexpr int32 MostBounces = 0x10;
			const FLoadedFrame& Frame = C.FrameOf(Shot);
			const FBounce Met = MeetWalls(C, Shot, Frame.Width / 2 * Pixel, Frame.Height / 2 * Pixel);
			if (Met.bUpright)
			{
				++Bounces(Shot);
				Shot.SpeedY = -Shot.SpeedY;
			}
			if (Met.bAcross)
			{
				++Bounces(Shot);
				Shot.SpeedX = -Shot.SpeedX;
			}
			if (Met.bUpright || Met.bAcross)
			{
				C.PlaySoundAt(Shot, C.World.FirstJazz->Weapons[static_cast<std::size_t>(WeaponOf(Shot))].WallSound);
			}
			if (Bounces(Shot) > MostBounces)
			{
				Shot.State = ObjectState::Bursts;
				return;
			}
			Shot.X += Shot.SpeedX;
			Shot.Y += Shot.SpeedY;
			if ((C.S.Steps & 1) != 0)
			{
				Shot.SpeedY += Pixel;
			}
		}

		/** Goes by as fast as at home. */
		void ShowBurst(FStepContext& C, int32 Index)
		{
			constexpr int32 StepsAPicture = 2;
			FObject& O = C.Object(Index);
			if (O.Class != ObjectClass::Vanishing)
			{
				const FSpot Front = FrontOf(C, O);
				O.X += Front.X * Pixel;
				O.Y += Front.Y * Pixel;
				O.Class = ObjectClass::Vanishing;
				O.Animation = O.LastAnimation;
				O.LightType = 0;
				O.Counter = 0;
				O.Direction = 1;
			}
			O.AnimationStep = static_cast<int8>(O.Counter++ / StepsAPicture);
			if (O.AnimationStep >= C.FrameCount(O.Animation))
			{
				DeleteObject(C, Index);
				return;
			}
			C.ShowStep(O);
			C.Show(Index);
		}

		/** Places are the first game's, from the corner of who is there. */
		void AddBlast(FStepContext& C, int32 X, int32 Y, FSpot At)
		{
			constexpr FSpot Corner{-16, -12};
			const int32 Index = AddObject(C, X + (Corner.X + At.X) * Pixel, Y + (Corner.Y + At.Y) * Pixel, Thing::Bare, 0);
			if (Index <= 0)
			{
				return;
			}
			FObject& O = C.Object(Index);
			O.Behaviour = EBehaviour::FirstShot;
			O.Class = ObjectClass::Vanishing;
			O.State = ObjectState::Bursts;
			O.Direction = 1;
			O.Animation = C.AnimationOf(Character::FirstJazz, FFirstJazz::Blast);
		}

		/** What this game's TNT goes off beside or its seekers fly after, and what gives way to such things. */
		bool IsForTnt(const FObject& O)
		{
			return (O.Kind() == ObjectClass::Enemy || O.Kind() == ObjectClass::Target) && (O.Class & (ObjectClass::SetsOffTnt | ObjectClass::Sought)) != 0 &&
				(O.Traits & ObjectTrait::Blastproof) == 0 && (O.Traits & ObjectTrait::HitsMask) != ObjectTrait::Untouched;
		}

		/** At home TNT is not laid anywhere: it strikes all there is in sight, wherever that is. */
		void BlowUpAll(FStepContext& C, int32 Index, int32 Strength)
		{
			constexpr std::array<FSpot, 6> Places{{{0, -30}, {-24, -10}, {24, -10}, {-24, 10}, {24, 10}, {0, 30}}};
			constexpr int32 ShakesFor = 10;
			FPlayer& P = C.Player(Index);
			P.Shaking = ShakesFor;
			LetBlastBeFelt(C, P.X, P.Y, Blast::TntReach);
			for (int32 Each = 0; Each < MostPlayers; ++Each)
			{
				if (const FPlayer& Other = C.Player(Each); BlastHurts(C, Index, Each) && IsInSight(C, P, Other.X, Other.Y, 0, 0))
				{
					HurtPlayer(C, Each, MakerOf(Index));
				}
			}
			for (int32 Each = 1, End = C.S.ObjectEnd; Each < End; ++Each)
			{
				const FObject& O = C.Object(Each);
				if (O.Behaviour != EBehaviour::None && IsForTnt(O) && IsInSight(C, P, O.X, O.Y, 0, 0))
				{
					AddBlast(C, O.X, O.Y, {});
					HitObject(C, Each, {.Maker = MakerOf(Index), .Strength = Strength, .bTnt = true});
				}
			}
			C.Out.Blasts.push_back({.X = P.X, .Y = P.Y, .Maker = MakerOf(Index), .InSight = Strength});
			AddBlastLight(C, P.X, P.Y);
			for (const FSpot& Place : Places)
			{
				AddBlast(C, P.X, P.Y, Place);
			}
		}

		/** Towards the end of the weapon, as far as there is room. */
		void GoToEnd(FStepContext& C, int32& X, int32& Y, int32 WayX, int32 WayY, int32 Pixels)
		{
			constexpr int32 AtOnce = 4;
			for (; Pixels >= AtOnce && C.TestPoint(X + WayX * AtOnce * Pixel, Y + WayY * AtOnce * Pixel) != 1; Pixels -= AtOnce)
			{
				X += WayX * AtOnce * Pixel;
				Y += WayY * AtOnce * Pixel;
			}
		}
	}

	bool IsInSight(const FStepContext& C, const FPlayer& P, int32 X, int32 Y, int32 Side, int32 End)
	{
		const int32 Across = (X - P.CameraX) / Pixel;
		const int32 Down = (Y - P.CameraY) / Pixel;
		return Across + Side >= 0 && Across - Side < C.World.ViewWidth && Down + End >= 0 && Down - End < C.World.ViewHeight + C.World.ViewBelow;
	}

	bool FiresFirstWeapon(const FPlayWorld& World, const FPlayer& P)
	{
		const bool bShield = P.Weapon == 0 && P.ShieldTime > 0;
		return World.Arms == EPlayStyle::FirstGame && World.FirstJazz != nullptr && !bShield && FirstWeaponOf(P) != NoWeapon;
	}

	std::optional<int32> WaitToFire(const FPlayWorld& World, const FPlayer& P)
	{
		/** Each thing taken makes this game's weapons and the first one's so much faster. */
		constexpr int32 UsualDelay = 0x23;
		constexpr int32 LessDelay = 3;
		constexpr int32 WaitAtFirst = 0x0f;
		constexpr int32 LeastWait = 6;
		const int32 Taken = (UsualDelay - P.FireDelay + LessDelay - 1) / LessDelay;
		const std::optional<int32> Found = Taken > 0 ? std::optional(std::max(WaitAtFirst + 1 - Taken, LeastWait)) : std::nullopt;
		const std::optional<int32> Chosen = FirstWeaponOf(P) != Tnt ? WaitOf(World.AutoFire) : std::nullopt;
		return Found && Chosen ? std::min(*Found, *Chosen) : Found ? Found : Chosen;
	}

	int32 AmmoOfFirstShot(const FPlayer& P)
	{
		/** This game counts single flames, and shows one for so many. */
		constexpr int32 Flames = 32;
		return FirstWeaponOf(P) == Toaster ? Flames : 1;
	}

	void FireFirstWeapon(FStepContext& C, int32 Index, int32 X, int32 Y)
	{
		/** A ball thrown upwards gets about as far as the view does. */
		constexpr int32 ThrownUp = 14;
		constexpr int32 Usual = 1;
		constexpr int32 OfTnt = 2;
		const FPlayer& P = C.Player(Index);
		const int32 Weapon = FirstWeaponOf(P);
		const bool bPowered = P.PowerUp[static_cast<std::size_t>(P.Weapon)] != 0;
		if (Weapon == Tnt)
		{
			BlowUpAll(C, Index, OfTnt + (bPowered ? 1 : 0));
			return;
		}
		const FFirstWeapon& Fired = C.World.FirstJazz->Weapons[static_cast<std::size_t>(Weapon)];
		const FLoadedFrame& Frame = C.Frame(P.Frame);
		const bool bUp = P.Aim == AimsUp;
		if (bUp)
		{
			GoToEnd(C, X, Y, 0, -1, (Y - P.Y) / Pixel + Frame.Gun.Y - Frame.Hot.Y);
		}
		else
		{
			GoToEnd(C, X, Y, P.Direction, 0, Frame.Hot.X - Frame.Gun.X);
		}
		for (const FFirstWeapon::FShot& Each : Fired.Shots)
		{
			const int32 Number = AddObject(C, X, Y, Thing::Bare, MakerOf(Index));
			if (Number <= 0)
			{
				continue;
			}
			FObject& Shot = C.Object(Number);
			Shot.Behaviour = EBehaviour::FirstShot;
			Shot.Class = ObjectClass::Shot;
			Shot.LightType = 2;
			Shot.Animation = C.AnimationOf(Character::FirstJazz, FFirstJazz::Shots + Weapon * 2 + (bUp ? 1 : 0));
			Shot.LastAnimation = C.AnimationOf(Character::FirstJazz, FFirstJazz::Burst);
			Shot.Damage() = Usual + (bPowered ? 1 : 0);
			Shot.ShotTraits() = (Weapon == Toaster ? ShotTrait::Burns : 0) | (bPowered ? ShotTrait::Powered : 0);
			Shot.Own[5] = P.Weapon + 1;
			WeaponOf(Shot) = Weapon;
			C.ShowStep(Shot);
			if (bUp)
			{
				Shot.SpeedX = Fired.bBounces ? 0 : Each.Down * Pixel;
				Shot.SpeedY = -(Fired.bBounces ? ThrownUp : Each.Ahead) * Pixel;
			}
			else
			{
				Shot.Direction = P.Direction;
				Shot.SpeedX = P.Direction * Each.Ahead * Pixel;
				Shot.SpeedY = Each.Down * Pixel;
			}
			if (Fired.bBounces)
			{
				constexpr int32 Column = 4 * Pixel;
				Shot.SpeedX += P.SpeedX / Column * Column;
				Bounces(Shot) = 1;
				continue;
			}
			const FLoadedFrame& Looks = C.FrameOf(Shot);
			(bUp ? Shot.Y : Shot.X) += (bUp ? -Looks.Height : P.Direction * Looks.Width) / 2 * Pixel;
		}
		C.PlaySoundAt(X, Y, Fired.Sound);
	}

	void StepFirstShot(FStepContext& C, int32 Index)
	{
		FObject& Shot = C.Object(Index);
		if (Shot.State == ObjectState::Bursts)
		{
			ShowBurst(C, Index);
			return;
		}
		if (Shot.State == ObjectState::Starts)
		{
			Shot.State = ObjectState::Flies;
		}
		else if (IsOver(Shot) || IsOutOfSight(C, Shot))
		{
			DeleteObject(C, Index);
			return;
		}
		C.ShowStep(Shot);
		C.Show(Index);
		if (Bounces(Shot) != 0)
		{
			Bounce(C, Shot);
		}
		else
		{
			FlyOn(C, Shot);
		}
	}
}
