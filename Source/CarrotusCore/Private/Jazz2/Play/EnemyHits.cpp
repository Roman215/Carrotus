#include "Jazz2/Play/Players.h"
#include "Jazz2/Play/TargetHits.h"

#include <algorithm>
#include <cstdlib>

namespace Carrotus::Jazz2
{
	using namespace TargetState;

	namespace
	{
		void Restart(FObject& O, uint8 State)
		{
			O.State = State;
			O.Counter = 0;
			O.AnimationStep = 0;
		}
	}

	EAfterHit HitUterusBall(FObjectHit& Hit)
	{
		constexpr int32 Rest = 0x8c;
		if (!Hit.IsShot())
		{
			return EAfterHit::EndsShot;
		}
		Hit.O.State = Hit.O.Health < 1 ? ObjectState::Defeated : IsHit;
		if (Hit.O.Health < 1)
		{
			GivePoints(Hit.C, Hit.By.Maker, Hit.Index);
		}
		Hit.O.Counter = Rest;
		return EAfterHit::EndsShot;
	}

	void HitTurtleShell(FObjectHit& Hit)
	{
		constexpr int32 ShellSound = 0x1cd;
		FObject& O = Hit.O;
		if (!Hit.IsShot() || !Hit.IsWithout(ShotTrait::Burns | ShotTrait::Beam))
		{
			return;
		}
		if (std::abs(O.SpeedX - Hit.Shot.SpeedX) > Pixel)
		{
			O.Counter = 0;
		}
		O.Health = 3;
		O.State = Opens;
		O.SpeedX = Hit.Shot.SpeedX;
		Hit.Reward = EReward::None;
		Hit.C.PlaySoundAt(O, ShellSound);
	}

	void HitBoss(FObjectHit& Hit)
	{
		FObject& O = Hit.O;
		if (O.Health < 0)
		{
			return;
		}
		if (!Hit.IsShot())
		{
			--O.Health;
		}
		else
		{
			O.Health = static_cast<int8>(O.Health - Hit.Shot.Damage());
			if (O.Frozen != 0)
			{
				AddIceShards(Hit.C, Hit.Index, EShards::Some);
				--O.Health;
			}
		}
		O.JustHit = HitFlash;
		if (O.Health < 0)
		{
			O.Health = -1;
			O.Counter = 0;
			O.State = Ends;
			Hit.Reward = EReward::Points;
		}
	}

	/** Bones fly off a skeleton. */
	void HitSkeleton(FObjectHit& Hit)
	{
		constexpr int32 FirstBone = 0x19a;
		FStepContext& C = Hit.C;
		const FObject& O = Hit.O;
		for (uint32 Left = (C.Random() & 1) + 2; Left != 0; --Left)
		{
			const int32 Up = static_cast<int32>(C.Random() & 0x7fff) * 0x20;
			const int32 Index = AddObject(C, O.X, O.Y - Up, Thing::Splinter, 0);
			if (Index < 1)
			{
				continue;
			}
			FObject& Bone = C.Object(Index);
			Bone.Behaviour = EBehaviour::Debris;
			Bone.Animation = C.AnimationOf(AnimationSet::Skeleton, 0);
			const int32 Aside = static_cast<int32>(C.Random() & 0x7fff);
			if (!Hit.IsShot())
			{
				Bone.SpeedX = (Aside - 0x3fff) * 0x10;
			}
			else
			{
				Bone.SpeedX = Aside * Hit.Shot.Direction * 0x10;
				Bone.Direction = Hit.Shot.Direction;
			}
			Bone.SpeedY = (static_cast<int32>(C.Random() & 0x7fff) - 0x4000) * 0x10;
			Bone.State = ObjectState::Settles;
			Bone.AnimationStep = static_cast<int8>(static_cast<int32>(C.Random() & 0x1f) % std::max(C.FrameCount(Bone.Animation), 1));
			Bone.Own[7] = FirstBone + static_cast<int32>(C.Random() & 3);
		}
	}

	/** A dog gets angry with whoever hits it. */
	void HitDoggy(FObjectHit& Hit)
	{
		constexpr int32 AngrySound = 0xc2;
		constexpr int32 XmasAngrySound = 0x1fc;
		constexpr uint8 Runs = 0x10;
		FObject& O = Hit.O;
		if (O.State == ObjectState::Defeated)
		{
			return;
		}
		const bool bWasAngry = O.State == Runs;
		O.State = Runs;
		O.Frozen = 0;
		O.Counter = Hit.C.S.Steps & 7;
		O.Own[3] = 0xff;
		O.Own[2] = -1;
		if (Hit.IsShot())
		{
			O.Direction = Hit.Shot.SpeedX < 1 ? 1 : -1;
		}
		if (!bWasAngry)
		{
			Hit.C.PlaySoundAt(O, O.Number == Thing::DoggyDogg ? AngrySound : XmasAngrySound);
		}
	}

	void HitTurtle(FObjectHit& Hit)
	{
		if (Hit.O.Own[5] != 0)
		{
			ThrowBackOrBurst(Hit);
		}
		else if (Hit.O.State == ObjectState::Defeated)
		{
			Hit.Reward = EReward::DefeatLater;
			Hit.O.Maker = Hit.By.Maker;
		}
	}

