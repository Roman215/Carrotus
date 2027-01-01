#include "Rendering/FrameTargets.h"

#include "Kit/Gpu/GpuTextures.h"
#include "Rendering/FramePipelines.h"

namespace Carrotus::Sdl
{
	void FFramePictures::Begin(const FInts2& InSize)
	{
		if (Size != InSize)
		{
			Size = InSize;
			for (SdlKit::FGpuTexture* const Each : {&WholeColours, &WholePlaces, &WhatShines, &PictureColours, &PicturePlaces, &CopyBehind, &WithoutSteps})
			{
				Each->Reset();
			}
		}
	}

	SDL_GPUTexture* FFramePictures::PlacesOfWhole() { return Make(WholePlaces, PlacesFormat); }
	SDL_GPUTexture* FFramePictures::PlacesOfPicture() { return Make(PicturePlaces, PlacesFormat); }

	SDL_GPUTexture* FFramePictures::Make(SdlKit::FGpuTexture& Into, SDL_GPUTextureFormat As)
	{
		if (!Into)
		{
			Into = SdlKit::MakeTexture(Device, As, Size[0], Size[1], SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER);
		}
		return Into.Get();
	}
}
