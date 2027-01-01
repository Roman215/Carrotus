#include "Repainting.h"

#include "Mods/ModFiles.h"

#include <algorithm>
#include <iterator>

namespace Carrotus::Jazz2
{
	TResult<std::shared_ptr<FAnimationSet>> CopySet(const FAnimationLibrary& Library, int32 Number)
	{
		const TResult<std::shared_ptr<const FAnimationSet>> Set = Library.ReadSet(Number);
		if (!Set)
		{
			return Set.Error();
		}
		auto Copy = std::make_shared<FAnimationSet>(*Set.Value());
		Copy->Own = Set.Value()->Own != nullptr ? Set.Value()->Own : Set.Value();
		return Copy;
	}

	void FRepainting::Add(FAnimationSet& Set, int32 Number, const FSetColours& Colours, std::span<const int32> Only)
	{
		if (Files.HasUnder("pictures/sprites/" + NameOfSet(Number)))
		{
			std::ranges::move(PicturesOf(Set, Number, Colours, Only), std::back_inserter(All));
		}
	}

	Mods::FOwnColours FRepainting::Paint(std::size_t First)
	{
		constexpr std::size_t ShadesInRow = 8;
		Mods::FOwnColours Colours;
		Colours.Collect(Files, All);
		Colours.Settle(~Mods::NumbersBelow(First), ShadesInRow);
		Colours.GiveTo(All);
		const std::vector<std::optional<Mods::FGamePicture>> Changed = Files.Laid(All);
		for (std::size_t Index = 0; Index < All.size(); ++Index)
		{
			if (Changed[Index])
			{
				All[Index].Put(*Changed[Index]);
				Painted.insert(All[Index].Name);
			}
		}
		All.clear();
		return Colours;
	}

	bool FRepainting::Has(int32 Set, int32 Animation) const { return Painted.contains(NameOfPicture(Set, static_cast<std::size_t>(Animation))); }
}
