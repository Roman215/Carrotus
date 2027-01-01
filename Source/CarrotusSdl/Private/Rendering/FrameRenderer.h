#pragma once

#include "Presentation/FrameLayout.h"
#include "Presentation/FrameShown.h"
#include "Rendering/FrameBuffers.h"
#include "Rendering/FramePipelines.h"
#include "Rendering/FrameTargets.h"
#include "Rendering/LookRenderer.h"
#include "Rendering/SheetTexture.h"

#include <memory>

namespace Carrotus::Sdl
{
	/** What a frame is drawn into, and its size in pixels. */
	struct FDrawnInto
	{
		SDL_GPUTexture* Texture = nullptr;
		int32 Width = 0;
		int32 Height = 0;
	};

	/** Draws the games' frames with SDL's GPU API, as the core's own raster has them (Presentation/ColourRaster) and with the player's looks. */
	class FFrameRenderer
	{
	public:
		/** Into targets of a format; null where the GPU cannot do it (SDL_GetError says why). */
		static std::unique_ptr<FFrameRenderer> Create(SDL_GPUDevice* Device, SDL_GPUTextureFormat Format);

		/** Records what draws a game as it is, in the middle of the target and black around it. */
		void Draw(SDL_GPUCommandBuffer* Commands, const FFrameShown& Shown, FPixelScale Scale, const FDrawnInto& Output);
		/** All of it black. */
		static void DrawNothing(SDL_GPUCommandBuffer* Commands, const FDrawnInto& Output);

	private:
		FFrameRenderer(SDL_GPUDevice* Device, SDL_GPUTextureFormat Format) : Sheet(Device), Buffers(Device), Pictures(Device, Format) {}

		std::unique_ptr<FFramePipelines> Pipelines;
		std::unique_ptr<FLookRenderer> Look;
		SdlKit::FGpuCommon Common;
		FSheetTexture Sheet;
		FFrameBuffers Buffers;
		FFramePictures Pictures;
		FFrameLayout Layout;
		/** What could not be sent has been told. */
		bool bHasTold = false;
	};
}
