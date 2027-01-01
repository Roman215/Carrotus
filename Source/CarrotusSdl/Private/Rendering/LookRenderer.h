#pragma once

#include "Kit/Gpu/GpuCommon.h"
#include "Rendering/CardConstants.h"
#include "Rendering/FrameTargets.h"

#include <array>
#include <memory>
#include <thread>

namespace Carrotus::Sdl
{
	/** Brings a finished picture into the window, and does to it on the way what the player has chosen (FrameLook.hlsl). */
	class FLookRenderer
	{
	public:
		/** For colours of a format; null where the GPU cannot do it (SDL_GetError says why). */
		static std::unique_ptr<FLookRenderer> Create(SDL_GPUDevice* Device, SDL_GPUTextureFormat Colours);
		~FLookRenderer();

		/** Whole is as large as the frame, and has the places and what shines where the frame has a look. */
		void Draw(SDL_GPUCommandBuffer* Commands, const FFrameForCard& Frame, FFramePictures& Pictures, const FFrameTarget& Whole, const FFrameTarget& Window);

	private:
		enum class EPass
		{
			Smooth,
			Shrink,
			Spread,
			ShrinkLight,
			SpreadLight,
			Out,
		};
		static constexpr std::size_t PassCount = 6;

		/** A smaller picture of what shines, and room to spread it in. */
		struct FSmall
		{
			SdlKit::FGpuTexture Texture, Beside;
			int32 Width = 0;
			int32 Height = 0;
		};
		/** The textures a pass reads, in their slots; none reads all of them. */
		struct FRead
		{
			SDL_GPUTexture* Picture = nullptr;
			SDL_GPUTexture* Places = nullptr;
			SDL_GPUTexture* Glow = nullptr;
			SDL_GPUTexture* WideGlow = nullptr;
			SDL_GPUTexture* Light = nullptr;
		};

		FLookRenderer(SDL_GPUDevice* InDevice, SDL_GPUTextureFormat InColours) : Device(InDevice), Colours(InColours) {}
		void MakePipelines();
		/** Makes the smaller pictures for a frame of a size; false where the card has no room. */
		bool MakeRoom(const FInts2& Size);
		/** A quarter as wide and high. */
		void Shrink(SDL_GPUCommandBuffer* Commands, SDL_GPUTexture* From, int32 Width, int32 Height, const FSmall& To, EPass Pass);
		/** Across, and then down, in each lit window by itself. */
		void Spread(SDL_GPUCommandBuffer* Commands, const FFrameForCard& Frame, const FSmall& Of, float Reach, EPass Pass);
		void DrawPass(SDL_GPURenderPass* Into, SDL_GPUCommandBuffer* Commands, EPass Pass, const FLookConstants& Told, const FRead& Read);

		SDL_GPUDevice* Device;
		SDL_GPUTextureFormat Colours;
		SDL_GPUTextureFormat LightColours = SDL_GPU_TEXTUREFORMAT_R16G16B16A16_FLOAT;
		SdlKit::FGpuCommon Common;
		std::array<SdlKit::FGpuPipeline, PassCount> Pipelines;
		std::thread Maker;
		FInts2 RoomFor{};
		FSmall Glow, WideGlow, NearLight, Light;
	};
}
