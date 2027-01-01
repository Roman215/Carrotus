#include "Jazz2/Play/Rides.h"

#include "Jazz2/Play/Enemies.h"

#include <algorithm>

namespace Carrotus::Jazz2
{
	using namespace EnemyState;

	/** A cat that only appears, grins and is gone again. */
	void StepCheshire1(FStepContext& C, int32 Index)
	{
		constexpr int32 Leaves = 0;
		constexpr int32 Comes = 1;
		constexpr int32 IsAway = 2;
		constexpr int32 Grins = 3;
		constexpr uint8 GoesAway = 0x18;
		constexpr uint8 Appears = 0x19;
		constexpr uint8 IsThere = 0x1a;
		constexpr uint8 AppearsFast = 0x1d;
		constexpr int32 AppearsAfter = 0x8c;
		constexpr int32 SeesWithin = 0x2400;
		FObject& O = C.Object(Index);
		const auto Change = [&](int32 Number) { O.Animation = C.AnimationOf(AnimationSet::Cheshire1, Number); };
		const auto Appear = [&](int32 StepsPerFrame)
		{
			Change(Comes);
			if (C.S.Steps % StepsPerFrame == 0 && C.Animate(O))
			{
				O.State = IsThere;
				Change(Grins);
			}
		};
		switch (O.State)
		{
		case ObjectState::Starts:
			O.State = ObjectState::Walks;
			return;
		case ObjectState::Walks:
			Change(IsAway);
			if ((O.Counter & 7) == 0)
			{
				C.Animate(O);
			}
			C.ShowStep(O);
			C.Show(Index);
			if (++O.Counter > AppearsAfter && FindPlayer(C, Index, SeesWithin).Index >= 0)
			{
				O.State = Appears;
				O.Counter = 0;
			}
			return;
		case ObjectState::Frozen:
			if (O.Frozen == 0)
			{
				return;
			}
			O.Frozen = 0;
			O.State = Appears;
			Appear(8);
			break;
		case Appears:
			Appear(8);
			break;
		case AppearsFast:
			Appear(2);
			break;
		case GoesAway:
			Change(Leaves);
			if ((C.S.Steps & 7) == 0 && C.Animate(O))
			{
				O.State = ObjectState::Walks;
				O.Counter = 0;
				O.AnimationStep = static_cast<int8>(C.FrameCount(O.Animation) - 1);
			}
			break;
		case IsThere:
			if (FindPlayer(C, Index, SeesWithin).Index < 0)
			{
				O.State = GoesAway;
				O.Counter = 0;
			}
			break;
		default:
			StepAsUsual(C, Index);
			return;
		}
		C.ShowStep(O);
		C.Show(Index);
	}

	/** A cat that comes when somebody is near, and floats up with who sits on it. */
	void StepCheshire2(FStepContext& C, int32 Index)
	{
		constexpr int32 Comes = 0;
		constexpr int32 Leaves = 1;
		constexpr int32 Sits = 2;
		constexpr int32 IsAway = 3;
		constexpr uint8 Appears = 0x18;
		constexpr uint8 GoesAway = 0x19;
		constexpr int32 SeesWithin = 0x2000;
		constexpr int32 Lift = 0x400;
		FObject& O = C.Object(Index);
		const FRide Ride{C, O};
		if (Ride.HasRider() && O.State != FRide::IsRidden)
		{
			Ride.DropRider();
		}
		const auto Pose = [&](int32 Number) { ChangeTo(C, O, AnimationSet::Cheshire2, Number); };
		// Slowly shows its pictures as long as somebody is near, or nobody is.
		const auto WaitFor = [&](bool bSomebody, uint8 Next, int32 Number)
		{
			if ((++O.Counter & 7) != 0)
			{
				return;
			}
			if ((FindPlayer(C, Index, SeesWithin).Index >= 0) == bSomebody)
			{
				O.State = Next;
				Pose(Number);
			}
			else
			{
				C.Animate(O);
			}
		};
		switch (O.State)
		{
		case ObjectState::Starts:
			Ride.Time() = RideTimeOf(C, O);
			O.Own[6] = 1;
			O.State = ObjectState::Flies;
			O.Animation = C.AnimationOf(AnimationSet::Cheshire2, IsAway);
			O.Y -= TileUnits;
			return;
		case ObjectState::Walks:
			WaitFor(true, Appears, Comes);
			break;
		case ObjectState::Flies:
			WaitFor(false, GoesAway, Leaves);
			if (O.State == GoesAway)
			{
				O.Counter = 0;
			}
			break;
		case FRide::IsLeft:
			++O.Counter;
			O.SpeedY -= Lift;
			O.Y += O.SpeedY;
			if (O.Counter > FRide::EmptyTime)
			{
				O.State = ObjectState::Defeated;
			}
			if ((O.Counter & 7) == 0)
			{
				C.Animate(O);
			}
			C.ShowStep(O);
			Ride.ShowBefore(Index, FRide::EmptyTime);
			return;
		case ObjectState::Frozen:
			Thaw(O);
			C.Show(Index);
			return;
		case Appears:
			if ((++O.Counter & 3) == 0 && C.Animate(O))
			{
				O.State = ObjectState::Flies;
				O.Counter = 0;
				Pose(Sits);
			}
			break;
		case GoesAway:
			if ((++O.Counter & 3) == 0 && C.Animate(O))
			{
				O.State = ObjectState::Walks;
				O.Counter = 0;
				Pose(IsAway);
			}
			break;
		case FRide::IsRidden:
			if (!Ride.HasRider())
			{
				O.State = FRide::IsLeft;
				C.Show(Index);
				return;
			}
			O.SpeedY -= Lift;
			O.Y += O.SpeedY;
			++O.Counter;
			if (Ride.IsOver())
			{
				Ride.DropRider();
				O.State = FRide::IsLeft;
				C.Show(Index);
				return;
			}
			O.AnimationStep = 0;
			C.ShowStep(O);
			Ride.ShowBefore(Index, Ride.Time());
			return;
		default:
			StepAsUsual(C, Index);
			return;
		}
		C.ShowStep(O);
		C.Show(Index);
	}

