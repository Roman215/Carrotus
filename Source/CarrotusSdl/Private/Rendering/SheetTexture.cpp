#include "Rendering/SheetTexture.h"

#include "Kit/Gpu/GpuTextures.h"

#include <SDL3/SDL_error.h>

#include <cstring>

namespace Carrotus::Sdl
{
	bool FSheetTexture::Send(SDL_GPUCopyPass* Copy, const FImageSheet& Sheet, uint32 Number)
	{
		const FSheetSent::FNews News = Sent.Take(Sheet, Number);
		const bool bSent = News.bIsAnother ? SendWhole(Copy, Sheet) : News.Places.empty() || SendPlaces(Copy, Sheet, News.Places);
		if (!bSent)
		{
			// All of it is tried again with the next frame.
			Sent = {};
		}
		return bSent;
	}

	bool FSheetTexture::SendWhole(SDL_GPUCopyPass* Copy, const FImageSheet& Sheet)
	{
		if (Sheet.Height() > SdlKit::MostTextureSize)
		{
			return SDL_SetError("The game's pictures take %d rows, more than a texture has", static_cast<int>(Sheet.Height()));
		}
		Texture = SdlKit::MakeFilledTexture(Device, Copy, SDL_GPU_TEXTUREFORMAT_R8_UNORM, FImageSheet::Width, Sheet.Height(), std::as_bytes(Sheet.AllPixels()));
		return static_cast<bool>(Texture);
	}

	bool FSheetTexture::SendPlaces(SDL_GPUCopyPass* Copy, const FImageSheet& Sheet, const std::vector<FImageSheet::FPlace>& Places)
	{
		Uint32 Bytes = 0;
		for (const FImageSheet::FPlace& Place : Places)
		{
			Bytes += static_cast<Uint32>(Place.Width * Place.Height);
		}
		std::byte* const To = Transfer.Map(Device, Bytes);
		if (To == nullptr)
		{
			return false;
		}
		Uint32 Offset = 0;
		std::vector<SdlKit::FTexturePart> Parts;
		Parts.reserve(Places.size());
		for (const FImageSheet::FPlace& Place : Places)
		{
			Parts.push_back({Place.X, Place.Y, Place.Width, Place.Height, Offset, Place.Width});
			for (int32 Row = Place.Y; Row < Place.Y + Place.Height; ++Row)
			{
				std::memcpy(To + Offset, Sheet.AllPixels().data() + Row * FImageSheet::Width + Place.X, static_cast<std::size_t>(Place.Width));
				Offset += static_cast<Uint32>(Place.Width);
			}
		}
		Transfer.Unmap(Device);
		for (const SdlKit::FTexturePart& Part : Parts)
		{
			SdlKit::CopyToTexture(Copy, Transfer.Get(), Texture.Get(), Part);
		}
		return true;
	}
}
