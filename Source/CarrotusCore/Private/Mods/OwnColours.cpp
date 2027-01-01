#include "Mods/OwnColours.h"

#include "Foundation/AtOnce.h"
#include "Mods/ModFiles.h"
#include "Mods/Png.h"

#include <algorithm>
#include <iterator>
#include <set>
#include <string>
#include <vector>

namespace Carrotus::Mods
{
	namespace
	{
		constexpr uint8 HalfClear = 128;

		using FCounted = std::pair<FColour, int64>;

		/** Some colours that are to become one. */
		struct FBox
		{
			std::span<FCounted> Colours;
			/** The part of them that differs most, and how much, the more the more often they are seen. */
			std::size_t Part = 0;
			int64 Spread = 0;
			int64 Seen = 0;

			explicit FBox(std::span<FCounted> InColours) : Colours(InColours)
			{
				for (const FCounted& Each : Colours)
				{
					Seen += Each.second;
				}
				for (std::size_t Each = 0; Each < std::tuple_size_v<FColour>; ++Each)
				{
					const auto [Least, Most] = std::ranges::minmax(Colours, {}, [Each](const FCounted& One) { return One.first[Each]; });
					const int64 Range = Most.first[Each] - Least.first[Each];
					if (Range * Range * Seen > Spread)
					{
						Part = Each;
						Spread = Range * Range * Seen;
					}
				}
			}

			/** Those that have more of the part than all have on the average, and the others. */
			std::pair<FBox, FBox> Split() const
			{
				const int32 Average = Middle()[Part];
				const auto More = std::ranges::stable_partition(Colours, [&](const FCounted& Each) { return Each.first[Part] <= Average; });
				const std::size_t Less = Colours.size() - More.size();
				return {FBox(Colours.first(Less)), FBox(Colours.subspan(Less))};
			}

			FColour Middle() const
			{
				FColour Colour{};
				for (std::size_t Each = 0; Each < Colour.size(); ++Each)
				{
					int64 Sum = 0;
					for (const FCounted& One : Colours)
					{
						Sum += One.first[Each] * One.second;
					}
					// Never the most there is of a part, so that Split has something for both sides.
					Colour[Each] = static_cast<uint8>(Sum / Seen);
				}
				return Colour;
			}
		};
	}

	void FOwnColours::Collect(const FModFiles& Files, std::span<const FGamePicture> Pictures)
	{
		for (const FGamePicture& Picture : Pictures)
		{
			Taken |= NumbersIn(Picture.Pixels);
		}
		std::vector<const FGamePicture*> WithFiles;
		for (const FGamePicture& Picture : Pictures)
		{
			if (!Files.For(std::string(Folder::Pictures) + "/" + Picture.Name).empty())
			{
				WithFiles.push_back(&Picture);
			}
		}
		std::vector<FSeen> Each(WithFiles.size());
		ForEachAtOnce(WithFiles.size(), [&](std::size_t Index) { Each[Index] = NewIn(Files, *WithFiles[Index]); });
		for (const FSeen& New : Each)
		{
			for (const auto& [Colour, Count] : New)
			{
				Wanted[Colour] += Count;
			}
		}
	}

	FOwnColours::FSeen FOwnColours::NewIn(const FModFiles& Files, const FGamePicture& Picture) const
	{
		FSeen New;
		std::set<FColour> Known;
		for (std::size_t Number = 0; Number < Picture.Colours.size(); ++Number)
		{
			if (Taken[Number] || Picture.Steady[Number])
			{
				Known.insert({Picture.Colours[Number], Picture.OwnColours[Number]});
			}
		}
		for (const FModFiles::FFile& File : Files.For(std::string(Folder::Pictures) + "/" + Picture.Name))
		{
			// What is wrong with a file is told when it is laid over the picture.
			const TResult<FPng> Given = ReadPng(Files.Read(File));
			if (!Given)
			{
				continue;
			}
			for (const FPngColour& Pixel : Given->Pixels)
			{
				if (Pixel.Alpha >= HalfClear && !Known.contains(Pixel.Colour) && !(File.bOnlyChanges && Pixel.Colour == ClearsInChanges))
				{
					++New[Pixel.Colour];
				}
			}
		}
		return New;
	}

	void FOwnColours::Settle(FColourNumbers Free, std::size_t ShadesInRow)
	{
		Free &= ~Taken;
		std::vector<FCounted> Colouring(Wanted.begin(), Wanted.end());
		if (Colouring.empty() || Free.none())
		{
			return;
		}
		std::vector<FBox> Boxes{FBox(Colouring)};
		while (Boxes.size() < Free.count())
		{
			const auto Widest = std::ranges::max_element(Boxes, {}, &FBox::Spread);
			if (Widest->Spread == 0)
			{
				break;
			}
			const auto [One, Other] = Widest->Split();
			*Widest = One;
			Boxes.push_back(Other);
		}
		std::vector<FColour> Settled;
		std::ranges::transform(Boxes, std::back_inserter(Settled), &FBox::Middle);
		std::ranges::stable_sort(Settled, std::ranges::greater{}, [](const FColour& Colour) { return Colour[0] * 3 + Colour[1] * 6 + Colour[2]; });
		std::vector<std::size_t> ByShade;
		for (std::size_t Number = 0; Number < Free.size(); ++Number)
		{
			if (Free[Number])
			{
				ByShade.push_back(Number);
			}
		}
		std::ranges::stable_sort(ByShade, {}, [ShadesInRow](std::size_t Number) { return Number % ShadesInRow; });
		for (std::size_t Index = 0; Index < Settled.size(); ++Index)
		{
			const std::size_t Number = ByShade[Index * ByShade.size() / Settled.size()];
			Colours[Number] = Settled[Index];
			Numbers.set(Number);
		}
	}

	void FOwnColours::GiveTo(std::span<FGamePicture> Pictures) const
	{
		for (FGamePicture& Picture : Pictures)
		{
			Picture.Colours = In(Picture.Colours);
			Picture.OwnColours = In(Picture.OwnColours);
			Picture.Steady |= Numbers;
			Picture.bTakesNumbers = false;
		}
	}

	FColourSet FOwnColours::In(FColourSet Game) const
	{
		for (std::size_t Number = 0; Number < Game.size(); ++Number)
		{
			Game[Number] = Numbers[Number] ? Colours[Number] : Game[Number];
		}
		return Game;
	}

	FOwnColours FOwnColours::Moved(std::size_t By) const
	{
		FOwnColours Higher;
		for (std::size_t Number = 0; Number + By < Numbers.size(); ++Number)
		{
			Higher.Numbers[Number + By] = Numbers[Number];
			Higher.Colours[Number + By] = Colours[Number];
		}
		return Higher;
	}

	FOwnColours FOwnColours::InSixtyFour() const
	{
		FOwnColours Fewer = *this;
		for (FColour& Colour : Fewer.Colours)
		{
			std::ranges::for_each(Colour, [](uint8& Part) { Part >>= 2; });
		}
		return Fewer;
	}
}
