#include "Jazz2/Play/RobotBoss.h"

namespace Carrotus::Jazz2
{
	using namespace EnemyState;
	using namespace RobotState;

	/** Devan talks, lets his robot do the work and runs when it is broken. */
	void StepDevanRobot(FStepContext& C, int32 Index)
	{
		constexpr int32 Runs = 6;
		constexpr int32 Greeting = 280;
		constexpr int32 ViewReturns = -100;
		constexpr int32 SeeksWithin = 560000;
		FObject& O = C.Object(Index);
		int32& Robot = O.Own[2];
		switch (O.State)
		{
		case ObjectState::Starts:
			if (IsBossCalled(C))
			{
				O.State = BossState::Comes;
			}
			return;
		case ObjectState::Defeated:
			DeleteObject(C, Index);
			return;
		case ObjectState::FallsAsleep:
			PutToSleep(C, Index);
			for (FPlayer& P : C.S.Players)
			{
				P.Boss = 0;
			}
			if (Robot > 0 && C.Object(Robot).Behaviour == EBehaviour::RobotBoss)
			{
				PutToSleep(C, Robot);
			}
			return;
		case ObjectState::Frozen:
			O.Frozen = 0;
			O.State = O.StateBefore;
			return;
		case DevanIsLeft:
			if (O.Counter == 0)
			{
				TellAll(C, HomeParameter(C, O, 4), LastWordsTime);
				LookAtBoss(C, O);
			}
			StepBossEnd(C, O, BossEnd::CanBeCutFrom, ELevelEnd::Warped);
			if (O.Counter > 0x46)
			{
				if (O.Animation != 0 && O.Animation != C.AnimationOf(AnimationSet::Devan, Runs))
				{
					ChangeTo(C, O, AnimationSet::Devan, Runs);
				}
				if (O.Counter % 5 == 0 && ++O.AnimationStep >= C.FrameCount(O.Animation))
				{
					O.Animation = 0;
				}
			}
			if (O.Animation != 0)
			{
				C.ShowStep(O);
				C.Show(Index);
			}
			return;
		case BossState::Comes:
			O.Direction = -1;
			TellAll(C, HomeParameter(C, O, 0), Greeting);
			LookAtBoss(C, O);
			O.State = Enters;
			O.Counter = 0;
			Robot = FindObject(C, O.X, O.Y, SeeksWithin, Thing::Robot);
			if (Robot < 0)
			{
				Robot = AddObject(C, O.X - 160 * Pixel, O.Y - 128 * Pixel, Thing::Robot, 0);
			}
			C.Object(Robot).Maker = Index;
			C.Object(Robot).State = Enters;
			break;
		case Enters:
		case Rests:
			break;
		default:
			return;
		}
		if (O.State == Enters)
		{
			if (O.Counter > 0xd2)
			{
				for (FPlayer& P : C.S.Players)
				{
					if (P.bPlays)
					{
						P.CameraTravel = ViewReturns;
						P.Boss = Robot;
					}
				}
			}
			if (O.Counter > 0x118)
			{
				O.State = Rests;
			}
		}
		if ((++O.Counter & 7) == 0)
		{
			++O.AnimationStep;
		}
		if (O.AnimationStep >= C.FrameCount(O.Animation))
		{
			O.AnimationStep = 0;
		}
		C.ShowStep(O);
		C.Show(Index);
	}
}