	/** The lizard's copter, which carries who hangs from it. */
	void StepCopter(FStepContext& C, int32 Index)
	{
		constexpr int32 RotorSound = 0x168;
		constexpr int32 RotorVolume = 0x28;
		constexpr int32 LongestTime = 9 * 70;
		constexpr int32 UsualTime = 0x118;
		FObject& O = C.Object(Index);
		const FRide Ride{C, O};
		if (Ride.HasRider() && O.State != FRide::IsRidden)
		{
			Ride.DropRider();
		}
		switch (O.State)
		{
		case ObjectState::Starts:
		{
			int32& Time = O.Own[6];
			Time = std::min(RideTimeOf(C, O), LongestTime);
			if (Time < 1)
			{
				Time = UsualTime;
			}
			Ride.Time() = Time;
			O.State = ObjectState::Flies;
			break;
		}
		case ObjectState::Flies:
		case FRide::IsLeft:
			O.X += O.SpeedX;
			O.Y += O.SpeedY;
			++O.Counter;
			C.HoldSound(O, RotorSound, RotorVolume);
			if (O.Counter > FRide::EmptyTime)
			{
				O.State = ObjectState::Defeated;
			}
			ShowAtTime(C, O, C.S.Steps / 3);
			Ride.ShowBefore(Index, FRide::EmptyTime);
			break;
		case ObjectState::Frozen:
			Thaw(O);
			C.Show(Index);
			break;
		case FRide::IsRidden:
			C.HoldSound(O, RotorSound, RotorVolume);
			if (!Ride.HasRider())
			{
				C.Show(Index);
				O.State = ObjectState::Flies;
				break;
			}
			++O.Counter;
			if (Ride.IsOver())
			{
				Ride.DropRider();
				O.State = FRide::IsLeft;
				O.SpeedY = -Pixel / 4;
				C.Show(Index);
				break;
			}
			O.X = Ride.Player().X;
			O.Y = Ride.Player().Y;
			ShowAtTime(C, O, O.Counter / 3);
			Ride.ShowBefore(Index, Ride.Time());
			break;
		default:
			StepAsUsual(C, Index);
			break;
		}
	}

	/** A vine that swings to and fro; its rope is drawn as a curve. */
	void StepSwingingVine(FStepContext& C, int32 Index)
	{
		constexpr uint8 Swings = 0x10;
		constexpr int32 Force = 0x20;
		FObject& O = C.Object(Index);
		int32& Bend = O.Own[2];
		int32& Length = O.Own[3];
		int32& Swing = O.Own[4];
		int32& SwingSpeed = O.Own[5];
		if (O.State == ObjectState::Starts)
		{
			Length = 0x80;
			Swing = 0x8000;
			SwingSpeed = 0;
			O.State = Swings;
		}
		if (O.State == ObjectState::FallsAsleep)
		{
			PutToSleep(C, Index);
			return;
		}
		if (O.State == ObjectState::Walks && --O.Counter < 0)
		{
			O.State = Swings;
		}
		SwingSpeed += Swing < 1 ? Force : -Force;
		Swing += SwingSpeed;
		Bend = (Length * 0x100 + Swing) / (Length * 2);
		const int32 Down = Length - std::abs(Swing / 0x800);
		const int32 Y = (Down + 0x14) * Pixel + O.HomeY;
		O.SpeedX = SwingSpeed < 0 ? -4 * Pixel : 4 * Pixel;
		O.X = (Down * Down + 0x20) * (Swing / 0x40) + O.HomeX;
		O.SpeedY = O.Y - Y;
		O.Y = Y;
		C.ShowShield(O.HomeX, O.HomeY, 3, static_cast<int32>(EDrawMode::Vine), Index, 0, static_cast<uint32>(Index));
	}

	/** The place of an airboard, which comes again a while after somebody has taken it. */
	void StepAirboard(FStepContext& C, int32 Index)
	{
		constexpr uint8 Waiting = 0x0c;
		constexpr int32 Delay = 30 * 70;
		constexpr int32 GlittersBefore = 35;
		constexpr int32 Glitter = 0x56;
		FObject& O = C.Object(Index);
		int32& Made = O.Own[2];
		int32& Left = O.Own[3];
		if (O.State == ObjectState::Starts)
		{
			O.State = Waiting;
			O.Frame = 0;
			Made = -1;
			Left = 0;
			O.Own[4] = Delay;
			O.Own[5] = Thing::HoveringPickup;
		}
		else if (O.State == ObjectState::FallsAsleep)
		{
			PutToSleep(C, Index);
			return;
		}
		else if (O.State == ObjectState::Defeated)
		{
			DeleteObject(C, Index);
			return;
		}
		if (Left > 0)
		{
			--Left;
		}
		const bool bGone = Made < 1 || C.Object(Made).Behaviour == EBehaviour::None || C.Object(Made).Maker != Index;
		if (Left == GlittersBefore && bGone)
		{
			AddEffect(C, O.X, O.Y, C.AnimationOf(AnimationSet::Pickups, Glitter));
		}
		if (Left == 0)
		{
			if (bGone)
			{
				Made = AddObject(C, O.X, O.Y, O.Own[5], Index);
			}
			Left = O.Own[4];
		}
	}
}
