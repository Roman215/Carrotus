#include "Jazz2/Play/Explosives.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace Carrotus::Jazz2
{
	using namespace Flight;
	using namespace Blast;

	namespace
	{
		/** A shot that finds its own way to whom it can see. */
		struct FSeeker
		{
			static constexpr int32 SeesWithin = 0x10000;

			FStepContext& C;
			int32 Index;
			FObject& O;

			/** An object, or a player as makers are numbered; 0 for none, and from -1 down one of the quarry that is no object. */
			int32& Target() const { return O.Own[2]; }
			/** What the target did when it was found. */
			int32& TargetBehaviour() const { return O.Own[3]; }
			int32& IsAfterIt() const { return O.Own[4]; }

			bool Sees(int32 X, int32 Y) const
			{
				constexpr int32 Looks = 64;
				const int32 Across = (X - O.X) / Looks;
				const int32 Down = (Y - O.Y) / Looks;
				for (int32 Each = 0; Each < Looks; ++Each)
				{
					if (C.TestPointForShots(O.X + Across * Each, O.Y + Down * Each) != 0)
					{
						return false;
					}
				}
				return true;
			}

			/** Whether somebody is nearer than the nearest up to now. */
			bool IsNearer(int32 X, int32 Y, int32& Nearest) const
			{
				const int32 Across = (O.X - X) / Pixel;
				const int32 Down = (O.Y - Y) / Pixel;
				const int32 Square = Across * Across;
				if (Square >= Nearest || Square + Down * Down >= Nearest || !Sees(X, Y))
				{
					return false;
				}
				Nearest = Square + Down * Down;
				return true;
			}

			void FindPlayer() const
			{
				const int32 Maker = O.Maker - ObjectMaker::FirstPlayer;
				if (Target() == 0)
				{
					int32 Nearest = SeesWithin;
					for (int32 Each = 0; Each < MostPlayers; ++Each)
					{
						const FPlayer& P = C.Player(Each);
						const bool bFriend = C.World.Mode == EGameMode::CaptureTheFlag && P.Team == C.Player(Maker).Team;
						if (Each != Maker && P.Blinking == 0 && P.Health > 0 && !bFriend && IsNearer(P.X, P.Y, Nearest))
						{
							Target() = Each + ObjectMaker::FirstPlayer;
							TargetBehaviour() = 0;
							IsAfterIt() = 0;
						}
					}
				}
				if ((O.Counter & 7) == 0)
				{
					IsAfterIt() = 0;
					if (Target() >= ObjectMaker::FirstPlayer)
					{
						const FPlayer& P = C.Player(Target() - ObjectMaker::FirstPlayer);
						IsAfterIt() = Sees(P.X, P.Y) ? 1 : 0;
					}
				}
			}

			void FindObject() const
			{
				// Who lives on is looked for anew in every step; only what was defeated since is still flown to.
				if (Target() > 0)
				{
					const FObject& Before = C.Object(Target());
					if (Before.Health <= 0 && static_cast<int32>(Before.Behaviour) == TargetBehaviour())
					{
						return;
					}
				}
				Target() = 0;
				IsAfterIt() = 0;
				int32 Nearest = SeesWithin;
				for (int32 Each = 1; Each < C.S.ObjectEnd; ++Each)
				{
					const FObject& Other = C.Object(Each);
					if (Other.Behaviour != EBehaviour::None && (Other.Class & ObjectClass::Sought) != 0 && IsNearer(Other.X, Other.Y, Nearest))
					{
						Target() = Each;
						TargetBehaviour() = static_cast<int32>(Other.Behaviour);
						IsAfterIt() = 1;
					}
				}
				for (std::size_t Each = 0; Each < C.Out.Quarry.size(); ++Each)
				{
					if (IsNearer(C.Out.Quarry[Each].X, C.Out.Quarry[Each].Y, Nearest))
					{
						Target() = -1 - static_cast<int32>(Each);
						IsAfterIt() = 1;
					}
				}
			}

			FQuarry PlaceOfTarget() const
			{
				if (Target() < 0)
				{
					return C.Out.Quarry[static_cast<std::size_t>(-1 - Target())];
				}
				if (Target() >= ObjectMaker::FirstPlayer)
				{
					const FPlayer& P = C.Player(Target() - ObjectMaker::FirstPlayer);
					return {P.X, P.Y};
				}
				const FObject& Other = C.Object(Target());
				return {Other.X, Other.Y};
			}

			void Steer() const
			{
				constexpr int32 Quarter = 4 * Pixel;
				constexpr int32 FarAway = 0x800;
				constexpr int32 Strength = 0x300;
				if (Target() == 0 || IsAfterIt() == 0)
				{
					return;
				}
				const FQuarry Place = PlaceOfTarget();
				int64 Across = Place.X - O.X;
				int64 Down = Place.Y - O.Y;
				const int64 Square = Across / Quarter * (Across / Quarter) + Down / Quarter * (Down / Quarter);
				const int32 Distance = Square < FarAway ? static_cast<int32>(std::sqrt(static_cast<float>(Square))) : 64;
				if (Distance > 1)
				{
					Across = Wrapped(Strength / Distance * Across) / 128;
					Down = Wrapped(Strength / Distance * Down) / 128;
				}
				O.SpeedX = Wrapped(O.SpeedX + Across) / 8;
				O.SpeedY = Wrapped(O.SpeedY + Down) / 8;
				if (O.SpeedX != 0)
				{
					O.Direction = O.SpeedX < 0 ? -1 : 1;
				}
			}

			/** Its pictures look down, down aside, aside, up and up aside. */
			void LookAhead() const
			{
				constexpr int32 First = 0x23;
				constexpr int32 FirstPowered = 0x28;
				constexpr int32 Slight = 0x8000;
				const bool bUp = O.SpeedY < 0;
				int32 Look = bUp ? 4 : 1;
				if (std::abs(O.SpeedX) < Slight)
				{
					Look = bUp ? 3 : 0;
				}
				else if (std::abs(O.SpeedY) < Slight)
				{
					Look = 2;
				}
				O.Animation = C.AnimationOf(AnimationSet::Ammo, (O.ShotTraits() == ShotTrait::Powered ? FirstPowered : First) + Look);
			}
		};
	}

	void StepSeeker(FStepContext& C, int32 Index)
	{
		const FSeeker It{C, Index, C.Object(Index)};
		FObject& O = It.O;
		switch (O.State)
		{
		case ObjectState::Starts:
			O.SpeedX += Drift(O);
			It.Target() = 0;
			Drift(O) = 0;
			O.SpeedY += O.Own[10];
			O.Own[10] = 0;
			break;
		case FliesAfter:
		case ObjectState::Frozen:
			break;
		case ObjectState::Defeated:
		case ObjectState::FallsAsleep:
			DeleteObject(C, Index);
			return;
		case ObjectState::Bursts:
			if (O.Class != ObjectClass::Vanishing)
			{
				BeginBlast(C, Index, RocketReach);
			}
			Explode(C, Index);
			return;
		default:
			return;
		}
		O.State = FliesAfter;
		if (C.World.IsVersus() && C.World.Mode != EGameMode::Race)
		{
			It.FindPlayer();
		}
		else
		{
			It.FindObject();
		}
		It.Steer();
		O.X += O.SpeedX;
		O.Y += O.SpeedY;
		if (C.TestPointForShots(O.X, O.Y) != 0 || ++O.Counter > O.Range)
		{
			O.State = ObjectState::Bursts;
			Explode(C, Index);
			return;
		}
		if ((O.Counter & 7) == 0)
		{
			It.LookAhead();
		}
		O.AnimationStep = static_cast<int8>(O.Counter / 4);
		if (O.AnimationStep >= C.FrameCount(O.Animation))
		{
			O.AnimationStep = 0;
		}
		C.ShowStep(O);
		C.Show(Index);
	}
}
