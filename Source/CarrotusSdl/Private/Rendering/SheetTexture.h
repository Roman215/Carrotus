#pragma once

#include "Kit/Gpu/GpuBuffers.h"
#include "Presentation/SheetSent.h"

namespace Carrotus::Sdl
{
	/** The sheet with the pictures a game is made of, on the graphics card. */
	class FSheetTexture
	{
	public:
		explicit FSheetTexture(SDL_GPUDevice* InDevice) : Device(InDevice) {}

		/** Sends what the card lacks of it; false where the card has no room (SDL_GetError says why). Another number stands for another sheet. */
		bool Send(SDL_GPUCopyPass* Copy, const FImageSheet& Sheet, uint32 Number);
		SDL_GPUTexture* Get() const { return Texture.Get(); }

	private:
		bool SendWhole(SDL_GPUCopyPass* Copy, const FImageSheet& Sheet);
		bool SendPlaces(SDL_GPUCopyPass* Copy, const FImageSheet& Sheet, const std::vector<FImageSheet::FPlace>& Places);

		SDL_GPUDevice* Device;
		FSheetSent Sent;
		SdlKit::FGpuTexture Texture;
		SdlKit::FStreamTransfer Transfer;
	};
}
