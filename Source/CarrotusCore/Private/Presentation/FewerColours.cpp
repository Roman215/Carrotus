#include "FewerColours.h"

#include <algorithm>
#include <numeric>

namespace Carrotus
{
	namespace
	{
		constexpr std::size_t PartCount = 3;

		/** Pixels that are to share a colour, as a run in the list of all. */
		struct FGroup
		{
			std::size_t First = 0;
			std::size_t Count = 0;
			/** The part of the colour in which they differ most, and by how much. */
			std::size_t Widest = 0;
			int32 Width = 0;
		};

		FGroup Measured(std::span<const FColour> Pixels, std::span<const uint32> Order, std::size_t First, std::size_t Count)
		{
			FGroup Group{First, Count};
			for (std::size_t Part = 0; Part < PartCount; ++Part)
			{
				const auto [Least, Most] = std::ranges::minmax(Order.subspan(First, Count), {}, [&](uint32 Pixel) { return Pixels[Pixel][Part]; });
				if (const int32 Width = Pixels[Most][Part] - Pixels[Least][Part]; Width > Group.Width)
				{
					Group.Width = Width;
					Group.Widest = Part;
				}
			}
			return Group;
		}

		FColour MeanOf(std::span<const FColour> Pixels, std::span<const uint32> Members)
		{
			FColour Mean{};
			for (std::size_t Part = 0; Part < PartCount; ++Part)
			{
				const std::size_t Sum = std::accumulate(Members.begin(), Members.end(), std::size_t{0}, [&](std::size_t Total, uint32 Pixel) { return Total + Pixels[Pixel][Part]; });
				Mean[Part] = static_cast<uint8>((Sum + Members.size() / 2) / Members.size());
			}
			return Mean;
		}
	}

	FFewerColours WithFewerColours(std::span<const FColour> Pixels, std::size_t Most)
	{
		FFewerColours Picture;
		Picture.Numbers.resize(Pixels.size());
		if (Pixels.empty())
		{
			return Picture;
		}
		std::vector<uint32> Order(Pixels.size());
		std::iota(Order.begin(), Order.end(), 0u);
		std::vector<FGroup> Groups{Measured(Pixels, Order, 0, Order.size())};
		while (Groups.size() < Most)
		{
			const auto Next = std::ranges::max_element(Groups, {}, &FGroup::Width);
			if (Next->Width == 0)
			{
				break;
			}
			// Half of its pixels go, but all of one shade stay together.
			const FGroup Whole = *Next;
			const std::span<uint32> Members = std::span(Order).subspan(Whole.First, Whole.Count);
			const auto ShadeOf = [&](uint32 Pixel) { return Pixels[Pixel][Whole.Widest]; };
			std::ranges::sort(Members, {}, ShadeOf);
			const uint8 Middle = std::max<uint8>(ShadeOf(Members[Members.size() / 2]), static_cast<uint8>(ShadeOf(Members.front()) + 1));
			const auto Upper = std::ranges::lower_bound(Members, Middle, {}, ShadeOf);
			const auto Below = static_cast<std::size_t>(Upper - Members.begin());
			*Next = Measured(Pixels, Order, Whole.First, Below);
			Groups.push_back(Measured(Pixels, Order, Whole.First + Below, Whole.Count - Below));
		}
		for (const FGroup& Group : Groups)
		{
			const std::span<const uint32> Members = std::span<const uint32>(Order).subspan(Group.First, Group.Count);
			for (const uint32 Pixel : Members)
			{
				Picture.Numbers[Pixel] = static_cast<uint8>(Picture.Colours.size());
			}
			Picture.Colours.push_back(MeanOf(Pixels, Members));
		}
		return Picture;
	}
}
