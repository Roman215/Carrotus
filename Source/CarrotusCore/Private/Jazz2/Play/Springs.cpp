#include "Jazz2/Play/Objects.h"
#include "Jazz2/Play/Players.h"

#include <algorithm>

namespace Carrotus::Jazz2
{
	namespace
	{
		/** What throws up or aside whoever touches it. */
		struct FSpring
		{
			FStepContext& C;
			int32 Index;
			FObject& O;

			/** Who set it off: an object, or a player as makers are numbered. */
			int32& SetOffBy() const { return O.Own[1]; }
			/** Whether the speed across and that upwards of who touches it stay as they are. */
			int32& Keeps() const { return O.Own[2]; }
			/** The steps between two times, and those since the last. */
			int32& Rest() const { return O.Own[3]; }
			int32& Since() const { return O.Own[4]; }
			int32& RestsAtX() const { return O.Own[5]; }
			int32& RestsAtY() const { return O.Own[6]; }
		};

		constexpr int32 KeepsX = 1;
		constexpr int32 KeepsY = 2;
		constexpr int32 SideSound = 0x1bc;
		constexpr int32 DownSound = 0x1bb;

		/** Those on the ceiling have pictures of their own. */
		void Hang(const FSpring& It)
		{
			constexpr int32 Red = 4;
			constexpr int32 Blue = 2;
			constexpr int32 Green = 3;
			FObject& O = It.O;
			O.Y -= 4 * Pixel;
			O.SpeedY = -O.SpeedY;
			const int32 Shown = O.Number == Thing::RedSpring ? Red : O.Number == Thing::BlueSpring ? Blue : Green;
			O.Animation = It.C.AnimationOf(AnimationSet::Spring, Shown);
		}

		void StartSpring(const FSpring& It)
		{
			FStepContext& C = It.C;
			FObject& O = It.O;
			if (O.Maker != ObjectMaker::Level)
			{
				It.Since() = 0;
				It.Rest() = 0;
				PutOnGround(C, It.Index);
			}
			else
			{
				const int32 TileX = TileOf(O.X);
				const int32 TileY = TileOf(O.Y);
				It.Keeps() = C.EventParameter(TileX, TileY, 1, 2);
				if (O.SpeedY != 0 && O.SpeedX == 0)
				{
					if (C.EventParameter(TileX, TileY, 0, 1) == 0)
					{
						PutOnGround(C, It.Index);
					}
					else
					{
						Hang(It);
					}
				}
				if (O.SpeedX != 0 && O.SpeedY == 0)
				{
					const bool bLeft = C.TestPoint(O.X - TileUnits, O.Y) != 0;
					const bool bRight = C.TestPoint(O.X + TileUnits, O.Y) != 0;
					if (bRight && !bLeft)
					{
						O.Direction = -1;
						O.SpeedX = -O.SpeedX;
					}
				}
				if (C.World.IsVersus() && C.World.Mode != EGameMode::CaptureTheFlag)
				{
					It.Rest() = C.EventParameter(TileX, TileY, 3, 4) * 70;
					It.Since() = It.Rest();
				}
			}
			It.RestsAtX() = O.X;
			It.RestsAtY() = O.Y;
			O.State = ObjectState::Walks;
			It.SetOffBy() = 0;
		}

		void ShowFirst(const FSpring& It)
		{
			It.O.Frame = It.C.FrameAt(It.O.Animation, 0);
			It.C.Show(It.Index);
		}

		/** A spring that rests draws back into the wall and comes out again when it is ready. */
		void WaitAsSpring(const FSpring& It)
		{
			constexpr int32 Stride = 0x8000;
			constexpr int32 DrawsBack = 16 * Pixel;
			FObject& O = It.O;
			const auto Towards = [](int32 From, int32 To) { return To < From ? From - Stride : To > From ? From + Stride : To; };
			++It.Since();
			if (It.Since() >= It.Rest())
			{
				if (O.Maker >= ObjectMaker::Level)
				{
					O.X = Towards(O.X, It.RestsAtX());
					O.Y = Towards(O.Y, It.RestsAtY());
				}
			}
			else
			{
				if (O.SpeedY < 0 && O.Y < It.RestsAtY() + DrawsBack)
				{
					O.Y += Stride;
				}
				else if (O.SpeedY > 0 && O.Y > It.RestsAtY() - DrawsBack)
				{
					O.Y -= Stride;
				}
				if (O.SpeedX < 0 && O.X < It.RestsAtX() + DrawsBack)
				{
					O.X += Stride;
				}
				else if (O.SpeedX > 0 && O.X > It.RestsAtX() - DrawsBack)
				{
					O.X -= Stride;
				}
			}
			ShowFirst(It);
		}

