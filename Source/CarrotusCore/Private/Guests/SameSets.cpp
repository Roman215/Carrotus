#include "SameSets.h"

#include <algorithm>

namespace Carrotus::Guests
{
	namespace
	{
		int32 FirstFrameOf(const Jazz2::FAnimationBank& Bank, int32 Set)
		{
			const Jazz2::FLoadedAnimation& Animation = Bank.Animation(Bank.First(Set));
			return Animation.EndOfSet - static_cast<int32>(Bank.SetOf(Bank.Frame(Animation.EndOfSet - 1)).Sprites.size());
		}
	}

	FSameSets::FSameSets(const Jazz2::FAnimationBank& From, const Jazz2::FAnimationBank& To)
		: Frames(static_cast<std::size_t>(From.FrameCount())), Animations(static_cast<std::size_t>(From.AnimationCount()))
	{
		for (int32 Set = 0; Set < Jazz2::FAnimationBank::MostSets; ++Set)
		{
			const int32 Count = std::min(From.CountIn(Set), To.CountIn(Set));
			if (Count == 0)
			{
				continue;
			}
			const int32 End = From.Animation(From.First(Set)).EndOfSet;
			const int32 First = FirstFrameOf(From, Set);
			const int32 FirstThere = FirstFrameOf(To, Set);
			for (int32 Frame = First; Frame < End; ++Frame)
			{
				Frames[static_cast<std::size_t>(Frame)] = Frame - First + FirstThere;
			}
			for (int32 Number = 0; Number < Count; ++Number)
			{
				Animations[static_cast<std::size_t>(From.First(Set) + Number)] = To.First(Set) + Number;
			}
		}
	}
}
