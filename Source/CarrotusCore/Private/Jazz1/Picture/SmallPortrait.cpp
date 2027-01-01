#include "Jazz1/Picture/SmallPortrait.h"

#include <algorithm>
#include <cstdlib>
#include <vector>

namespace Carrotus::Jazz1
{
	namespace
	{
		/** One of the numbers that a smaller pixel stands for, and how much of it. */
		struct FPart
		{
			uint8 Number = 0;
			int32 Area = 0;
		};

		/** How much two spans of pixels share. */
		int32 Shared(int32 First, int32 Last, int32 OtherFirst, int32 OtherLast)
		{
			return std::max(std::min(Last, OtherLast) - std::max(First, OtherFirst), 0);
		}

		/** What there is most of, where colours that are alike count for each other. */
		uint8 Choose(std::span<const FPart> Parts, const FColourSet& Colours)
		{
			constexpr int32 Unlike = 50;
			uint8 Best = 0;
			int32 Most = -1;
			for (const FPart& Part : Parts)
			{
				int32 Weight = 0;
				for (const FPart& Other : Parts)
				{
					const FColour& One = Colours[Part.Number];
					const FColour& Two = Colours[Other.Number];
					Weight += Other.Area * std::max(Unlike - std::abs(One[0] - Two[0]) - std::abs(One[1] - Two[1]) - std::abs(One[2] - Two[2]), 0);
				}
				if (Weight > Most)
				{
					Most = Weight;
					Best = Part.Number;
				}
			}
			return Best;
		}
	}

	FGuestPortrait MakeSmaller(const FGuestPortrait& Portrait, const FColourSet& Colours, int32 Rows)
	{
		FGuestPortrait Small;
		Small.Clear = Portrait.Clear;
		if (!Portrait.IsThere())
		{
			return Small;
		}
		Small.Width = std::max((Portrait.Width * Rows + Portrait.Height / 2) / Portrait.Height, 1);
		Small.Height = Rows;
		Small.Pixels.reserve(static_cast<std::size_t>(Small.Width * Small.Height));
		std::vector<FPart> Parts;
		for (int32 Place = 0; Place < Small.Width * Small.Height; ++Place)
		{
			// Counted in parts of a pixel, of which there are Small.Width across and Small.Height down.
			const int32 Left = Place % Small.Width * Portrait.Width;
			const int32 Top = Place / Small.Width * Portrait.Height;
			int32 Empty = 0;
			Parts.clear();
			for (int32 Y = Top / Small.Height; Y * Small.Height < Top + Portrait.Height; ++Y)
			{
				for (int32 X = Left / Small.Width; X * Small.Width < Left + Portrait.Width; ++X)
				{
					const int32 Area = Shared(Left, Left + Portrait.Width, X * Small.Width, (X + 1) * Small.Width)
						* Shared(Top, Top + Portrait.Height, Y * Small.Height, (Y + 1) * Small.Height);
					const uint8 Number = Portrait.At(X, Y);
					if (Number == Portrait.Clear)
					{
						Empty += Area;
					}
					else if (const auto Known = std::ranges::find(Parts, Number, &FPart::Number); Known != Parts.end())
					{
						Known->Area += Area;
					}
					else
					{
						Parts.push_back({Number, Area});
					}
				}
			}
			constexpr int32 MostlyEmpty = 55;
			const bool bEmpty = Empty * 100 > Portrait.Width * Portrait.Height * MostlyEmpty;
			Small.Pixels.push_back(bEmpty ? Small.Clear : Choose(Parts, Colours));
		}
		return Small;
	}
}
