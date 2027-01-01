#include "Jazz2/Play/Objects.h"

#include <algorithm>

namespace Carrotus::Jazz2
{
	namespace
	{
		/** A platform or a ball with spikes at the end of a chain, which turns round, swings by itself or hangs loose. */
		struct FPlatform
		{
			static constexpr uint8 Turns = 0x10;
			static constexpr uint8 HangsLoose = 0x12;

			FStepContext& C;
			int32 Index;
			FObject& O;

			int32& FirstAngle() const { return O.Own[2]; }
			int32& TurnSpeed() const { return O.Own[3]; }
			int32& Links() const { return O.Own[4]; }
			int32& Swings() const { return O.Own[5]; }
			/** What the loose one swings by; the same place. */
			int32& SwingSpeed() const { return O.Own[5]; }
			int32& Angle() const { return O.Own[6]; }
			/** The angle between two links. */
			int32& Bend() const { return O.Own[7]; }

			void Start() const
			{
				const int32 TileX = TileOf(O.X);
				const int32 TileY = TileOf(O.Y);
				TurnSpeed() = C.EventParameter(TileX, TileY, 2, -6);
				Links() = C.EventParameter(TileX, TileY, 8, 4);
				O.AnimationStep = 0;
				C.ShowStep(O);
				if (TurnSpeed() == 0)
				{
					O.State = HangsLoose;
					Angle() = 0;
					O.Counter = 0;
					return;
				}
				if (C.EventParameter(TileX, TileY, 0x0c, 1) != 0)
				{
					Swings() = 1;
				}
				O.State = Turns;
				FirstAngle() = C.EventParameter(TileX, TileY, 0, 2) * 0x100;
				Bend() = TurnSpeed();
				O.Counter = C.S.Steps;
				Angle() = TurnSpeed() * C.S.Steps + FirstAngle();
			}

			/** The angle its end is at in this step. */
			int32 Turn() const
			{
				const int32 Before = Angle();
				Bend() = TurnSpeed();
				++O.Counter;
				Angle() = O.Counter * TurnSpeed() + FirstAngle();
				return Swings() == 1 ? Sine(Angle()) / 0x100 + 0x400 : Before;
			}

			int32 Swing() const
			{
				constexpr int32 Circle = 0x40000;
				constexpr int32 LeftFrom = 0x1ff00;
				constexpr int32 Drag = 0x20;
				constexpr int32 Fastest = 0xc00;
				const int32 Before = Angle();
				O.Counter &= Circle - 1;
				const int32 Place = O.Counter;
				int32 Pull = Place >> 8;
				if (Place > LeftFrom)
				{
					Pull -= Circle >> 8;
				}
				if (SwingSpeed() > Drag && Pull > 0)
				{
					Pull += Drag;
				}
				else if (SwingSpeed() < -Drag && Pull < 0)
				{
					Pull -= Drag;
				}
				SwingSpeed() = std::clamp(SwingSpeed() - Pull, -Fastest, Fastest);
				Bend() = SwingSpeed() / 0x100;
				if ((Place < 0x100 || Place > Circle - 0x100) && std::abs(SwingSpeed()) < Drag)
				{
					SwingSpeed() = 0;
					O.Counter = 0;
				}
				O.Counter += SwingSpeed();
				Angle() = O.Counter / 0x100;
				return Before;
			}

			int32 Melt() const
			{
				const int32 Before = Angle();
				if (--O.Frozen == 0)
				{
					if (TurnSpeed() == 0)
					{
						O.State = HangsLoose;
						Angle() = O.Counter / 0x100;
					}
					else
					{
						// One that swung by itself gets a state nobody knows, and never moves again.
						O.State = C.EventParameter(TileOf(O.X), TileOf(O.Y), 0x0c, 1) != 0 ? ObjectState::Flies : Turns;
					}
				}
				return Before;
			}

