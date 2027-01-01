#pragma once

#include "Foundation/Types.h"

#include <optional>

namespace Carrotus::Jazz2
{
	/** Something the player is told at the foot of a page: it slides in ever faster, stands for a while, slides out and comes again. */
	class FSlidingLine
	{
	public:
		/** How far right of where it stands it is in the next picture, on a screen so wide; nothing while it is away. */
		std::optional<int32> Step(int32 Width);
		void Reset() { *this = {}; }

	private:
		enum class EPart : uint8
		{
			In,
			Stands,
			Out,
			Away,
		};

		EPart Part = EPart::In;
		int32 Way = 1;
		int32 Speed = 0;
		int32 Pictures = 0;
	};
}
