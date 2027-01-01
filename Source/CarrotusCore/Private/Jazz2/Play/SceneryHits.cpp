#include "Jazz2/Play/Players.h"
#include "Jazz2/Play/TargetHits.h"

#include <algorithm>
#include <cstdlib>

namespace Carrotus::Jazz2
{
	using namespace TargetState;

	namespace
	{
		bool IsTntOrBeam(const FObjectHit& Hit)
		{
			return Hit.By.bTnt || Hit.Shot.Number == Thing::LaserBeam;
		}

		/** A blow against scenery; what is left of it stands. */
		EAfterHit WearScenery(FObjectHit& Hit, int32 Strength)
		{
			FObject& O = Hit.O;
			O.Health = static_cast<int8>(O.Health - Strength);
			O.State = O.Health > 0 ? IsHit : ObjectState::Defeated;
			if (O.Health <= 0)
			{
				GivePoints(Hit.C, Hit.By.Maker, Hit.Index);
			}
			Hit.Shot.State = ObjectState::Bursts;
			return EAfterHit::Ends;
		}
	}

	/** Barrels only give way to beams and explosives. */
	void HitBarrel(FObjectHit& Hit)
	{
		if (!Hit.IsWithout(ShotTrait::Beam) || Hit.By.bTnt)
		{
			if (Hit.O.Frozen == 0)
			{
				Hit.O.State = Opens;
			}
			else
			{
				AddIceShards(Hit.C, Hit.Index, EShards::Many);
				DeleteObject(Hit.C, Hit.Index);
			}
			GivePoints(Hit.C, Hit.By.Maker, Hit.Index);
			Hit.C.PlaySoundAt(Hit.O, BreakingSound);
			return;
		}
		ThrowBackOrBurst(Hit);
	}

	EAfterHit HitTnt(FObjectHit& Hit)
	{
		if (Hit.O.State == ObjectState::Bursts)
		{
			return EAfterHit::Rewards;
		}
		Hit.O.Counter = 0;
		Hit.O.State = ObjectState::Bursts;
		return EAfterHit::EndsShot;
	}

	void HitSuperRedGem(FObjectHit& Hit)
	{
		if (Hit.O.State != Ends)
		{
			Hit.Reward = EReward::Points;
			Hit.O.State = Opens;
			Hit.O.Traits = ObjectTrait::Untouched;
		}
	}

	EAfterHit HitCage(FObjectHit& Hit)
	{
		constexpr int32 Nobody = -1;
		FObject& O = Hit.O;
		if (Hit.Player == nullptr)
		{
			return EAfterHit::Rewards;
		}
		if (!Hit.Player->bHasBird)
		{
			if (O.State != ObjectState::Walks)
			{
				return EAfterHit::Rewards;
			}
			GivePoints(Hit.C, Hit.By.Maker, Hit.Index);
			O.Traits = ObjectTrait::Untouched;
			O.State = Opens;
			O.Own[2] = Hit.By.Maker;
			Hit.Player->bHasBird = true;
			return EAfterHit::EndsShot;
		}
		if (O.Own[2] == Nobody)
		{
			O.State = ObjectState::Walks;
			return EAfterHit::Ends;
		}
		return EAfterHit::Rewards;
	}

	void HitRock(FObjectHit& Hit)
	{
		constexpr int32 Push = 0x1000;
		FObject& O = Hit.O;
		if (Hit.Shot.Damage() == 0)
		{
			return;
		}
		if (O.State == Ends)
		{
			O.State = ObjectState::Flies;
		}
		O.SpeedX += Hit.Shot.SpeedX * Hit.Shot.Damage() / 8;
		O.AccelerationX = O.SpeedX < 0 ? -Push : Push;
	}

	/** Some scenery gives way to one weapon only. */
	EAfterHit HitShotScenery(FObjectHit& Hit)
	{
		constexpr int32 SpeedScenery = 1;
		const FObject& O = Hit.O;
		if (O.State == Ends)
		{
			return EAfterHit::Ends;
		}
		const int32 Weapon = Hit.C.EventParameter(TileOf(O.HomeX), TileOf(O.HomeY), 0x0f, 4);
		const bool bAnyShot = Weapon == 0 && O.Animation != Hit.C.AnimationOf(AnimationSet::Scenery, SpeedScenery);
		if (bAnyShot || IsTntOrBeam(Hit) || (Hit.IsShot() && Weapon == Hit.Shot.Own[5]))
		{
			return WearScenery(Hit, Hit.Strength);
		}
		Hit.Shot.State = ObjectState::Bursts;
		return EAfterHit::Ends;
	}

	EAfterHit HitBombScenery(FObjectHit& Hit)
	{
		if (Hit.O.State == Ends)
		{
			return EAfterHit::Ends;
		}
		if (IsTntOrBeam(Hit) || Hit.Shot.Number == Thing::Bomb)
		{
			return WearScenery(Hit, 1);
		}
		Hit.Shot.State = ObjectState::Bursts;
		return EAfterHit::Ends;
	}

	EAfterHit HitCollapsingScenery(FObjectHit& Hit)
	{
		if (IsTntOrBeam(Hit) || Hit.Shot.Number == Thing::Bomb)
		{
			if (Hit.O.State == ObjectState::Walks && Hit.O.Counter == 0)
			{
				Hit.O.Counter = 1;
			}
			Hit.Shot.State = ObjectState::Bursts;
		}
		return EAfterHit::Ends;
	}

	void HitStompScenery(FObjectHit& Hit)
	{
		if ((IsTntOrBeam(Hit) || Hit.Shot.Number == Thing::Bomb) && Hit.O.State == ObjectState::Walks)
		{
			Hit.O.Health = 0;
			Hit.O.State = ObjectState::Defeated;
		}
		Hit.bShotFliesOn = true;
	}

	void HitPole(FObjectHit& Hit)
	{
		constexpr int32 TreeSound = 0x1a0;
		FObject& O = Hit.O;
		if (O.State != ObjectState::Walks || Hit.Player == nullptr)
		{
			return;
		}
		O.State = IsHit;
		O.Own[3] = !Hit.IsShot() || Hit.Shot.Direction > 0 ? -8 : 8;
		if (O.Y > Hit.C.S.WaterLevel)
		{
			O.Own[3] /= 4;
		}
		O.Maker = Hit.By.Maker;
		GivePoints(Hit.C, Hit.By.Maker, Hit.Index);
		if (O.Number == Thing::SmallTree)
		{
			Hit.C.PlaySoundAt(O, TreeSound);
		}
	}

	void PushPlatform(FObjectHit& Hit)
	{
		Hit.O.Own[5] += Wrapped(static_cast<int64>(Hit.Shot.SpeedX) * Hit.Strength) / 256;
	}
}
