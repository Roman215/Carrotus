#include "Jazz2/Play/Enemies.h"

namespace Carrotus::Jazz2
{
	void ShowInIce(FStepContext& C, int32 Index, int32 Lowest)
	{
		constexpr uint8 ShakesFrom = 0x1d;
		FObject& O = C.Object(Index);
		if (O.Frozen > ShakesFrom)
		{
			C.Show(Index);
			return;
		}
		const int32 Y = O.Y;
		const uint8 Frozen = O.Frozen;
		O.Y = std::min(O.Y + static_cast<int32>(C.Random() & 0x3fff) * 4 - 0x7ffc, Lowest);
		O.Frozen = static_cast<uint8>(C.Random() & 1);
		C.Show(Index);
		O.Y = Y;
		O.Frozen = Frozen;
	}

	void MeltOut(FStepContext& C, int32 Index)
	{
		Thaw(C.Object(Index));
		ShowInIce(C, Index);
	}

	void MeltDry(FStepContext& C, int32 Index)
	{
		Thaw(C.Object(Index));
		ShowInIce(C, Index, LowestPlace(C));
	}

	bool BreakOut(FStepContext& C, int32 Index)
	{
		FObject& O = C.Object(Index);
		if (O.Frozen != 0)
		{
			--O.Frozen;
		}
		ShowInIce(C, Index);
		if (O.Frozen != 0)
		{
			return false;
		}
		AddIceShards(C, Index, EShards::Few);
		O.State = O.StateBefore;
		return true;
	}

	bool StepAsUsual(FStepContext& C, int32 Index)
	{
		FObject& O = C.Object(Index);
		switch (O.State)
		{
		case ObjectState::Defeated:
			Defeat(C, Index);
			return true;
		case ObjectState::FallsAsleep:
			PutToSleep(C, Index);
			return true;
		case ObjectState::Frozen:
			MeltOut(C, Index);
			return true;
		case ObjectState::HemmedIn:
			AnimateSlowly(C, O);
			C.Show(Index);
			return true;
		default:
			return false;
		}
	}

	void MarchInPlace(FStepContext& C, int32 Index)
	{
		ShowAtTime(C, C.Object(Index), C.S.Steps >> 3 & 0xff);
		C.Show(Index);
	}

	EWay FindWay(FStepContext& C, const FObject& O)
	{
		const FLoadedFrame& Frame = C.FrameOf(O);
		const int32 Ahead = (Frame.Hot.X + Frame.Width) * (O.SpeedX < 0 ? -Pixel : Pixel);
		const int32 Feet = O.Y + (Frame.Hot.Y - Frame.Cold.Y) * Pixel;
		const int32 Knees = Feet - 16 * Pixel;
		const bool bGround = C.TestPoint(O.X + Ahead, Feet) != 0;
		const bool bWall = C.TestPoint(O.X + Ahead, Knees) == 1;
		if (!bWall && bGround && C.S.LastEvent != Event::StopsEnemies)
		{
			return EWay::Free;
		}
		return C.TestPoint(O.X - Ahead, Knees) == 1 ? EWay::HemmedIn : EWay::Ends;
	}

	void FlyAfter(const FStepContext& C, FObject& O, int32 X, int32 Y, int32 By)
	{
		const int32 Most = (C.World.Difficulty + 2) * Pixel;
		O.SpeedX = Towards(O.SpeedX, std::clamp(X - O.X, -Most, Most), By);
		O.SpeedY = Towards(O.SpeedY, std::clamp(Y - O.Y, -Most, Most), By);
	}

	void FlyHome(const FStepContext& C, FObject& O, int32 TurnsFrom)
	{
		const int32 Most = (C.World.Difficulty + 4) * Pixel;
		O.SpeedX = (O.SpeedX + std::clamp(O.HomeX - O.X, -Most, Most)) / 2;
		O.SpeedY = (O.SpeedY + std::clamp(O.HomeY - O.Y, -Most, Most)) / 2;
		O.X += O.SpeedX;
		O.Y += O.SpeedY;
		if (std::abs(O.SpeedX) > TurnsFrom)
		{
			LookAlong(O);
		}
	}

	bool IsAtHome(const FObject& O)
	{
		constexpr int32 Near = Pixel / 16;
		return O.X / Near == O.HomeX / Near && O.Y / Near == O.HomeY / Near;
	}

	void PlayLizardStep(FStepContext& C, const FObject& O)
	{
		constexpr std::array<int32, 4> Usual{0x11d, 0x11e, 0x11f, 0x120};
		constexpr std::array<int32, 4> Xmas{0x1ed, 0x1ee, 0x1ef, 0x1f0};
		if ((C.S.Steps & 7) == 0 && O.AnimationStep == 0)
		{
			C.PlaySoundAt(O, OneSoundOf(C, O.SecondAnimation == AnimationSet::XmasLizard ? Xmas : Usual));
		}
	}

	FObject* AddEnemyShot(FStepContext& C, int32 Index, EBehaviour Behaviour, uint16 Animation)
	{
		constexpr uint8 UsualRange = 0x23;
		const int32 Added = AddAtGun(C, Index, Thing::Bare);
		if (Added <= 0)
		{
			return nullptr;
		}
		FObject& Shot = C.Object(Added);
		Shot.Behaviour = Behaviour;
		Shot.Animation = Animation;
		Shot.Damage() = 1;
		Shot.Class = ObjectClass::EnemyShot;
		Shot.Range = UsualRange;
		return &Shot;
	}

	int32 RideTimeOf(const FStepContext& C, const FObject& O)
	{
		constexpr int32 UsualTime = 0x118;
		const int32 Time = O.Maker == ObjectMaker::Level ? C.EventParameter(TileOf(O.X), TileOf(O.Y), 0, 8) * 70 : 0;
		return Time != 0 ? Time : UsualTime;
	}
}
