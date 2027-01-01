#include "Jazz2/Play/Enemies.h"
#include "Jazz2/Play/Players.h"

#include <algorithm>

namespace Carrotus::Jazz2
{
	using namespace EnemyState;

	namespace
	{
		constexpr int32 LosesAir = 1;
		constexpr int32 Shrinks = 3;
		constexpr int32 Floats = 4;
		constexpr int32 AirPuff = 5;
		constexpr int32 WalksOnGround = 6;

		void Puff(FStepContext& C, const FObject& O)
		{
			AddEffect(C, O.X, O.Y, C.AnimationOf(AnimationSet::Sucker, AirPuff));
		}

		/** Shot at, it loses its air and shoots away until it meets a wall. */
		void LoseAir(FStepContext& C, int32 Index)
		{
			constexpr int32 AirSound = 0x1bf;
			constexpr int32 Loud = 0x80;
			constexpr int32 Most = 6 * Pixel;
			constexpr int32 Front = 24 * Pixel;
			FObject& O = C.Object(Index);
			if (O.Animation != C.AnimationOf(AnimationSet::Sucker, LosesAir))
			{
				C.PlaySoundAt(O, AirSound, Loud);
				O.Animation = C.AnimationOf(AnimationSet::Sucker, LosesAir);
			}
			if (++O.Counter > 6)
			{
				O.Counter = 0;
				if (C.Animate(O))
				{
					O.State = ObjectState::Flies;
					O.Animation = C.AnimationOf(AnimationSet::Sucker, Shrinks);
				}
			}
			if ((C.S.Steps & 3) == 0)
			{
				Puff(C, O);
			}
			C.ShowStep(O);
			O.SpeedY = 0x800;
			O.Y += O.SpeedY;
			const int8 Direction = O.SpeedX < 0 ? -1 : 1;
			O.SpeedX = std::clamp(O.SpeedX + Direction * 0x400, -Most, Most);
			O.Direction = Direction;
			if (C.TestPoint(O.X + Direction * Front, O.Y) != 0)
			{
				O.X -= O.SpeedX;
				O.SpeedX = 0;
				O.Direction = static_cast<int8>(-Direction);
				O.State = ObjectState::Flies;
			}
			O.X += O.SpeedX;
		}

		void FallAsSucker(FStepContext& C, int32 Index)
		{
			constexpr int32 LandingSound = 0xa2;
			constexpr int32 Loud = 0x80;
			FObject& O = C.Object(Index);
			if (++O.Counter > 6)
			{
				Puff(C, O);
				O.Counter = 0;
				C.Animate(O);
			}
			C.ShowStep(O);
			O.SpeedY = std::min(O.SpeedY + 0x1000, 8 * Pixel);
			O.SpeedX = O.SpeedX * 15 / 16;
			O.Y += O.SpeedY;
			O.X += O.SpeedX;
			if (C.TestPoint(O.X + O.SpeedX * 2, O.Y + 23 * Pixel) != 0)
			{
				C.PlaySoundAt(O, LandingSound, Loud);
				O.Traits = 0;
				O.Behaviour = EBehaviour::Sucker;
				O.SpeedX = O.Direction * Pixel;
				O.Health = 1;
				O.State = ObjectState::Starts;
				O.Animation = C.AnimationOf(AnimationSet::Sucker, WalksOnGround);
				O.SpeedY = 0;
				O.Class = ObjectClass::Enemy | ObjectClass::Sought;
			}
		}
	}

