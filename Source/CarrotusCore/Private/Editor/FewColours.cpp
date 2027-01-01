#include "Editor/FewColours.h"

#include <algorithm>
#include <array>
#include <numeric>

namespace Carrotus::Editor
{
	namespace
	{
		using FPlaces = std::span<uint32>;

		/** The part of its colours in which some pixels differ most, and by how much. */
		std::pair<std::size_t, int32> WidestOf(std::span<const FColour> Pixels, FPlaces Places)
		{
			std::pair<std::size_t, int32> Widest{0, 0};
			for (std::size_t Part = 0; Part < std::tuple_size_v<FColour>; ++Part)
			{
				const auto [Least, Greatest] = std::ranges::minmax(Places, {}, [&](uint32 Place) { return Pixels[Place][Part]; });
				const int32 Apart = Pixels[Greatest][Part] - Pixels[Least][Part];
				Widest = Apart > Widest.second ? std::pair(Part, Apart) : Widest;
			}
			return Widest;
		}
	}

	FFewColours InFewColours(std::span<const FColour> Pixels, std::size_t Most)
	{
		FFewColours Few;
		Few.Numbers.resize(Pixels.size());
		if (Pixels.empty())
		{
			return Few;
		}
		std::vector<uint32> All(Pixels.size());
		std::iota(All.begin(), All.end(), uint32{0});
		struct FGroup
		{
			FPlaces Places;
			std::size_t Part = 0;
			int32 Apart = 0;
		};
		const auto GroupOf = [Pixels](FPlaces Places)
		{
			const auto [Part, Apart] = WidestOf(Pixels, Places);
			return FGroup{Places, Part, Apart};
		};
		std::vector<FGroup> Groups{GroupOf(All)};
		// What differs most falls into two, until there are enough or each is one colour.
		while (Groups.size() < Most)
		{
			const auto Widest = std::ranges::max_element(Groups, {}, &FGroup::Apart);
			if (Widest->Apart == 0)
			{
				break;
			}
			const FPlaces Places = Widest->Places;
			const std::size_t Part = Widest->Part;
			const auto [Least, Greatest] = std::ranges::minmax(Places, {}, [&](uint32 Place) { return Pixels[Place][Part]; });
			const int32 Middle = (Pixels[Least][Part] + Pixels[Greatest][Part]) / 2;
			const auto Above = std::ranges::partition(Places, [&](uint32 Place) { return Pixels[Place][Part] <= Middle; });
			const auto Below = static_cast<std::size_t>(Above.begin() - Places.begin());
			*Widest = GroupOf(Places.first(Below));
			Groups.push_back(GroupOf(Places.subspan(Below)));
		}
		for (std::size_t Number = 0; Number < Groups.size(); ++Number)
		{
			std::array<uint64, 3> Sum{};
			for (const uint32 Place : Groups[Number].Places)
			{
				std::transform(Sum.begin(), Sum.end(), Pixels[Place].begin(), Sum.begin(), std::plus<>());
				Few.Numbers[Place] = static_cast<uint8>(Number);
			}
			FColour& Middle = Few.Colours.emplace_back();
			std::ranges::transform(Sum, Middle.begin(), [&](uint64 Each) { return static_cast<uint8>(Each / Groups[Number].Places.size()); });
		}
		return Few;
	}
}
