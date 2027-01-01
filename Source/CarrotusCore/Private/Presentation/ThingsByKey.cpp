#include "Presentation/ThingsByKey.h"

#include <algorithm>
#include <bit>

namespace Carrotus
{
	std::size_t FThingsByKey::PlaceOf(uint64 Key) const
	{
		// Neighbouring keys end up far from each other.
		constexpr uint64 Spread = 0x9e3779b97f4a7c15;
		const std::size_t Last = Entries.size() - 1;
		std::size_t Place = static_cast<std::size_t>(Key * Spread >> 32) & Last;
		while (Entries[Place].Key != Key && Entries[Place].Key != 0)
		{
			Place = Place + 1 & Last;
		}
		return Place;
	}

	void FThingsByKey::Fill(const FFrame& Frame)
	{
		PartsOfPixel = Frame.PartsOfPixel;
		const auto Count = static_cast<std::size_t>(std::ranges::count_if(Frame.Items, [](const FFrameItem& Item) { return Item.Key != 0; }));
		Entries.assign(std::bit_ceil(Count * 2 + 1), {});
		for (const FFrameItem& Item : Frame.Items)
		{
			if (Item.Key != 0)
			{
				Entries[PlaceOf(KeyOf(Item))] = {KeyOf(Item), &Item};
			}
		}
	}

	const FFrameItem* FThingsByKey::Before(const FFrameItem& Item) const
	{
		const FFrameItem* const Then = Item.Key != 0 && !Entries.empty() ? Entries[PlaceOf(KeyOf(Item))].Item : nullptr;
		return Then != nullptr && IsStepAway(Then->X, Item.X, PartsOfPixel) && IsStepAway(Then->Y, Item.Y, PartsOfPixel) ? Then : nullptr;
	}
}