	void HitQueen(FObjectHit& Hit)
	{
		constexpr uint8 Screams = 0x1c;
		if (Hit.O.State == Screams || Hit.O.State == IsHit)
		{
			ThrowBackOrBurst(Hit);
			return;
		}
		Hit.O.JustHit = HitFlash;
		++Hit.O.Own[7];
	}

	void HitFloatingSucker(FObjectHit& Hit)
	{
		FObject& O = Hit.O;
		if (O.State == ObjectState::Hovers)
		{
			Restart(O, IsHit);
			O.SpeedX = Hit.Shot.SpeedX / 2;
			O.SpeedY = 0x8000;
			O.Traits = ObjectTrait::Untouched;
		}
	}

	/** A lizard falls off its copter, which flies on. */
	void HitFloatLizard(FObjectHit& Hit)
	{
		constexpr int32 CopterAnimation = 3;
		FStepContext& C = Hit.C;
		FObject& O = Hit.O;
		if (O.Own[7] == 1)
		{
			O.Own[7] = 0;
			if (const int32 Index = AddObject(C, O.X, O.Y - 4 * Pixel, Thing::Copter, 0); Index > 0)
			{
				FObject& Copter = C.Object(Index);
				Copter.Direction = O.Direction;
				Copter.State = ObjectState::Flies;
				Copter.SpeedX = O.Direction * 0x4000;
				Copter.SpeedY = -0x4000;
				Copter.Own[5] = O.Own[6];
				Copter.Own[6] = O.Own[6];
				if (O.Number == Thing::XmasFloatLizard)
				{
					Copter.SecondAnimation = AnimationSet::XmasLizard;
					Copter.Animation = C.AnimationOf(AnimationSet::XmasLizard, CopterAnimation);
				}
			}
		}
		if (O.State != ObjectState::Defeated && O.State != ObjectState::Falls)
		{
			Restart(O, ObjectState::Falls);
			O.SpeedX = O.Direction * Pixel;
			O.SpeedY = 0x8000;
		}
	}

	void HitUterus(FObjectHit& Hit)
	{
		constexpr uint8 Closes = 0x16;
		FObject& O = Hit.O;
		if (O.State != Attacks)
		{
			O.Health = Hit.C.World.Templates[Thing::Uterus].Health;
			if (O.State == ObjectState::Flies)
			{
				O.State = Closes;
			}
			return;
		}
		if (!Hit.IsShot() || O.Traits != 0)
		{
			return;
		}
		O.Health = static_cast<int8>(O.Health - Hit.Strength - (O.Frozen != 0 ? 1 : 0));
		O.Frozen = 0;
		O.JustHit = HitFlash;
		if (O.Health <= 0)
		{
			O.Health = 0;
			O.Counter = 0;
			O.State = Ends;
			GivePoints(Hit.C, Hit.By.Maker, Hit.Index);
		}
	}

	EAfterHit HitDevilDevan(FObjectHit& Hit)
	{
		constexpr uint8 Changes = 2;
		constexpr uint8 FrozenFor = 0x23;
		constexpr int32 LastAnimation = 5;
		FObject& O = Hit.O;
		int32& Life = O.Own[2];
		int32& SecondShape = O.Own[9];
		Hit.Shot.State = ObjectState::Bursts;
		if (Life <= 0)
		{
			return EAfterHit::Rewards;
		}
		if (Hit.IsShot() && Hit.Shot.Frozen != 0)
		{
			O.Frozen = FrozenFor;
			if (O.State != ObjectState::Frozen)
			{
				O.StateBefore = O.State;
			}
			O.State = ObjectState::Frozen;
		}
		else
		{
			Life -= O.Frozen != 0 ? std::max(Hit.Strength, 3) : Hit.Strength;
			O.Frozen = 0;
		}
		O.JustHit = HitFlash;
		O.Health = static_cast<int8>(Life / 2);
		if (O.Health > 0)
		{
			return EAfterHit::Rewards;
		}
		if (SecondShape == 0)
		{
			Restart(O, Changes);
			SecondShape = 1;
			Life = 200;
			O.Health = 50;
			return EAfterHit::EndsShot;
		}
		// The original means to give points here, but looks for the shooter in the wrong place.
		O.Health = 0;
		O.Counter = 0;
		O.State = Ends;
		O.Animation = Hit.C.AnimationOf(AnimationSet::DevilDevan, LastAnimation);
		O.Traits = ObjectTrait::HasOwnHits;
		return EAfterHit::Rewards;
	}

	void HitRobot(FObjectHit& Hit)
	{
		FObject& O = Hit.O;
		O.Own[7] = 0;
		if (Hit.IsShot())
		{
			O.Direction = static_cast<int8>(-Hit.Shot.Direction);
			O.Own[7] = O.Direction;
		}
		const int32 Drawn = static_cast<int32>(Hit.C.Random());
		O.Own[6] = O.Health < 10 ? (Drawn & 7) + 4 : O.Health < 20 ? (Drawn & 3) + 4 : (Drawn & 3) + 2;
	}
}
