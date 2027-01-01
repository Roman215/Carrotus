#include "Jazz2/Play/BirdFriends.h"

namespace Carrotus::Jazz2
{
	void StepCagedBird(FStepContext& C, int32 Index)
	{
		constexpr uint8 SetsFree = 0x10;
		constexpr uint8 IsFree = 0x11;
		constexpr int32 SitsFor = 0x8c;
		FObject& O = C.Object(Index);
		int32& Friend = O.Own[2];
		switch (O.State)
		{
		case ObjectState::Starts:
			if (C.EventParameter(TileOf(O.HomeX), TileOf(O.HomeY), 0, 1) != 0)
			{
				O.SecondAnimation = AnimationSet::Chuck;
			}
			O.Animation = C.AnimationOf(O.SecondAnimation, SitsInCage);
			O.LastAnimation = C.AnimationOf(O.SecondAnimation, CageOpen);
			O.Frame = C.FrameAt(O.Animation, 0);
			StandOnGround(C, Index);
			O.State = ObjectState::Walks;
			break;
		case ObjectState::Walks:
			if (O.Counter != 0)
			{
				++O.Counter;
				if (static_cast<int32>(C.Random() & 0x3f) + SitsFor < O.Counter)
				{
					O.Counter = 0;
					O.AnimationStep = 0;
				}
				O.Frame = C.FrameAt(C.AnimationOf(O.SecondAnimation, SitsInCage), 0);
			}
			else
			{
				if ((C.S.Steps & 7) == 0)
				{
					++O.AnimationStep;
				}
				if (const int32 Count = C.FrameCount(O.Animation); O.AnimationStep >= Count)
				{
					O.Counter = 1;
					O.AnimationStep = static_cast<int8>(Count - 1);
				}
				C.ShowStep(O);
			}
			C.Show(Index);
			break;
		case ObjectState::Defeated:
			Defeat(C, Index);
			break;
		case ObjectState::FallsAsleep:
			if (O.Animation == C.AnimationOf(O.SecondAnimation, SitsInCage))
			{
				PutToSleep(C, Index);
			}
			else if (Friend >= ObjectMaker::FirstPlayer && C.Player(Friend - ObjectMaker::FirstPlayer).bHasBird)
			{
				O.State = IsFree;
			}
			else
			{
				DeleteObject(C, Index);
			}
			break;
		case SetsFree:
			if (const int32 Bird = AddObject(C, O.X, O.Y, Thing::BirdCompanion, 0); Bird > 0)
			{
				C.Object(Bird).Own[2] = Friend;
				C.Object(Bird).SecondAnimation = O.SecondAnimation;
				FlyAlong(C, Bird);
				O.Traits = ObjectTrait::Untouched;
				O.State = IsFree;
				O.LightType = 0;
			}
			else
			{
				O.State = ObjectState::Walks;
			}
			break;
		case IsFree:
			O.Animation = C.AnimationOf(O.SecondAnimation, CageOpen);
			O.Frame = C.FrameAt(O.Animation, 0);
			C.Show(Index);
			break;
		case ObjectState::Frozen:
			Thaw(O);
			C.Show(Index);
			break;
		default:
			break;
		}
	}
}