		void ThrowObject(const FSpring& It)
		{
			FObject& O = It.O;
			FObject& Thrown = It.C.Object(It.SetOffBy());
			Thrown.SpeedY = O.SpeedY / 2;
			Thrown.SpeedX = O.SpeedX / 2;
			Thrown.Direction = Thrown.SpeedX < 0 ? -1 : 1;
			It.C.PlaySoundAt(O, O.SpeedY < 1 ? SideSound : DownSound);
		}

		void ThrowPlayer(const FSpring& It)
		{
			constexpr int32 UpSound = 0xa3;
			constexpr int32 SpazSound = 0x1ba;
			constexpr int32 NoStomp = 0x32;
			constexpr int32 EndsStomp = 0x27;
			constexpr int32 NoDash = -0x5a;
			constexpr int32 FirstSpring = 0x10000;
			FStepContext& C = It.C;
			FObject& O = It.O;
			FPlayer& P = C.Player(It.SetOffBy() - ObjectMaker::FirstPlayer);
			It.Since() = 0;
			P.IdleTime = 0;
			if (O.SpeedY != 0 || (It.Keeps() & KeepsY) == 0)
			{
				P.SpeedY = O.SpeedY;
				if (P.SpeedY < 1)
				{
					P.Stomp = NoStomp;
				}
				else if (P.Stomp > NoStomp)
				{
					P.Stomp = EndsStomp;
				}
			}
			if (O.SpeedX != 0 || (It.Keeps() & KeepsX) == 0)
			{
				P.SpeedX = O.SpeedX;
				if (P.SpeedX != 0)
				{
					P.Dash = NoDash;
					P.Helpless = 1;
					P.AccelerationX = P.SpeedX / 32;
					P.Direction = P.SpeedX < 0 ? -1 : 1;
				}
			}
			P.bDoubleJumped = false;
			if (O.SpeedY == 0)
			{
				C.PlaySoundAt(O, SideSound);
				return;
			}
			if (P.Spring != It.Index + FirstSpring)
			{
				C.PlaySoundAt(O, O.SpeedY >= 1 ? DownSound : O.SpeedX == 0 ? UpSound : SideSound);
				if (P.Character == Character::Spaz)
				{
					C.PlaySoundAt(P.X, P.Y, SpazSound);
				}
			}
			P.Spring = It.Index + FirstSpring;
			P.SpringStep = C.S.Steps;
		}

		void Release(const FSpring& It)
		{
			FObject& O = It.O;
			if (O.Frozen != 0 || It.C.S.LevelEnd != ELevelEnd::NotYet)
			{
				O.State = O.Frozen != 0 ? ObjectState::Frozen : ObjectState::Walks;
				if (O.Frozen != 0)
				{
					O.StateBefore = ObjectState::Walks;
				}
				It.SetOffBy() = 0;
				ShowFirst(It);
				return;
			}
			if (It.SetOffBy() > 0)
			{
				if (It.SetOffBy() < ObjectMaker::FirstPlayer)
				{
					ThrowObject(It);
				}
				else
				{
					ThrowPlayer(It);
				}
				It.SetOffBy() = 0;
				O.AnimationStep = 0;
			}
			if ((It.C.S.Steps & 3) == 0)
			{
				++O.AnimationStep;
			}
			if (O.AnimationStep >= It.C.FrameCount(O.Animation))
			{
				O.State = ObjectState::Walks;
				O.AnimationStep = 0;
			}
			It.C.ShowStep(O);
			It.C.Show(It.Index);
		}
	}

	void StepSpring(FStepContext& C, int32 Index)
	{
		constexpr uint8 SetOff = 0x0f;
		const FSpring It{C, Index, C.Object(Index)};
		FObject& O = It.O;
		if (It.Since() < It.Rest())
		{
			++It.Since();
		}
		switch (O.State)
		{
		case ObjectState::Starts:
			StartSpring(It);
			break;
		case ObjectState::Walks:
			WaitAsSpring(It);
			break;
		case ObjectState::Defeated:
			Defeat(C, Index);
			break;
		case ObjectState::FallsAsleep:
			PutToSleep(C, Index);
			break;
		case SetOff:
			Release(It);
			break;
		case ObjectState::Frozen:
			Thaw(O);
			C.Show(Index);
			break;
		default:
			break;
		}
	}

	namespace
	{
		constexpr uint8 Strikes = 9;

