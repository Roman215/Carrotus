#include "Kit/Gpu/PictureFile.h"

#include "Kit/Gpu/GpuTextures.h"

#include <SDL3/SDL_surface.h>

#include <cstddef>

namespace SdlKit
{
	namespace
	{
		constexpr int PixelBytes = 4;
	}

	std::vector<Uint8> DrawPicture(SDL_GPUDevice* Device, int Width, int Height, const FDrawPicture& Draw)
	{
		const FGpuTexture Target = MakeTexture(Device, PictureFormat, Width, Height, SDL_GPU_TEXTUREUSAGE_COLOR_TARGET);
		SDL_GPUTransferBufferCreateInfo Info{};
		Info.usage = SDL_GPU_TRANSFERBUFFERUSAGE_DOWNLOAD;
		Info.size = static_cast<Uint32>(Width) * static_cast<Uint32>(Height) * PixelBytes;
		const FGpuTransferBuffer Download(Device, SDL_CreateGPUTransferBuffer(Device, &Info));
		SDL_GPUCommandBuffer* Commands = Target && Download ? SDL_AcquireGPUCommandBuffer(Device) : nullptr;
		if (Commands == nullptr)
		{
			return {};
		}
		Draw(Commands, Target.Get());
		SDL_GPUCopyPass* Copy = SDL_BeginGPUCopyPass(Commands);
		SDL_GPUTextureRegion Region{};
		Region.texture = Target.Get();
		Region.w = static_cast<Uint32>(Width);
		Region.h = static_cast<Uint32>(Height);
		Region.d = 1;
		SDL_GPUTextureTransferInfo Destination{};
		Destination.transfer_buffer = Download.Get();
		SDL_DownloadFromGPUTexture(Copy, &Region, &Destination);
		SDL_EndGPUCopyPass(Copy);
		SDL_GPUFence* Fence = SDL_SubmitGPUCommandBufferAndAcquireFence(Commands);
		if (Fence == nullptr)
		{
			return {};
		}
		SDL_WaitForGPUFences(Device, true, &Fence, 1);
		SDL_ReleaseGPUFence(Device, Fence);
		std::vector<Uint8> Pixels;
		if (const Uint8* const Mapped = static_cast<const Uint8*>(SDL_MapGPUTransferBuffer(Device, Download.Get(), false)))
		{
			Pixels.assign(Mapped, Mapped + static_cast<std::size_t>(Info.size));
			SDL_UnmapGPUTransferBuffer(Device, Download.Get());
		}
		return Pixels;
	}

	bool SavePicture(SDL_GPUDevice* Device, int Width, int Height, const FDrawPicture& Draw, const char* Path)
	{
		std::vector<Uint8> Pixels = DrawPicture(Device, Width, Height, Draw);
		SDL_Surface* const Picture = !Pixels.empty() ? SDL_CreateSurfaceFrom(Width, Height, SDL_PIXELFORMAT_RGBA32, Pixels.data(), Width * PixelBytes) : nullptr;
		const bool bSaved = Picture != nullptr && SDL_SavePNG(Picture, Path);
		SDL_DestroySurface(Picture);
		return bSaved;
	}
}
