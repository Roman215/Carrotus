#pragma once

#include "Kit/Gpu/GpuBuffers.h"
#include "Presentation/FrameForCard.h"

#include <vector>

namespace Carrotus::Sdl
{
	/** The lists of a frame that its passes read, on the graphics card. */
	class FFrameBuffers
	{
	public:
		explicit FFrameBuffers(SDL_GPUDevice* InDevice) : Device(InDevice) {}

		/** False where the card has no room (SDL_GetError says why). */
		bool Send(SDL_GPUCopyPass* Copy, const FFrameForCard& Frame);

		SDL_GPUBuffer* Quads() const { return AllQuads.Get(); }
		SDL_GPUBuffer* Colours() const { return AllColours.Get(); }
		SDL_GPUBuffer* Wave() const { return WaterWave.Get(); }

		/** What a view has of its own. One without water or light has a list all the same, which nothing reads. */
		struct FOfView
		{
			SDL_GPUBuffer* GroundRows = nullptr;
			SDL_GPUBuffer* WaterRows = nullptr;
			SDL_GPUBuffer* LightCorners = nullptr;
		};
		FOfView OfView(std::size_t View) const;
		/** That of what no view covers. */
		FOfView OfRest() const { return {Nothing.Get(), Nothing.Get(), Nothing.Get()}; }

	private:
		struct FList
		{
			SdlKit::FStreamBuffer Buffer{SDL_GPU_BUFFERUSAGE_GRAPHICS_STORAGE_READ};
			bool bIsUsed = false;
		};
		struct FListsOfView
		{
			FList GroundRows, WaterRows, LightCorners;
		};
		template <typename TElement>
		bool SendTo(FList& List, SDL_GPUCopyPass* Copy, const std::vector<TElement>& Elements)
		{
			List.bIsUsed = !Elements.empty();
			return !List.bIsUsed || List.Buffer.SendList(Device, Copy, Elements);
		}
		SDL_GPUBuffer* Read(const FList& List) const { return List.bIsUsed ? List.Buffer.Get() : Nothing.Get(); }

		SDL_GPUDevice* Device;
		SdlKit::FStreamBuffer AllQuads{SDL_GPU_BUFFERUSAGE_GRAPHICS_STORAGE_READ};
		SdlKit::FStreamBuffer AllColours{SDL_GPU_BUFFERUSAGE_GRAPHICS_STORAGE_READ};
		std::vector<FListsOfView> Views;
		SdlKit::FGpuBuffer WaterWave;
		SdlKit::FGpuBuffer Nothing;
	};
}