		/** The ball on a paddle rolls down the slope, or is struck away if the player has just jumped. */
		void MeetPaddle(FStepContext& C, int32 Index, FPlayer& P)
		{
			constexpr int32 Tip = 5 * Pixel;
			constexpr int32 Length = 0x35;
			constexpr int32 Rise = 0x10;
			constexpr int32 StrikeSound = 0x84;
			FObject& O = C.Object(Index);
			const FLoadedFrame& Frame = C.FrameOf(O);
			const bool bLeft = O.Number == Thing::LeftPaddle;
			const int32 Left = O.X + Frame.Hot.X * Pixel - (bLeft ? 0 : Tip);
			const int32 Right = O.X + (Frame.Width + Frame.Hot.X) * Pixel + (bLeft ? Tip : 0);
			const int32 Top = O.Y + (Frame.Hot.Y - Rise) * Pixel;
			const int32 Bottom = O.Y + (Frame.Height + 6 + Frame.Hot.Y) * Pixel;
			if (P.X <= Left || P.X >= Right || P.Y <= Top || P.Y >= Bottom)
			{
				if (P.StandsOn == Index)
				{
					P.StandsOn = 0;
					P.StandsHow = 0;
				}
				return;
			}
			const int32 Surface = Wrapped(static_cast<int64>(bLeft ? P.X - Left : Right - P.X) * Rise) / Length + Top;
			if (P.Y <= Surface - 8 * Pixel)
			{
				return;
			}
			P.Y = Surface;
			P.StandsOn = Index;
			P.StandsHow = 4;
			P.Whirling = 10;
			if (P.SinceJump >= 3)
			{
				return;
			}
			O.State = Strikes;
			P.AccelerationY = 0;
			P.Weightless = 6;
			P.StandsOn = 0;
			P.StandsHow = 0;
			P.Helpless = 5;
			P.Whirling = 0x23;
			const int32 Across = P.X - O.X;
			if (bLeft ? Across > 0 : Across < 0)
			{
				P.SpeedX = Across / 32 + (bLeft ? 0x4000 : -0x4000);
				P.SpeedY = bLeft ? -Across : Across;
				C.PlaySoundAt(O, StrikeSound);
			}
			else
			{
				P.SpeedY = -4 * Pixel;
				P.SpeedX = bLeft ? Across / 2 : -(Across / 2);
			}
		}
	}

	void StepPinballPaddle(FStepContext& C, int32 Index)
	{
		FObject& O = C.Object(Index);
		switch (O.State)
		{
		case ObjectState::Walks:
			O.AnimationStep = 0;
			C.ShowStep(O);
			break;
		case Strikes:
			++O.Counter;
			if ((O.Counter & 3) == 0)
			{
				++O.AnimationStep;
			}
			if (O.AnimationStep >= C.FrameCount(O.Animation))
			{
				O.State = ObjectState::Walks;
				O.AnimationStep = static_cast<int8>(C.FrameCount(O.Animation) - 1);
			}
			C.ShowStep(O);
			break;
		case ObjectState::Frozen:
			if (O.Frozen != 0 && --O.Frozen == 0)
			{
				O.State = O.StateBefore;
			}
			break;
		default:
			O.State = ObjectState::Walks;
			break;
		}
		C.Show(Index);
		if (O.State == ObjectState::Starts)
		{
			return;
		}
		C.ShowStep(O);
		for (FPlayer& P : C.S.Players)
		{
			if (P.bPlays)
			{
				MeetPaddle(C, Index, P);
			}
		}
	}

	void StepPinballBump(FStepContext& C, int32 Index)
	{
		constexpr uint8 Bumped = 0x10;
		constexpr int32 BumpSound = 0x16a;
		FObject& O = C.Object(Index);
		if (O.State == ObjectState::Starts)
		{
			O.State = ObjectState::Walks;
		}
		if (O.Frozen != 0)
		{
			--O.Frozen;
		}
		if (O.State == ObjectState::Walks)
		{
			O.AnimationStep = 0;
			C.ShowStep(O);
			O.Counter = 0;
		}
		else if (O.State == Bumped)
		{
			O.Counter = 1;
			O.AnimationStep = 1;
			O.LightType = 3;
			O.Light = 0x12;
			if (O.Number == Thing::CarrotBump && (C.Random() & 3) == 3)
			{
				AddObject(C, O.X, O.Y, Thing::Carrot, 0);
			}
			FPlayer& P = C.Player(O.Own[2]);
			const int32 Less = O.Frozen == 0 ? 4 : 8;
			P.SpeedX = (P.X - O.X) / Less;
			P.SpeedY = (P.Y - O.Y) / Less;
			P.Spring = 0;
			P.Whirling = 0x23;
			C.ShowStep(O);
			O.State = Strikes;
			C.PlaySoundAt(O, BumpSound);
		}
		else if (O.State == Strikes)
		{
			++O.Counter;
			if ((O.Counter & 3) == 0)
			{
				++O.AnimationStep;
			}
			if (--O.Light < 2)
			{
				O.Light = 0;
				O.LightType = 0;
			}
			if (O.AnimationStep >= C.FrameCount(O.Animation))
			{
				O.State = ObjectState::Walks;
				O.AnimationStep = static_cast<int8>(C.FrameCount(O.Animation) - 1);
			}
			C.ShowStep(O);
		}
		C.Show(Index);
	}
}
