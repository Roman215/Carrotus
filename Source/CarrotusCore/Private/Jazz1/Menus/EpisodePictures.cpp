#include "Jazz1/Menus/EpisodePictures.h"

#include "Jazz1/Menus/MenuColours.h"
#include "Presentation/FewerColours.h"

#include <algorithm>

namespace Carrotus::Jazz1
{
	namespace
	{
		constexpr int32 PictureX = 164;
		constexpr int32 PictureY = 50;
		constexpr int32 PictureWidth = FMenuPictures::EpisodeWidth;
		constexpr int32 PictureHeight = FMenuPictures::EpisodeHeight;
		/** The numbers that are the pictures' own; all others belong to the window around them. */
		constexpr std::size_t FirstOwn = 0x50;
		constexpr std::size_t LastOwn = 0xef;

		/** What one pixel of a smaller picture is mixed of, in this menu's 64 shades. */
		FColour Mixed(const FColouredPicture& Picture, int32 Left, int32 Top, int32 Right, int32 Bottom)
		{
			std::array<int32, 3> Sums{};
			for (int32 Y = Top; Y < Bottom; ++Y)
			{
				for (int32 X = Left; X < Right; ++X)
				{
					const FColour& Colour = Picture.Colours[Picture.Pixels[static_cast<std::size_t>(Y * Picture.Width + X)]];
					for (std::size_t Part = 0; Part < Sums.size(); ++Part)
					{
						Sums[Part] += Colour[Part];
					}
				}
			}
			const int32 Count = (Right - Left) * (Bottom - Top);
			const auto Shade = [Count](int32 Sum) { return static_cast<uint8>(Sum / Count >> 2); };
			return {Shade(Sums[0]), Shade(Sums[1]), Shade(Sums[2])};
		}

		FColourSet InGrey(FColourSet Colours)
		{
			for (std::size_t Number = FirstOwn; Number <= LastOwn; ++Number)
			{
				const uint8 Shade = BrightnessOf(Colours[Number]);
				Colours[Number] = {Shade, Shade, Shade};
			}
			return Colours;
		}
	}

	uint8 FEpisodePictures::FPicture::At(int32 X, int32 Y) const
	{
		return X >= 0 && X < PictureWidth ? Pixels[static_cast<std::size_t>(Y * PictureWidth + X)] : uint8{0};
	}

	void FEpisodePictures::Add(std::vector<uint8> Pixels, const FColourSet& Colours)
	{
		FPicture& Picture = Pictures.emplace_back(FPicture{std::move(Pixels), WithMenuColours(Colours, MainMenuPictures(Menu).Colours)});
		std::ranges::transform(Colours, Picture.Brightness.begin(), BrightnessOf);
	}

	void FEpisodePictures::AddOwn(std::size_t Episode) { Add(Menu.Art.Pictures.Episodes[Episode], Menu.Art.Pictures.EpisodeColours); }

	void FEpisodePictures::Add(const FColouredPicture& Picture)
	{
		const int32 Width = Picture.Width;
		const int32 Height = std::min(Picture.Height, Width * PictureHeight / PictureWidth);
		std::vector<FColour> Shrunk;
		Shrunk.reserve(static_cast<std::size_t>(PictureWidth * PictureHeight));
		for (int32 Y = 0; Y < PictureHeight; ++Y)
		{
			const int32 Top = Y * Height / PictureHeight;
			for (int32 X = 0; X < PictureWidth; ++X)
			{
				const int32 Left = X * Width / PictureWidth;
				Shrunk.push_back(Mixed(Picture, Left, Top, std::max((X + 1) * Width / PictureWidth, Left + 1), std::max((Y + 1) * Height / PictureHeight, Top + 1)));
			}
		}
		FFewerColours Few = WithFewerColours(Shrunk, LastOwn - FirstOwn + 1);
		std::ranges::transform(Few.Numbers, Few.Numbers.begin(), [](uint8 Number) { return static_cast<uint8>(Number + FirstOwn); });
		FColourSet Colours = Menu.Art.Pictures.EpisodeColours;
		std::ranges::copy(Few.Colours, Colours.begin() + FirstOwn);
		Add(std::move(Few.Numbers), Colours);
	}

	void FEpisodePictures::Draw(FMenuPage& Page, int32 Episode) const
	{
		const FPicture& Picture = Pictures[static_cast<std::size_t>(Episode)];
		for (int32 Y = 0; Y < PictureHeight; ++Y)
		{
			for (int32 X = 0; X < PictureWidth; ++X)
			{
				Page.Set(PictureX + X, PictureY - Raised + Y, Picture.At(X, Y));
			}
		}
	}

	TScript<> FEpisodePictures::Turn(FMenus& Menus, int32 From, int32 Into, bool bToLeft) const
	{
		constexpr int32 Steps = 64;
		constexpr int32 Whole = 0x80;
		constexpr int32 FirstBrightness = 0x10;
		constexpr int32 SlidesBy = 2;
		// Two columns more than the picture has: they take the right side of its frame with them.
		constexpr int32 TurnedWidth = PictureWidth + 2;

		FMenuScreen& Screen = Menus.Screen;
		const FPicture& Going = Pictures[static_cast<std::size_t>(From)];
		const FPicture& Coming = Pictures[static_cast<std::size_t>(Into)];
		const FColourSet Greys = InGrey(Going.Colours);
		Screen.SetUnseen(Going.Colours);
		co_await Screen.DriftTo(Greys);
		int32 Step = 0;
		do
		{
			const int32 Slid = Step * SlidesBy * (bToLeft ? 1 : -1);
			const int32 New = Step * 2;
			for (int32 Y = 0; Y < PictureHeight; ++Y)
			{
				for (int32 X = 0; X < TurnedWidth; ++X)
				{
					const int32 More = Coming.Brightness[Coming.At(X, Y)] * New / Whole;
					const int32 Less = Going.Brightness[Going.At(X + Slid, Y)] * (Whole - New) / Whole;
					Screen.Shown.Set(PictureX + X, PictureY - Raised + Y, static_cast<uint8>(FirstBrightness + More + Less));
				}
			}
			co_await Screen.NextCount();
			++Step;
		} while (Step < Steps && !Menus.Keys.HasBeenTouched());
		Draw(Screen.Shown, Into);
		if (Coming.Colours != Going.Colours)
		{
			Screen.SetColours(InGrey(Coming.Colours));
		}
		co_await Screen.DriftTo(Coming.Colours);
	}
}
