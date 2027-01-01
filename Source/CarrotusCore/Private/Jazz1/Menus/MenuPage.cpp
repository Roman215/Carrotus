#include "Jazz1/Menus/MenuPage.h"

#include <algorithm>
#include <utility>

namespace Carrotus::Jazz1
{
	FMenuPage::FMenuPage(int32 InMargin) : SideWidth(InMargin), Numbers(static_cast<std::size_t>(FullWidth() * Height)) {}

	void FMenuPage::SetMargin(int32 InMargin)
	{
		if (InMargin != SideWidth)
		{
			const FMenuPage Before = std::move(*this);
			*this = FMenuPage(InMargin);
			Over = Before.Over;
			Copy(Before, {-InMargin, 0, Width + InMargin - 1, Height - 1});
		}
	}

	void FMenuPage::Clear()
	{
		std::ranges::fill(Numbers, uint8{0});
		Over = {};
	}

	void FMenuPage::Fill(const FMenuBox& Box, uint8 Number)
	{
		for (int32 Y = Box.Top; Y <= Box.Bottom; ++Y)
		{
			for (int32 X = Box.Left; X <= Box.Right; ++X)
			{
				Set(X, Y, Number);
			}
		}
	}

	void FMenuPage::Copy(const FMenuPage& From, const FMenuBox& Box)
	{
		for (int32 Y = Box.Top; Y <= Box.Bottom; ++Y)
		{
			for (int32 X = Box.Left; X <= Box.Right; ++X)
			{
				Set(X, Y, From.At(X, Y));
			}
		}
	}

	void FMenuPage::ShowPicture(std::span<const uint8> Picture)
	{
		Clear();
		for (int32 Y = 0; Y < Height; ++Y)
		{
			std::ranges::copy(Picture.subspan(static_cast<std::size_t>(Y * Width), Width),
				Numbers.begin() + static_cast<std::ptrdiff_t>(Index(0, Y)));
		}
	}
}
