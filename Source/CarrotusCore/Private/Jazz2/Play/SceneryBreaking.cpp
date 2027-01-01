#include "Jazz2/Play/Objects.h"
#include "Jazz2/Play/Players.h"

#include <algorithm>

namespace Carrotus::Jazz2
{
	namespace
	{
		enum class EStrike : uint8
		{
			None,
			/** From above, or anywhere in a sugar rush. */
			Down,
			Ahead,
			Up,
		};

		EStrike StrikeOf(const FPlayer& P)
		{
			if (P.SugarRush != 0)
			{
				return EStrike::Down;
			}
			if ((P.Character == Character::Spaz && P.Special > 0x0a) || (P.Character == Character::Lori && P.Special > 1))
			{
				return EStrike::Ahead;
			}
			if (IsJazz(P.Character) && P.Special > 0x10)
			{
				return EStrike::Up;
			}
			return P.Stomp < FPlayer::NoStomp && P.SpeedY > 0x60000 ? EStrike::Down : EStrike::None;
		}

		bool IsBroken(FStepContext& C, const FPlayer& P, const FObject& Scenery, EStrike Strike, int32 X, int32 Y)
		{
			if (Scenery.Animation == C.AnimationOf(AnimationSet::Scenery, 1))
			{
				return std::abs(P.SpeedX) > 0x80000 || (std::abs(P.SpeedY) > 0x80000 && std::abs(X - Scenery.X) < 0x100000) || Strike != EStrike::None;
			}
			if (Scenery.Number != Thing::StompScenery)
			{
				return false;
			}
			const int32 Across = std::abs((X - Scenery.X) / Pixel);
			const int32 Down = (Y - Scenery.Y) / Pixel;
			return (Strike == EStrike::Ahead && std::abs(Down) < 0x14) || (Strike == EStrike::Up && Across < 0x1c && Down > 0) ||
				(Strike == EStrike::Down && Down < 0 && Across < 0x19);
		}
	}

	void BreakScenery(FStepContext& C, int32 Index, int32 X, int32 Y)
	{
		FPlayer& P = C.Player(Index);
		const EStrike Strike = StrikeOf(P);
		const int32 XBefore = P.X;
		const int32 YBefore = P.Y;
		P.X = X;
		P.Y = Y;
		for (int32 Each = 0; Each < C.S.ObjectEnd; ++Each)
		{
			FObject& O = C.Object(Each);
			if (O.Behaviour == EBehaviour::DestructibleScenery && O.State != 0x11 && CountSharedPixels(C.World.Bank, O, P) > 0 &&
				IsBroken(C, P, O, Strike, X, Y))
			{
				GivePoints(C, MakerOf(Index), Each);
				O.Health = -1;
				O.State = ObjectState::Defeated;
				StepBehaviour(C, Each);
			}
		}
		P.X = XBefore;
		P.Y = YBefore;
	}
}
