#pragma once

#include "Kit/Gpu/GpuResource.h"
#include "Presentation/FrameForCard.h"

namespace Carrotus::Sdl
{
	/** A picture that passes draw into. What it held before the first of them is lost. */
	struct FDrawnTexture
	{
		SDL_GPUTexture* Texture = nullptr;
		bool bIsFresh = true;
		/** Something reads it afterwards. */
		bool bIsKept = true;
	};

	/** What passes over a frame draw into: the window or a picture of its own, and for a look the places in the game's pixels and what shines. */
	struct FFrameTarget
	{
		FDrawnTexture* Colours = nullptr;
		FDrawnTexture* Places = nullptr;
		FDrawnTexture* Shine = nullptr;
		int32 Width = 0;
		int32 Height = 0;
		/** Where the frame's corner lies in it. */
		FInts2 Corner{};
	};

	/** The pictures a frame needs on its way to the window, made when one first does and as large as the frame. */
	class FFramePictures
	{
	public:
		FFramePictures(SDL_GPUDevice* InDevice, SDL_GPUTextureFormat InFormat) : Device(InDevice), Format(InFormat) {}

		void Begin(const FInts2& InSize);
		/** Null where the card has no room. */
		SDL_GPUTexture* Whole() { return Make(WholeColours, Format); }
		SDL_GPUTexture* PlacesOfWhole();
		SDL_GPUTexture* Shine() { return Make(WhatShines, Format); }
		SDL_GPUTexture* Picture() { return Make(PictureColours, Format); }
		SDL_GPUTexture* PlacesOfPicture();
		/** For a copy of what is drawn already, to look at while it is drawn over. */
		SDL_GPUTexture* Behind() { return Make(CopyBehind, Format); }
		SDL_GPUTexture* Smoothed() { return Make(WithoutSteps, Format); }

	private:
		SDL_GPUTexture* Make(SdlKit::FGpuTexture& Into, SDL_GPUTextureFormat As);

		SDL_GPUDevice* Device;
		SDL_GPUTextureFormat Format;
		FInts2 Size{};
		SdlKit::FGpuTexture WholeColours, WholePlaces, WhatShines, PictureColours, PicturePlaces, CopyBehind, WithoutSteps;
	};
}
