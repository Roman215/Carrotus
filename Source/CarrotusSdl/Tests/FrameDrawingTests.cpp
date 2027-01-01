#include "Kit/Gpu/Gpu.h"
#include "Kit/Gpu/PictureFile.h"
#include "Presentation/FrameRaster.h"
#include "Presentation/ScreenFit.h"
#include "Rendering/FrameRenderer.h"
#include "Support/ManyThings.h"

#include <SDL3/SDL_hints.h>
#include <SDL3/SDL_init.h>
#include <catch_amalgamated.hpp>

#include <algorithm>
#include <array>
#include <cstdlib>
#include <memory>
#include <vector>

using namespace Carrotus;
using namespace Carrotus::Sdl;
using Tests::EManyThings;
using Tests::FManyThings;

namespace
{
	/** The card of this computer, drawn on without a window; some have none, and test nothing here. */
	class FCard
	{
	public:
		FCard()
		{
			SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "offscreen");
			if (SDL_InitSubSystem(SDL_INIT_VIDEO))
			{
				Device = SdlKit::CreateGpuDevice();
			}
			if (Device == nullptr)
			{
				WARN("No card draws here: " << SDL_GetError());
			}
		}

		~FCard()
		{
			SDL_DestroyGPUDevice(Device);
			SDL_QuitSubSystem(SDL_INIT_VIDEO);
		}

		SDL_GPUDevice* Device = nullptr;
	};

	std::vector<uint8> DrawOnCard(const FCard& Card, FFrameRenderer& Renderer, const FFrameShown& Shown, FPixelScale Scale, FDisplaySize Size)
	{
		return SdlKit::DrawPicture(Card.Device, Size.Width, Size.Height, [&](SDL_GPUCommandBuffer* Commands, SDL_GPUTexture* Target)
		{
			Renderer.Draw(Commands, Shown, Scale, {Target, Size.Width, Size.Height});
		});
	}

	/** The same picture by the core's own raster, in the middle of black. */
	std::vector<uint8> DrawByCore(const FFrameShown& Shown, FPixelScale Scale, FDisplaySize Size)
	{
		FFrameLayout Layout;
		Layout.LayOut(Shown.Latest, Shown.Previous, Shown.Alpha, Shown.Sheet, Scale);
		FColourRaster Raster;
		DrawFrame(Layout, Shown.Latest, Shown.Sheet, Scale, Raster);
		std::vector<uint8> Pixels(static_cast<std::size_t>(Size.Width * Size.Height) * 4);
		const int32 Left = (Size.Width - Raster.Width) / 2, Top = (Size.Height - Raster.Height) / 2;
		for (int32 Y = std::max(Top, 0); Y < std::min(Top + Raster.Height, Size.Height); ++Y)
		{
			for (int32 X = std::max(Left, 0); X < std::min(Left + Raster.Width, Size.Width); ++X)
			{
				const FColour& Colour = Raster.Pixels[static_cast<std::size_t>((Y - Top) * Raster.Width + X - Left)];
				std::copy(Colour.begin(), Colour.end(), Pixels.begin() + (static_cast<std::ptrdiff_t>(Y) * Size.Width + X) * 4);
			}
		}
		return Pixels;
	}

	/** How many pixels are further from each other than some steps of a colour. */
	int32 CountWrong(const std::vector<uint8>& Drawn, const std::vector<uint8>& Wanted, int32 Nearly)
	{
		REQUIRE(Drawn.size() == Wanted.size());
		int32 Wrong = 0;
		for (std::size_t Pixel = 0; Pixel < Drawn.size(); Pixel += 4)
		{
			Wrong += std::abs(Drawn[Pixel] - Wanted[Pixel]) > Nearly || std::abs(Drawn[Pixel + 1] - Wanted[Pixel + 1]) > Nearly || std::abs(Drawn[Pixel + 2] - Wanted[Pixel + 2]) > Nearly;
		}
		return Wrong;
	}
}

TEST_CASE("The card draws a frame as the core's raster does", "[Sdl][Card]")
{
	const FCard Card;
	if (Card.Device == nullptr)
	{
		return;
	}
	// Less wide than the frame at the largest scale: its edges are cut off there.
	constexpr FDisplaySize Size{1100, 700};
	for (const EManyThings Kind : {EManyThings::Plain, EManyThings::InViews, EManyThings::InViewsTranslucent})
	{
		// A card mixes what is seen through as exactly as it likes, and the light shows that twice as large.
		const int32 Nearly = Kind == EManyThings::InViewsTranslucent ? 2 : 0;
		FManyThings Things(Kind);
		const std::unique_ptr<FFrameRenderer> Renderer = FFrameRenderer::Create(Card.Device, SdlKit::PictureFormat);
		REQUIRE(Renderer);
		for (const FPixelScale Scale : {FPixelScale{1, 1}, FPixelScale{3, 3}, FPixelScale{3, 4}, FPixelScale{5, 6}})
		{
			if (Scale.X == 5)
			{
				// The sheet is on the card already: only these go there.
				Things.ReplaceSome();
			}
			for (const double Alpha : {0.0, 0.37, 1.0})
			{
				Things.MakeOfStep();
				const FFrameShown Shown{Things.After, &Things.Before, Alpha, Things.Sheet, 1};
				INFO("Kind " << static_cast<int32>(Kind) << ", " << Scale.X << " by " << Scale.Y << ", " << Alpha << " of the way");
				CHECK(CountWrong(DrawOnCard(Card, *Renderer, Shown, Scale, Size), DrawByCore(Shown, Scale, Size), Nearly) == 0);
			}
		}
	}
}

TEST_CASE("Images that come later reach the card", "[Sdl][Card]")
{
	const FCard Card;
	if (Card.Device == nullptr)
	{
		return;
	}
	constexpr int32 Side = 40;
	constexpr FDisplaySize Size{320, 200};
	FImageSheet Sheet;
	FFrame Frame;
	Frame.Width = Size.Width;
	Frame.Height = Size.Height;
	Frame.Layers = {{.Window = {0, 0, Size.Width, Size.Height}}};
	Frame.Colours.resize(1);
	for (std::size_t Colour = 0; Colour < 256; ++Colour)
	{
		Frame.Colours[0][Colour] = {static_cast<uint8>(Colour), static_cast<uint8>(255 - Colour), 100};
	}
	const std::unique_ptr<FFrameRenderer> Renderer = FFrameRenderer::Create(Card.Device, SdlKit::PictureFormat);
	REQUIRE(Renderer);
	// The second finds room beside the first, the third makes the sheet higher.
	for (const int32 Rows : {Side, Side, 3 * Side})
	{
		FFrameItem Item;
		Item.X = 10 + Sheet.ImageCount() * (Side + 10);
		Item.Image = Sheet.Add(Side, Rows, std::vector<uint8>(static_cast<std::size_t>(Side * Rows), static_cast<uint8>(50 * (Sheet.ImageCount() + 1))));
		Frame.Items.push_back(Item);
		const FFrameShown Shown{.Latest = Frame, .Sheet = Sheet, .SheetNumber = 1};
		CHECK(CountWrong(DrawOnCard(Card, *Renderer, Shown, {1, 1}, Size), DrawByCore(Shown, {1, 1}, Size), 0) == 0);
	}
}