			/** Goes along the chain from its hook to the end at an angle. Each link's place goes to Visit, and the end's is left behind. */
			template <typename FVisit>
			void EachLink(int32 At, const FVisit& Visit) const
			{
				const int32 Link = C.FrameAt(O.LastAnimation, 0);
				const int32 Width = C.Frame(Link).Width;
				int32 Way = At + Links() * Bend();
				int32 Radius = 0;
				for (int32 Each = 0; Each < Links(); ++Each)
				{
					const int32 X = Sine(Way) * Radius + O.HomeX;
					const int32 Y = Cosine(Way) * Radius + O.HomeY;
					C.ShowFrame(X, Y, 3, 1, O.Frozen == 0 ? EDrawMode::Plain : EDrawMode::Frozen, 0, Link, PartKey(Index, Each));
					Visit(X, Y, Way);
					Way -= Bend();
					Radius += Width - 1;
				}
				const int32 X = Sine(Way) * Radius + O.HomeX;
				const int32 Y = Cosine(Way) * Radius + O.HomeY;
				O.SpeedX = X - O.X;
				O.X = X;
				O.SpeedY = Y - O.Y;
				O.Y = Y;
			}

			void FallApart() const
			{
				constexpr uint8 FliesOff = 0x10;
				constexpr int32 FliesAside = 0x2000;
				EachLink(Angle(), [this](int32 X, int32 Y, int32 Way)
				{
					if (const int32 Added = AddObject(C, X, Y, Thing::Splinter, 0); Added > 0)
					{
						FObject& Link = C.Object(Added);
						Link.Animation = O.LastAnimation;
						Link.State = FliesOff;
						Link.SpeedX = (Way & 0x3ff) < 0x201 ? -FliesAside : FliesAside;
					}
				});
				O.SpeedX = 0;
				O.SpeedY = 0;
				C.Show(Index);
				O.Class = ObjectClass::Scrap;
				O.Traits = ObjectTrait::HasOwnHits;
				O.Health = 10;
				O.State = FliesOff;
				O.Behaviour = EBehaviour::IceShard;
			}

			void CarryPlayers() const
			{
				constexpr int32 Feet = 24 * Pixel;
				const int32 Half = C.FrameOf(O).Width / 2;
				for (FPlayer& P : C.S.Players)
				{
					if (!P.bPlays)
					{
						continue;
					}
					const int32 Across = (P.X - O.X) / Pixel;
					const int32 Down = (P.Y - O.Y) / Pixel;
					const bool bAbove = Across > -Half && Across < Half;
					if (P.StandsOn == Index)
					{
						if (bAbove && Down > -0x1c && Down < 0)
						{
							P.Stomp = 0x78;
							P.StandsY = -Feet;
						}
						else
						{
							P.StandsOn = 0;
							P.StandsHow = 0;
						}
					}
					else if (bAbove && Down >= -0x1b && Down <= -0x15 && P.SpeedY > O.SpeedY - Pixel)
					{
						P.Stomp = 0x78;
						P.StandsY = -Feet;
						P.StandsX = P.X - O.X;
						P.StandsOn = Index;
						P.StandsHow = 2;
					}
					else
					{
						continue;
					}
					P.PushX = 0;
					P.PushY = 0;
				}
			}

			void LetPlayersGo() const
			{
				for (FPlayer& P : C.S.Players)
				{
					if (P.bPlays && P.StandsOn == Index)
					{
						P.StandsOn = 0;
						P.StandsHow = 0;
						P.PushX = 0;
						P.PushY = 0;
					}
				}
			}
		};
	}

	void StepPlatform(FStepContext& C, int32 Index)
	{
		const FPlatform It{C, Index, C.Object(Index)};
		int32 At = 0;
		switch (It.O.State)
		{
		case ObjectState::Starts:
			It.Start();
			break;
		case ObjectState::Defeated:
			It.LetPlayersGo();
			It.FallApart();
			return;
		case ObjectState::FallsAsleep:
			It.LetPlayersGo();
			PutToSleep(C, Index);
			return;
		case FPlatform::Turns:
			At = It.Turn();
			break;
		case FPlatform::HangsLoose:
			At = It.Swing();
			break;
		case ObjectState::Frozen:
			At = It.Melt();
			break;
		default:
			break;
		}
		It.EachLink(At, [](int32, int32, int32) {});
		C.Show(Index);
		if (It.O.Number != Thing::SpikeBall)
		{
			It.CarryPlayers();
		}
	}
}
