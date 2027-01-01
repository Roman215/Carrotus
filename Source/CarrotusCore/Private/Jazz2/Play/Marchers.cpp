#include "Jazz2/Play/Enemies.h"
#include "Jazz2/Play/Players.h"

namespace Carrotus::Jazz2
{
	using namespace EnemyState;

	void StepWalkingEnemy(FStepContext& C, int32 Index)
	{
		constexpr int32 LizardWalks = 4;
		FObject& O = C.Object(Index);
		if (O.State == ObjectState::Starts)
		{
			StandOnGround(C, Index);
			O.State = WalksOn;
		}
		else if (O.State == WalksOn)
		{
			if (O.Animation == C.AnimationOf(O.SecondAnimation, LizardWalks))
			{
				PlayLizardStep(C, O);
			}
			Walk(C, Index);
		}
		else
		{
			StepAsUsual(C, Index);
		}
	}

	void StepSucker(FStepContext& C, int32 Index)
	{
		constexpr std::array<int32, 4> StepSounds{0x1c3, 0x1c4, 0x1c5, 0x1c6};
		constexpr int32 StepVolume = 0x28;
		constexpr int32 PullsSound = 0x1c0;
		constexpr int32 SucksSound = 0x1c2;
		FObject& O = C.Object(Index);
		int32& Rate = O.Own[2];
		if (O.State == ObjectState::Starts)
		{
			StandOnGround(C, Index);
			O.State = WalksOn;
			Rate = static_cast<int32>(C.Random() & 0xfff) + 20000;
			return;
		}
		if (O.State != WalksOn)
		{
			StepAsUsual(C, Index);
			return;
		}
		// It moves on by pushes, in some of its pictures only.
		const bool bMoves = (C.S.Steps & 7) == 0;
		if (!bMoves)
		{
			O.SpeedX = O.Direction;
		}
		else if (O.AnimationStep == 6 || O.AnimationStep == 7 || (O.AnimationStep > 9 && O.AnimationStep < 14))
		{
			O.SpeedX = O.Direction * 6 * Pixel;
		}
		Walk(C, Index);
		if (!bMoves)
		{
			return;
		}
		switch (O.AnimationStep)
		{
		case 0:
			C.PlaySoundAt(O, PullsSound, 0, Rate);
			break;
		case 7:
			C.PlaySoundAt(O, SucksSound, 0, Rate);
			break;
		case 3:
		case 8:
			C.PlaySoundAt(O, OneSoundOf(C, StepSounds), StepVolume, Rate);
			break;
		default:
			break;
		}
	}

	void StepDoggyDogg(FStepContext& C, int32 Index)
	{
		constexpr int32 Runs = 0;
		constexpr int32 Walks = 1;
		constexpr int32 RunSpeed = 2 * Pixel;
		constexpr int32 Quiet = 0x28;
		constexpr std::array<int32, 4> DogBarks{0xc4, 0xc5, 0xc6, 0xc6};
		constexpr std::array<int32, 4> CatCries{0x1fe, 0x1ff, 0x200, 0x200};
		FObject& O = C.Object(Index);
		int32& RunTime = O.Own[3];
		int32& CallsAfter = O.Own[5];
		const bool bIsDog = O.Number == Thing::DoggyDogg;
		const auto DrawTime = [&C] { return static_cast<int32>(C.Random() & 0x1f) + 0x1e; };
		const auto WalkAgain = [&O]
		{
			O.State = WalksOn;
			O.AccelerationX = 0;
			O.SpeedX = O.Direction * Pixel;
		};
		switch (O.State)
		{
		case ObjectState::Starts:
			StandOnGround(C, Index);
			O.State = WalksOn;
			CallsAfter = DrawTime();
			break;
		case WalksOn:
			O.Animation = C.AnimationOf(O.SecondAnimation, Walks);
			Walk(C, Index);
			if (++O.Counter > CallsAfter)
			{
				O.Counter = 0;
				CallsAfter = DrawTime();
				if ((CallsAfter & 1) != 0)
				{
					C.PlaySoundAt(O, bIsDog ? 0xc3 : 0x1fd, Quiet);
				}
			}
			break;
		case Attacks:
		{
			O.Animation = C.AnimationOf(O.SecondAnimation, Runs);
			O.SpeedX = O.Direction < 0 ? -RunSpeed : RunSpeed;
			O.X += O.SpeedX;
			const int32 Front = FrontOf(C, O);
			const bool bGround = C.TestPoint(O.X + Front, O.Y + 20 * Pixel) != 0;
			const bool bWall = C.TestPoint(O.X + Front, O.Y) == 1;
			if (bWall || !bGround || C.S.LastEvent == Event::StopsEnemies)
			{
				O.X -= O.SpeedX;
				O.Direction = static_cast<int8>(-O.Direction);
				WalkAgain();
			}
			if (++O.Counter > 0x0c - std::abs(O.SpeedX / 0x4000))
			{
				O.Counter = 0;
				++O.AnimationStep;
			}
			if ((O.Counter & 3) == 0 && (C.Random() & 0xf) == 0)
			{
				C.PlaySoundAt(O, OneSoundOf(C, bIsDog ? DogBarks : CatCries));
			}
			if (O.AnimationStep >= C.FrameCount(O.Animation))
			{
				O.AnimationStep = 0;
			}
			C.ShowStep(O);
			C.Show(Index);
			if (--RunTime < 1)
			{
				WalkAgain();
			}
			break;
		}
		case ObjectState::Frozen:
			BreakOut(C, Index);
			break;
		default:
			StepAsUsual(C, Index);
			break;
		}
	}

	namespace
	{
		/** It falls down as a heap of bones, one of them its skull. */
		void FallToBones(FStepContext& C, int32 Index)
		{
			constexpr int32 Bone = 0;
			constexpr int32 Skull = 1;
			constexpr std::array<int32, 4> Rattles{0x19a, 0x19b, 0x19c, 0x19d};
			FObject& O = C.Object(Index);
			const int32 Count = static_cast<int32>(C.Random() & 0xf) + 0x20;
			for (int32 Each = 0; Each < Count; ++Each)
			{
				const int32 Up = static_cast<int32>(C.Random() & 0x7fff) * 0x20;
				if (const int32 Added = AddObject(C, O.X, O.Y - Up, Thing::Splinter, 0); Added > 0)
				{
					FObject& Piece = C.Object(Added);
					Piece.Animation = C.AnimationOf(AnimationSet::Skeleton, Each == 0 ? Skull : Bone);
					Piece.Behaviour = EBehaviour::Debris;
					Piece.Own[7] = OneSoundOf(C, Rattles);
				}
			}
			DeleteObject(C, Index);
		}
	}

	void StepSkeleton(FStepContext& C, int32 Index)
	{
		FObject& O = C.Object(Index);
		switch (O.State)
		{
		case ObjectState::Starts:
			StandOnGround(C, Index);
			O.State = WalksOn;
			break;
		case ObjectState::Defeated:
			FallToBones(C, Index);
			break;
		case WalksOn:
		case Attacks:
			Walk(C, Index);
			break;
		case ObjectState::Frozen:
			BreakOut(C, Index);
			break;
		default:
			StepAsUsual(C, Index);
			break;
		}
	}
}
