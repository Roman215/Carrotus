#pragma once

#include "Jazz2/Play/Objects.h"

namespace Carrotus::Jazz2
{
	/** What a player can hang from or sit on for a while: copters and the second cat. */
	struct FRide
	{
		static constexpr uint8 IsLeft = 0x11;
		static constexpr uint8 IsRidden = 0x1d;
		/** The time an empty one still flies, and how long before its end it flickers. */
		static constexpr int32 EmptyTime = 0x118;
		static constexpr int32 FlickerTime = 0x46;

		FStepContext& C;
		FObject& O;

		/** ObjectMaker::FirstPlayer and the player's number, or less for nobody. */
		int32& Rider() const { return O.Own[2]; }
		int32& Time() const { return O.Own[5]; }
		/** Steps the jump button must be up before it counts as letting go. */
		int32& Grace() const { return O.Own[7]; }

		bool HasRider() const { return Rider() >= ObjectMaker::FirstPlayer; }
		FPlayer& Player() const { return C.Player(Rider() - ObjectMaker::FirstPlayer); }
		void DropRider() const
		{
			Player().Riding = FPlayer::RidesNothing;
			Rider() = 0;
		}
		/** Whether the time is over or the rider lets go. */
		bool IsOver() const
		{
			const int32 SinceJump = Player().SinceJump;
			if (Grace() != 0 && SinceJump > 0)
			{
				--Grace();
			}
			return O.Counter > Time() || (Grace() == 0 && SinceJump == 0);
		}
		void ShowBefore(int32 Index, int32 End) const
		{
			if (O.Counter <= End - FlickerTime || (C.S.Steps & 1) == 0)
			{
				C.Show(Index);
			}
		}
	};
}