	void StepFloatingSucker(FStepContext& C, int32 Index)
	{
		constexpr uint8 IsHit = 0x0e;
		FObject& O = C.Object(Index);
		switch (O.State)
		{
		case ObjectState::Starts:
			O.State = ObjectState::Hovers;
			O.Own[2] = 0x118;
			break;
		case ObjectState::Flies:
			FallAsSucker(C, Index);
			C.Show(Index);
			break;
		case ObjectState::Hovers:
			O.Animation = C.AnimationOf(AnimationSet::Sucker, Floats);
			++O.Counter;
			O.X = Sine(O.Counter * 8) * 0x10 + O.HomeX;
			O.Direction = (O.Counter & 0x7f) < 0x3f ? -1 : 1;
			O.Y = Cosine(O.Counter * 8) * 0x10 + O.HomeY;
			ShowAtTime(C, O, O.Counter / 6);
			C.Show(Index);
			break;
		case IsHit:
			LoseAir(C, Index);
			C.Show(Index);
			break;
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
		/** A lizard that hangs from its copter, throws bombs, and walks on when it has lost it. */
		struct FFloatLizard
		{
			static constexpr int32 Throws = 0;
			static constexpr int32 BombAnimation = 1;
			static constexpr int32 Hangs = 2;
			static constexpr int32 Copter = 3;
			static constexpr int32 Walks = 4;
			static constexpr uint8 Wakes = 2;

			FStepContext& C;
			int32 Index;
			FObject& O;

			int32& Victim() const { return O.Own[2]; }
			int32& SinceThrow() const { return O.Own[3]; }

			void Change(int32 Number) const { O.Animation = C.AnimationOf(O.SecondAnimation, Number); }
			/** The copter's picture at its own pace. */
			void ShowPart(int32 Number, int32 Time, int32 Down, EDrawMode Mode = EDrawMode::Plain) const
			{
				const uint16 Animation = C.AnimationOf(O.SecondAnimation, Number);
				C.ShowFrame(O.X, O.Y + Down, 3, O.Direction, Mode, 0, C.FrameAt(Animation, Time % std::max(C.FrameCount(Animation), 1)), PartKey(Index, Number));
			}
			void ShowCopter() const { ShowPart(Copter, C.S.Steps / 3, 4 * Pixel); }

			/** It keeps out of reach, a hundred pixels at most and somewhat above. */
			void Follow() const
			{
				constexpr int32 SeesWithin = 0x4000;
				constexpr int32 ThrowsAfter = 0x46;
				constexpr int32 Push = 0x800;
				const FPlayer& P = C.Player(Victim());
				const int32 Across = (O.X - P.X) / Pixel;
				const int32 Down = (O.Y - P.Y) / Pixel;
				O.AccelerationX = Across > 100 ? -Push : Across < -100 ? Push : 0;
				O.AccelerationY = Down > 0 ? -Push : Down < -0x50 ? Push : 0;
				O.SpeedX = O.AccelerationX == 0 ? O.SpeedX * 31 / 32 : O.SpeedX + O.AccelerationX;
				O.SpeedY = O.AccelerationY == 0 ? O.SpeedY * 31 / 32 : O.SpeedY + O.AccelerationY;
				const int32 Most = (C.World.Difficulty + 1) * 2 * Pixel;
				O.SpeedX = std::clamp(O.SpeedX, -Most, Most);
				O.SpeedY = std::clamp(O.SpeedY, -Most, Most);
				O.X += O.SpeedX;
				O.Y += O.SpeedY;
				ShowCopter();
				ShowPart(Hangs, C.S.Steps / 10, 0);
				if (const int32 Seen = FindPlayer(C, Index, SeesWithin).Index; Seen >= 0)
				{
					LookAt(O, C.Player(Seen).X);
					if (++SinceThrow() > ThrowsAfter)
					{
						O.State = Chases;
						O.Counter = 0;
						Victim() = Seen;
						ChangeTo(C, O, O.SecondAnimation, Throws);
					}
				}
			}

			void Throw() const
			{
				constexpr int32 ThrowsAt = 0x0c;
				if (++O.Counter > 4)
				{
					O.Counter = 0;
					++O.AnimationStep;
					if (O.AnimationStep >= C.FrameCount(O.Animation))
					{
						O.State = ObjectState::Flies;
						ChangeTo(C, O, O.SecondAnimation, Hangs);
						SinceThrow() = 0;
					}
					if (O.AnimationStep == ThrowsAt)
					{
						const FLoadedFrame& Frame = C.Frame(C.FrameAt(O.Animation, ThrowsAt));
						const int32 Forward = O.Direction < 0 ? Frame.Gun.X - Frame.Hot.X : Frame.Hot.X - Frame.Gun.X;
						if (const int32 Added = AddObject(C, O.X + Forward * Pixel, O.Y + (Frame.Hot.Y - Frame.Gun.Y) * Pixel, Thing::Bomb, 0); Added > 0)
						{
							FObject& Bomb = C.Object(Added);
							Bomb.Animation = C.AnimationOf(O.SecondAnimation, BombAnimation);
							Bomb.SpeedX = O.Direction * Pixel;
							Bomb.SpeedY = -2 * Pixel;
							Bomb.State = ObjectState::Flies;
						}
					}
				}
				ShowCopter();
				C.ShowStep(O);
				C.Show(Index);
			}

			/** Shot down, it falls and goes on as a walking lizard. */
			void Fall() const
			{
				++O.Counter;
				O.Y += O.SpeedY;
				O.X += O.SpeedX;
				const FLoadedFrame& Frame = C.FrameOf(O);
				const int32 Middle = (Frame.Width / 2 + Frame.Hot.X) * (O.SpeedX < 0 ? -Pixel : Pixel);
				const int32 Feet = FeetOf(C, O);
				if (C.TestPoint(O.X + Middle, O.Y + Feet) == 0)
				{
					O.SpeedY += O.Y > C.S.WaterLevel ? C.S.Gravity / 4 : C.S.Gravity;
				}
				else
				{
					O.AccelerationY = 0;
					O.SpeedY = 0;
					O.State = WalksOn;
					O.Health = 1;
					O.AccelerationX = 0;
					Change(Walks);
					O.SpeedX = O.Direction * Pixel;
				}
				const int32 Front = (Frame.Hot.X + Frame.Width) * (O.SpeedX < 0 ? -Pixel : Pixel);
				const bool bGround = C.TestPoint(O.X + Front, O.Y + Feet) != 0;
				const bool bWall = C.TestPoint(O.X + Front, O.Y + Feet - 16 * Pixel) == 1;
				if (bWall || !bGround || C.S.LastEvent == Event::StopsEnemies)
				{
					O.SpeedX = -O.SpeedX;
					O.X += O.SpeedX;
				}
				ShowAtTime(C, O, C.S.Steps >> 3);
				C.Show(Index);
			}

			void StepInIce() const
			{
				Thaw(O);
				if (O.StateBefore == ObjectState::Walks || O.StateBefore == Wakes || O.StateBefore == ObjectState::Flies || O.StateBefore == Chases)
				{
					ShowPart(Copter, 0, 4 * Pixel, EDrawMode::Frozen);
				}
				ShowInIce(C, Index);
			}
		};
	}

	void StepFloatLizard(FStepContext& C, int32 Index)
	{
		constexpr int32 WakesWithin = 0x9000;
		const FFloatLizard It{C, Index, C.Object(Index)};
		FObject& O = It.O;
		switch (O.State)
		{
		case ObjectState::Starts:
			O.State = ObjectState::Walks;
			// The time and the switch an empty copter is to have.
			O.Own[6] = RideTimeOf(C, O);
			O.Own[7] = O.Maker == ObjectMaker::Level ? C.EventParameter(TileOf(O.X), TileOf(O.Y), 8, 1) : 1;
			break;
		case ObjectState::Walks:
		{
			// Only the first player wakes it.
			const int32 Across = (O.X - C.Player(0).X) / Pixel;
			const int32 Down = (O.Y - C.Player(0).Y) / Pixel;
			if (Down * Down + Across * Across < WakesWithin)
			{
				O.State = FFloatLizard::Wakes;
			}
			It.ShowCopter();
			It.Change(FFloatLizard::Hangs);
			ShowAtTime(C, O, C.S.Steps / 10 & 0xff);
			C.Show(Index);
			break;
		}
		case FFloatLizard::Wakes:
			O.State = ObjectState::Flies;
			It.Change(FFloatLizard::Hangs);
			[[fallthrough]];
		case ObjectState::Flies:
			It.Follow();
			break;
		case WalksOn:
			O.SpeedX = Lumbering(O, 7, Pixel);
			PlayLizardStep(C, O);
			Walk(C, Index);
			break;
		case ObjectState::Falls:
			It.Fall();
			break;
		case Chases:
			It.Throw();
			break;
		case ObjectState::Frozen:
			It.StepInIce();
			break;
		case ObjectState::HemmedIn:
			MarchInPlace(C, Index);
			break;
		default:
			StepAsUsual(C, Index);
			break;
		}
	}
}
