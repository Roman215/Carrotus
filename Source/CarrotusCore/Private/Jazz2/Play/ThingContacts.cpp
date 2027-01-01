#include "Jazz2/Play/PlayerContacts.h"
#include "Jazz2/Play/TargetHits.h"

#include <algorithm>
#include <cstdlib>

namespace Carrotus::Jazz2
{
	using namespace TargetState;

	namespace
	{
		constexpr int32 MonitorSound = 0x98;

		void Ride(FTouch& Touch)
		{
			Touch.P.Riding = Touch.Index + 1;
			Touch.O.Own[7] = Touch.P.SinceJump == 0 ? 1 : 0;
			Touch.O.State = Attacks;
			Touch.O.Own[2] = Touch.Maker();
			Touch.O.Own[6] = 0;
		}
	}

	void TouchCrate(FTouch& Touch)
	{
		if (!Touch.IsBlow())
		{
			return;
		}
		Thaw(Touch);
		Touch.O.State = Opens;
		Touch.Sound = BreakingSound;
		HopOff(Touch.P, 4 * Pixel);
		Break(Touch);
		BounceSafely(Touch, AfterStomp);
	}

	void TouchAmmoBox(FTouch& Touch)
	{
		if (!Touch.IsBlow())
		{
			return;
		}
		Thaw(Touch);
		Touch.O.State = Opens;
		Touch.O.Traits = ObjectTrait::Untouched;
		Touch.Sound = BreakingSound;
		Break(Touch);
		BounceSafely(Touch, AfterStomp);
	}

	void TouchSpring(FTouch& Touch)
	{
		constexpr int32 LeastReach = 16;
		FObject& O = Touch.O;
		FPlayer& P = Touch.P;
		const bool bRests = O.Own[3] <= O.Own[4];
		const int32 Reach = std::max(std::abs(P.SpeedX / Pixel) + 6, LeastReach);
		if (O.Frozen != 0 || !bRests || std::abs((O.X - P.X) / Pixel) >= Reach)
		{
			return;
		}
		O.State = Springs;
		O.Own[1] = Touch.Maker();
		if (Shows(Touch.C, P, Pose::Lands))
		{
			P.AnimationHolds = 0;
		}
	}

	void TouchMorph(FTouch& Touch)
	{
		if (!Touch.IsBlow())
		{
			return;
		}
		Thaw(Touch);
		ChangeCharacter(Touch.P, IsJazz(Touch.P.Character) ? Character::Spaz : Character::Jazz);
		Touch.O.State = ObjectState::Defeated;
		HopOff(Touch.P, 4 * Pixel);
		Break(Touch);
		BounceSafely(Touch, AfterStomp);
	}

	void TouchShield(FTouch& Touch)
	{
		if (!Touch.IsBlow())
		{
			return;
		}
		FPlayer& P = Touch.P;
		P.ShieldTime = Touch.C.World.IsVersus() ? 0x41a : 0x834;
		P.Shield = Touch.O.Number - Thing::FireShield + 1;
		P.Weapon = 0;
		Touch.C.PlaySoundAt(P.X, P.Y, BreakingSound);
		Touch.Sound = MonitorSound;
		Touch.O.Health = 0;
		Touch.O.State = ObjectState::Defeated;
		Touch.bBreaks = true;
	}

	void TouchSaveSign(FTouch& Touch)
	{
		if (Touch.O.State == ObjectState::Walks || (Touch.C.World.Mode == EGameMode::Cooperative && Touch.O.State == Ends))
		{
			Touch.O.State = Opens;
			Touch.O.Own[1] = Touch.Maker();
			GivePoints(Touch.C, Touch.Maker(), Touch.Index);
		}
	}

	void TouchCheshire(FTouch& Touch)
	{
		constexpr int32 CarriesAnimation = 2;
		if (Touch.O.Own[6] != 0)
		{
			Ride(Touch);
			Touch.O.Animation = Touch.C.AnimationOf(AnimationSet::Cheshire2, CarriesAnimation);
			Touch.O.Counter = 0;
		}
	}

	void TouchCopter(FTouch& Touch)
	{
		const FPlayer& P = Touch.P;
		if (Touch.O.Own[6] != 0 && P.Riding >= 0 && (P.Character == Character::Spaz || IsJazz(P.Character)))
		{
			Ride(Touch);
		}
	}

	void TouchRock(FTouch& Touch)
	{
		constexpr int64 Harmless = 2 * Pixel;
		const FObject& O = Touch.O;
		if (O.State == ObjectState::Flies && std::abs(static_cast<int64>(O.SpeedX)) + std::abs(static_cast<int64>(O.SpeedY)) > Harmless)
		{
			Hurt(Touch);
		}
	}

	void TouchWeaponPower(FTouch& Touch)
	{
		if (!Touch.IsBlow())
		{
			return;
		}
		Thaw(Touch);
		FPlayer& P = Touch.P;
		const bool bFlame = Touch.O.Number == Thing::FlamePower;
		const int32 Most = Touch.C.World.IsVersus() ? (bFlame ? 1600 : 50) : bFlame ? 3168 : 99;
		const auto Weapon = static_cast<std::size_t>(Touch.O.Own[5]);
		P.Ammo[Weapon] = std::min(P.Ammo[Weapon] + (bFlame ? 800 : 25), Most);
		if (P.PowerUp[Weapon] == 0)
		{
			P.PowerUp[Weapon] = 1;
			P.Weapon = Touch.O.Own[5];
			TellPowerUp(P);
		}
		Touch.O.State = ObjectState::Defeated;
		Touch.Sound = BreakingSound;
		Break(Touch);
		BounceSafely(Touch, AfterStomp);
	}

	void TouchSwayingPiece(FTouch& Touch)
	{
		constexpr int32 DizzySound = 0x3e;
		constexpr int32 DizzyFor = 0x100;
		FPlayer& P = Touch.P;
		if (P.SinceReversed < P.ReversedTime - DizzyFor / 2)
		{
			Touch.Sound = DizzySound;
		}
		P.ReversedTime = P.SinceReversed + DizzyFor;
	}
}
