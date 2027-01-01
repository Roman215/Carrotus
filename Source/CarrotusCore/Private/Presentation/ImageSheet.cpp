#include "Presentation/ImageSheet.h"

#include <algorithm>

namespace Carrotus
{
	FImageSheet::FPlace FImageSheet::PlaceIn(FFilledRow& Row, int32 ImageWidth, int32 ImageHeight)
	{
		if (Row.Next + ImageWidth > Width)
		{
			Row = {Row.Top + Row.Height, 0, 0};
		}
		Row.Height = std::max(Row.Height, ImageHeight);
		const FPlace Found{Row.Next, Row.Top, ImageWidth, ImageHeight};
		Row.Next += ImageWidth;
		return Found;
	}

	void FImageSheet::Expect(std::size_t PixelCount)
	{
		Pixels.reserve(Pixels.size() + PixelCount);
	}

	int32 FImageSheet::Add(int32 ImageWidth, int32 ImageHeight, std::span<const uint8> ImagePixels)
	{
		Places.push_back(PlaceIn(LastRow, ImageWidth, ImageHeight));
		Pixels.resize(std::max(Pixels.size(), static_cast<std::size_t>((LastRow.Top + LastRow.Height) * Width)));
		Write(Places.back(), ImagePixels);
		return static_cast<int32>(Places.size()) - 1;
	}

	std::vector<uint8> FImageSheet::Copy(int32 Image) const
	{
		const FPlace& From = Place(Image);
		std::vector<uint8> Copied;
		Copied.reserve(static_cast<std::size_t>(From.Width * From.Height));
		for (int32 Row = From.Y; Row < From.Y + From.Height; ++Row)
		{
			const auto First = Pixels.begin() + Row * Width + From.X;
			Copied.insert(Copied.end(), First, First + From.Width);
		}
		return Copied;
	}

	void FImageSheet::SetAside(int32 Rows)
	{
		AsideTop = LastRow.Top + LastRow.Height;
		FirstAside = Places.size();
		Pixels.resize(static_cast<std::size_t>((AsideTop + Rows) * Width));
		ClearAside();
	}

	void FImageSheet::ClearAside()
	{
		Places.resize(std::min(Places.size(), FirstAside));
		AsideRow = {AsideTop, 0, 0};
		++Asides;
	}

	int32 FImageSheet::AddAside(int32 ImageWidth, int32 ImageHeight, std::span<const uint8> ImagePixels)
	{
		constexpr int32 None = -1;
		FFilledRow Row = AsideRow;
		const FPlace Found = PlaceIn(Row, ImageWidth, ImageHeight);
		if (Found.Y + Found.Height > Height())
		{
			return None;
		}
		AsideRow = Row;
		Places.push_back(Found);
		Write(Found, ImagePixels);
		return static_cast<int32>(Places.size()) - 1;
	}

	void FImageSheet::Replace(int32 Image, std::span<const uint8> ImagePixels)
	{
		Write(Place(Image), ImagePixels);
		++Replacements;
		const auto Known = std::ranges::find(Replaced, Image, &FReplaced::Image);
		if (Known != Replaced.end())
		{
			Known->Latest = Replacements;
		}
		else
		{
			Replaced.push_back({Image, Replacements});
		}
	}

	void FImageSheet::Write(const FPlace& At, std::span<const uint8> ImagePixels)
	{
		for (int32 Row = 0; Row < At.Height; ++Row)
		{
			std::copy_n(ImagePixels.begin() + Row * At.Width, At.Width, Pixels.begin() + (At.Y + Row) * Width + At.X);
		}
	}
}
