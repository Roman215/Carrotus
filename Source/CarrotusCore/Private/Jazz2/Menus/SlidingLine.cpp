#include "SlidingLine.h"

#include <utility>

namespace Carrotus::Jazz2
{
	std::optional<int32> FSlidingLine::Step(int32 Width)
	{
		constexpr int32 PicturesStanding = 0x47;
		constexpr int32 PicturesAway = 0x46;
		constexpr int32 FasterIn = 4;
		switch (Part)
		{
		case EPart::In:
			Way += ++Speed;
			if (const int32 Aside = Width - Way * FasterIn; Aside >= 0)
			{
				return Aside;
			}
			Part = EPart::Stands;
			Pictures = 0;
			return 0;
		case EPart::Stands:
			if (++Pictures >= PicturesStanding)
			{
				Part = EPart::Out;
				Way = 0;
				Speed = 0;
			}
			return 0;
		case EPart::Out:
			Way += ++Speed;
			if (Way > Width)
			{
				Part = EPart::Away;
				Pictures = 0;
			}
			return -Way;
		default:
			if (++Pictures >= PicturesAway)
			{
				Reset();
			}
			return std::nullopt;
		}
	}
}
