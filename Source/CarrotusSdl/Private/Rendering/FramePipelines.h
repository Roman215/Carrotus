#pragma once

#include "Kit/Gpu/Gpu.h"
#include "Kit/Gpu/GpuResource.h"

#include <array>
#include <memory>
#include <thread>

namespace Carrotus::Sdl
{
	/** What a pass over a frame draws. */
	enum class EFramePass
	{
		Quads,
		/** One that shows what lies below it bent. */
		Bent,
		Ground,
		Floor,
		Backdrop,
		/** A view's picture through its water and light. */
		Finish,
	};
	inline constexpr std::size_t FramePasses = 6;

	/** How the passes are drawn: for the picture that is seen, or for one a look is laid on, which is told more. */
	enum class EFrameKind
	{
		Plain,
		ForLook,
		/** The same, with what lies behind everything looked up for each pixel of the display. */
		ForLookFinely,
	};
	inline constexpr std::size_t FrameKinds = 3;

	/** A picture that a look is laid on has the places in the game's pixels beside its colours, and what of them shines. */
	inline constexpr SDL_GPUTextureFormat PlacesFormat = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
	inline constexpr std::size_t TargetsForLook = 3;

	/** All that the passes over a frame are drawn with. Those for a look are made beside the game, which seldom needs them at once. */
	class FFramePipelines
	{
	public:
		/** For colours of a format; null where the GPU takes the plain ones not (SDL_GetError says why). */
		static std::unique_ptr<FFramePipelines> Create(SDL_GPUDevice* Device, SDL_GPUTextureFormat Colours);
		~FFramePipelines();

		/** Null where the GPU does not take it. */
		SDL_GPUGraphicsPipeline* Find(EFramePass Pass, EFrameKind Kind);

	private:
		FFramePipelines(SDL_GPUDevice* InDevice, SDL_GPUTextureFormat InColours) : Device(InDevice), Colours(InColours) {}
		bool Make(EFrameKind Kind);

		SDL_GPUDevice* Device;
		SDL_GPUTextureFormat Colours;
		std::array<std::array<SdlKit::FGpuPipeline, FramePasses>, FrameKinds> All;
		std::thread Maker;
	};

	/** A pipeline of two shaders whose vertices the first makes by itself; empty where the GPU does not take it, which the log tells. */
	SdlKit::FGpuPipeline MakePipeline(SDL_GPUDevice* Device, SDL_GPUShader* Vertex, SDL_GPUShader* Pixel, std::span<const SDL_GPUColorTargetDescription> Targets);
	/** A target whose colours are put down as they are; what is drawn into leaves its alpha as it was. */
	SDL_GPUColorTargetDescription ColoursOver(SDL_GPUTextureFormat Format);
}
