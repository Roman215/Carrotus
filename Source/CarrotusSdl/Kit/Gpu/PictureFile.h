#pragma once

#include <SDL3/SDL_gpu.h>

#include <functional>
#include <vector>

namespace SdlKit
{
	/** The format of the pictures DrawPicture draws. */
	inline constexpr SDL_GPUTextureFormat PictureFormat = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;

	/** Records what draws a picture into Target. */
	using FDrawPicture = std::function<void(SDL_GPUCommandBuffer* Commands, SDL_GPUTexture* Target)>;

	/** The pixels of a picture Width x Height large, row by row, a byte each of red, green, blue and alpha; empty when it cannot be drawn
	 * (SDL_GetError says why). */
	std::vector<Uint8> DrawPicture(SDL_GPUDevice* Device, int Width, int Height, const FDrawPicture& Draw);

	/** The same saved as a PNG file at Path (UTF-8), its alpha as it was drawn; false when it cannot (SDL_GetError says why). */
	bool SavePicture(SDL_GPUDevice* Device, int Width, int Height, const FDrawPicture& Draw, const char* Path);
}
