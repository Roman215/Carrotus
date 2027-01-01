#pragma once

#include "Foundation/Types.h"

#include <algorithm>

namespace Carrotus
{
	/** Which lines of a list are seen that may be longer than there is room: so many at once, the chosen one among them. */
	struct FLongList
	{
		int32 Count = 0;
		int32 Room = 0;
		int32 First = 0;

		int32 Seen() const { return std::min(Count, Room); }
		bool IsWhole() const { return Count <= Room; }
		bool Shows(int32 Line) const { return Line >= First && Line < First + Seen(); }
		bool HasAbove() const { return First > 0; }
		bool HasBelow() const { return First + Seen() < Count; }

		/** Goes as far as it has to for a line to be seen; whether it moved. A line that is none of the list changes nothing. */
		bool Follow(int32 Line)
		{
			if (Line < 0 || Line >= Count || Shows(Line))
			{
				return false;
			}
			First = Line < First ? Line : Line - Seen() + 1;
			return true;
		}
		/** A line has others above and below it, where there are some. */
		void PutInMiddle(int32 Line) { First = std::clamp(Line - Seen() / 2, 0, Count - Seen()); }
		/** The line as far above (-1) or below (1) as are seen at once. */
		int32 PageFrom(int32 Line, int32 Way) const { return std::clamp(std::min(Line, Count) + Way * Seen(), 0, Count - 1); }
	};
}
