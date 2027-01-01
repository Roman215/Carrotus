#include "Jazz2/Play/Objects.h"

#include <algorithm>

namespace Carrotus::Jazz2
{
	namespace
	{
		/** It turns towards the view and away from it, larger the nearer it is. */
		struct FSpikeBall
		{
			enum ELook : int32
			{
				/** Tilted by a quarter of the circle. */
				Tilted = 1,
				FadesFarAway = 2,
			};
			/** 256 is as far away as the player. */
			struct FSpot
			{
				int32 Y = 0;
				int32 Size = 0;
			};

			FStepContext& C;
			int32 Index;
			FObject& O;

			int32& Phase() const { return O.Own[2]; }
			int32& Links() const { return O.Own[4]; }
			int32& Look() const { return O.Own[5]; }
			int32& Turned() const { return O.Own[6]; }
			int32& Speed() const { return O.Own[7]; }

			int32 Parameter(int32 Shift, int32 Bits) const { return C.EventParameter(TileOf(O.X), TileOf(O.Y), Shift, Bits); }

			void Begin() const
			{
				Speed() = Parameter(2, -6);
				Links() = Parameter(8, 4);
				O.AnimationStep = 0;
				C.ShowStep(O);
				Look() |= (Parameter(0xc, 1) != 0 ? Tilted : 0) | (Parameter(0xd, 1) != 0 ? FadesFarAway : 0);
				O.State = ObjectState::Settles;
				O.Counter = C.S.Steps;
				Phase() = Parameter(0, 2) << 8;
				Turned() = Wrapped(int64{Speed()} * O.Counter + Phase());
			}

			FSpot SpotAt(int32 Angle, int32 Radius) const
			{
				const int32 Away = Wrapped(int64{Sine(Angle)} * Radius + 0x80 * Pixel) / Pixel;
				const int32 Size = Away == 0 ? 1 : Away;
				return {Wrapped(int64{Cosine(Angle)} * Radius * 0x80) / Size + O.HomeY, Size};
			}
			void ShowAt(int32 X, const FSpot& Spot, int32 Layer, int32 Frame, int32 Part) const
			{
				const int32 Variant = Layer == InFront && (Look() & FadesFarAway) != 0 ? (0x100 - Spot.Size) / 4 : 0;
				C.ShowTurned(Index, X, Spot.Y, Layer, 0, Spot.Size / 2, Frame, Variant).Key = PartKey(Index, Part);
			}

			static constexpr int32 InFront = 3;
			static constexpr int32 Behind = 2;

			void Show() const
			{
				constexpr int32 MeetsFrom = 0x6d;
				constexpr int32 MeetsUntil = 0x94;
				const int32 Ball = C.FrameAt(O.Animation, 0);
				const int32 Link = C.FrameAt(O.LastAnimation, 0);
				const int32 Length = C.Frame(Link).Width - 1;
				const int32 Angle = (Look() & Tilted) != 0 ? Sine(Turned()) / 0x100 + 0x400 : Turned() & 0x3ff;
				const FSpot End = SpotAt(Angle, Links() * Length);
				O.Y = End.Y;
				if ((Turned() & 0x3ff) < 0x200)
				{
					ShowAt(O.X, End, InFront, Ball, 0);
					for (int32 Each = Links(); Each >= 0; --Each)
					{
						ShowAt(O.HomeX, SpotAt(Angle, Each * Length), InFront, Link, Each + 1);
					}
				}
				else
				{
					for (int32 Each = 0; Each < Links(); ++Each)
					{
						ShowAt(O.HomeX, SpotAt(Angle, Each * Length), Behind, Link, Each + 1);
					}
					ShowAt(O.X, End, Behind, Ball, 0);
				}
				O.Frame = End.Size >= MeetsFrom && End.Size < MeetsUntil ? Ball : 0;
			}
		};
	}

	void StepSpikeBall(FStepContext& C, int32 Index)
	{
		const FSpikeBall It{C, Index, C.Object(Index)};
		FObject& O = It.O;
		switch (O.State)
		{
		case ObjectState::Starts:
			It.Begin();
			break;
		case ObjectState::Defeated:
			Defeat(C, Index);
			return;
		case ObjectState::FallsAsleep:
			PutToSleep(C, Index);
			return;
		case ObjectState::Settles:
			++O.Counter;
			It.Turned() = Wrapped(int64{It.Turned()} + It.Speed());
			break;
		case ObjectState::Frozen:
			O.Frozen = 0;
			O.State = It.Parameter(0xc, 1) != 0 ? ObjectState::Flies : ObjectState::Settles;
			break;
		default:
			break;
		}
		It.Show();
	}
}
