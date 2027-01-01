#pragma once

#include "Presentation/Frame.h"

#include <cstdlib>
#include <vector>

namespace Carrotus
{
	/** What went further than this in a step did not move there: it was put there. */
	inline bool IsStepAway(int32 A, int32 B, int32 PartsOfPixel)
	{
		constexpr int32 Farthest = 64;
		return std::abs(int64{A} - B) <= int64{Farthest} * PartsOfPixel;
	}

	/** The things of a step that move, to be found by their layer and key in the next one: a table that keeps its room from frame to frame. */
	class FThingsByKey
	{
	public:
		/** The frame has to stay as it is for as long as things are looked for. */
		CARROTUSCORE_API void Fill(const FFrame& Frame);
		void Clear() { Entries.clear(); }
		/** Where a thing of the next step moved on from; nothing for one without a key, one that is new and one that was put where it is. */
		CARROTUSCORE_API const FFrameItem* Before(const FFrameItem& Item) const;

	private:
		struct FEntry
		{
			uint64 Key = 0;
			const FFrameItem* Item = nullptr;
		};

		static uint64 KeyOf(const FFrameItem& Item) { return uint64{Item.Layer} << 32 | Item.Key; }
		/** The entry with this key, or the free one it would take. */
		std::size_t PlaceOf(uint64 Key) const;

		/** As many as a power of two, at least half of them free. */
		std::vector<FEntry> Entries;
		int32 PartsOfPixel = 1;
	};
}
