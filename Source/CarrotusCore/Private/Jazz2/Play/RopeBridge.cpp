#include "Jazz2/Play/Objects.h"

#include <algorithm>
#include <array>

namespace Carrotus::Jazz2
{
	namespace
	{
		/** A bridge of planks which gives way under those who stand on it. */
		struct FBridge
		{
			FStepContext& C;
			int32 Index;
			FObject& O;

			/** In pixels: how long it is meant to be, how far it gives way in its middle, how long its planks make it. */
			int32& Length() const { return O.Own[2]; }
			int32& Sag() const { return O.Own[3]; }
			int32& PlankedLength() const { return O.Own[4]; }

			/** How far the bridge gives way under somebody. */
			int32 Under(int32 Place) const { return Sine((Place << 9) / Length()) * Sag(); }

			/** Shows the planks, each as low as LowAt says. */
			template <typename FLow>
			int32 ShowPlanks(const FLow& LowAt) const
			{
				int32 Place = 0;
				for (int32 Plank = 0, Each = 0; Place < Length(); ++Each)
				{
					O.Frame = C.FrameAt(O.Animation, Plank);
					const FLoadedFrame& Frame = C.FrameOf(O);
					C.ShowFrame((Place - Frame.Hot.X) * Pixel + O.X, O.Y + LowAt(Place), 3, O.Direction, EDrawMode::Plain, 0, O.Frame, PartKey(Index, Each));
					Place += Frame.Width;
					if (++Plank >= C.FrameCount(O.Animation))
					{
						Plank = 0;
					}
				}
				return Place;
			}

			void Carry(FPlayer& P, int32 Low) const
			{
				constexpr int32 Feet = 24 * Pixel;
				P.Y = O.Y - Feet + Low;
				P.StandsOn = Index;
				P.StandsHow = 1;
				P.PushX = 0;
				P.PushY = 0;
				P.Stomp = std::max(P.Stomp, 0x32);
			}
		};
	}

	void StepBridge(FStepContext& C, int32 Index)
	{
		FObject& O = C.Object(Index);
		const FBridge It{C, Index, O};
		if (O.State == ObjectState::Starts)
		{
			constexpr uint8 Hangs = 0x0c;
			constexpr int32 Kinds = 7;
			constexpr int32 UsualStiffness = 4;
			const int32 TileX = TileOf(O.X);
			const int32 TileY = TileOf(O.Y);
			O.State = Hangs;
			It.Length() = C.EventParameter(TileX, TileY, 0, 4) * TileSize;
			O.Animation = C.AnimationOf(AnimationSet::Bridge, C.EventParameter(TileX, TileY, 4, 3) % Kinds);
			const int32 Stiffness = C.EventParameter(TileX, TileY, 7, 4);
			It.PlankedLength() = It.Length() + 1;
			It.Sag() = It.Length() / (Stiffness == 0 ? UsualStiffness : Stiffness);
			O.X -= 16 * Pixel;
			O.Y -= C.World.RiseOfBridges * Pixel;
		}
		struct FWalker
		{
			int32 Player;
			int32 Place;
		};
		std::array<FWalker, MostPlayers> Walkers;
		std::size_t Count = 0;
		for (int32 Each = 0; Each < MostPlayers; ++Each)
		{
			FPlayer& P = C.Player(Each);
			if (!P.bPlays)
			{
				continue;
			}
			const int32 Across = (P.X - O.X) / Pixel;
			const int32 Down = (P.Y - O.Y) / Pixel;
			// A player's own level can have one without a length, on which nobody can stand.
			if (It.Length() > 0 && Across >= 0 && Across <= It.Length() && Down >= -0x17 && Down < It.Sag() && P.SpeedY >= -0xffff)
			{
				Walkers[Count++] = {.Player = Each, .Place = Across};
			}
			else if (P.StandsOn == Index)
			{
				P.StandsOn = 0;
				P.StandsHow = 0;
				P.PushX = 0;
				P.PushY = 0;
			}
		}
		if (Count == 0)
		{
			It.PlankedLength() = It.ShowPlanks([](int32) { return 0; });
			return;
		}
		int32 First = Walkers[0].Place;
		int32 Last = Walkers[0].Place;
		for (std::size_t Each = 1; Each < Count; ++Each)
		{
			First = std::min(First, Walkers[Each].Place);
			Last = std::max(Last, Walkers[Each].Place);
		}
		// Straight between the first and the last who stand on it, and in curves from there to its ends.
		const int32 LowFirst = It.Under(First);
		const int32 LowLast = It.Under(Last);
		const auto Between = [&](int32 Place)
		{
			return Last == First ? LowFirst : Wrapped(int64{Place - First} * (LowLast - LowFirst)) / (Last - First) + LowFirst;
		};
		for (std::size_t Each = 0; Each < Count; ++Each)
		{
			const auto [Player, Place] = Walkers[Each];
			It.Carry(C.Player(Player), First < Place && Place < Last ? Between(Place) : It.Under(Place));
		}
		It.ShowPlanks([&](int32 Place)
		{
			if (Place < First)
			{
				return Sine((Place << 8) / First) * (LowFirst / Pixel);
			}
			if (Place > Last || Count == 1)
			{
				return Sine((Place - Last) * 0x100 / (It.PlankedLength() - Last) + 0x100) * (LowLast / Pixel);
			}
			return Between(Place);
		});
	}
}
