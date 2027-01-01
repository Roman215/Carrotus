#include "Rendering/FramePipelines.h"

#include "FrameBehindBackdropPS.h"
#include "FrameBehindBackdropPS_FOR_LOOK.h"
#include "FrameBehindBackdropPS_FOR_LOOK_FINELY.h"
#include "FrameBehindFloorPS.h"
#include "FrameBehindFloorPS_FOR_LOOK.h"
#include "FrameBehindGroundPS.h"
#include "FrameBehindGroundPS_FOR_LOOK.h"
#include "FrameBehindGroundPS_FOR_LOOK_FINELY.h"
#include "FrameQuadBendPS.h"
#include "FrameQuadMainPS.h"
#include "FrameQuadMainPS_FOR_LOOK.h"
#include "FrameQuadMainVS.h"
#include "FrameViewFinishPS.h"
#include "FrameViewFinishPS_FOR_LOOK.h"
#include "FrameViewMainVS.h"

#include <SDL3/SDL_log.h>

namespace Carrotus::Sdl
{
	namespace
	{
		struct FStage
		{
			SdlKit::FShaderCode Code;
			SdlKit::FShaderBindings Bindings;
		};

#define CARROTUS_SHADER(Name, Entry) {Name##Spirv, Name##Msl, Entry}

		constexpr SdlKit::FShaderBindings QuadCorners{0, 0, 1, 1}, Corners{0, 0, 0, 1}, OfQuads{2, 0, 1, 1}, OfSheet{1, 0, 2, 1}, OfPicture{2, 0, 4, 1};
		constexpr SDL_GPUColorComponentFlags JustColours = SDL_GPU_COLORCOMPONENT_R | SDL_GPU_COLORCOMPONENT_G | SDL_GPU_COLORCOMPONENT_B;

		FStage VertexOf(EFramePass Pass)
		{
			return Pass == EFramePass::Quads || Pass == EFramePass::Bent ? FStage{CARROTUS_SHADER(FrameQuadMainVS, "MainVS"), QuadCorners}
				: FStage{CARROTUS_SHADER(FrameViewMainVS, "MainVS"), Corners};
		}

		FStage PixelOf(EFramePass Pass, EFrameKind Kind)
		{
			const bool bLook = Kind != EFrameKind::Plain, bFinely = Kind == EFrameKind::ForLookFinely;
			switch (Pass)
			{
			case EFramePass::Quads:
				return {bLook ? SdlKit::FShaderCode CARROTUS_SHADER(FrameQuadMainPS_FOR_LOOK, "MainPS") : SdlKit::FShaderCode CARROTUS_SHADER(FrameQuadMainPS, "MainPS"), OfQuads};
			case EFramePass::Bent: return {CARROTUS_SHADER(FrameQuadBendPS, "BendPS"), OfQuads};
			case EFramePass::Ground:
				return {bFinely ? SdlKit::FShaderCode CARROTUS_SHADER(FrameBehindGroundPS_FOR_LOOK_FINELY, "GroundPS")
					: bLook ? SdlKit::FShaderCode CARROTUS_SHADER(FrameBehindGroundPS_FOR_LOOK, "GroundPS") : SdlKit::FShaderCode CARROTUS_SHADER(FrameBehindGroundPS, "GroundPS"), OfSheet};
			case EFramePass::Floor:
				return {bLook ? SdlKit::FShaderCode CARROTUS_SHADER(FrameBehindFloorPS_FOR_LOOK, "FloorPS") : SdlKit::FShaderCode CARROTUS_SHADER(FrameBehindFloorPS, "FloorPS"), OfSheet};
			case EFramePass::Backdrop:
				return {bFinely ? SdlKit::FShaderCode CARROTUS_SHADER(FrameBehindBackdropPS_FOR_LOOK_FINELY, "BackdropPS")
					: bLook ? SdlKit::FShaderCode CARROTUS_SHADER(FrameBehindBackdropPS_FOR_LOOK, "BackdropPS") : SdlKit::FShaderCode CARROTUS_SHADER(FrameBehindBackdropPS, "BackdropPS"), OfSheet};
			default:
				return {bLook ? SdlKit::FShaderCode CARROTUS_SHADER(FrameViewFinishPS_FOR_LOOK, "FinishPS") : SdlKit::FShaderCode CARROTUS_SHADER(FrameViewFinishPS, "FinishPS"), OfPicture};
			}
		}

#undef CARROTUS_SHADER

		SDL_GPUColorTargetDescription Untouched(SDL_GPUTextureFormat Format)
		{
			SDL_GPUColorTargetDescription Made{};
			Made.format = Format;
			Made.blend_state.enable_color_write_mask = true;
			return Made;
		}

		/** The shader's colour laid over as much of what is there as its alpha says. */
		SDL_GPUColorTargetDescription Laid(SDL_GPUTextureFormat Format)
		{
			SDL_GPUColorTargetDescription Made = ColoursOver(Format);
			SDL_GPUColorTargetBlendState& Blend = Made.blend_state;
			Blend.enable_blend = true;
			Blend.color_blend_op = Blend.alpha_blend_op = SDL_GPU_BLENDOP_ADD;
			Blend.src_color_blendfactor = Blend.src_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE;
			Blend.dst_color_blendfactor = Blend.dst_alpha_blendfactor = SDL_GPU_BLENDFACTOR_SRC_ALPHA;
			return Made;
		}

		std::array<SDL_GPUColorTargetDescription, TargetsForLook> TargetsOf(EFramePass Pass, SDL_GPUTextureFormat Colours)
		{
			SDL_GPUColorTargetDescription Places{};
			Places.format = PlacesFormat;
			switch (Pass)
			{
			case EFramePass::Quads: return {Laid(Colours), Places, Laid(Colours)};
			// It shows what is there anyway, moved by whole pixels of the game.
			case EFramePass::Bent: return {ColoursOver(Colours), Untouched(PlacesFormat), Untouched(Colours)};
			default: return {ColoursOver(Colours), Places, Untouched(Colours)};
			}
		}
	}

	SDL_GPUColorTargetDescription ColoursOver(SDL_GPUTextureFormat Format)
	{
		SDL_GPUColorTargetDescription Made = Untouched(Format);
		Made.blend_state.color_write_mask = JustColours;
		return Made;
	}

	SdlKit::FGpuPipeline MakePipeline(SDL_GPUDevice* Device, SDL_GPUShader* Vertex, SDL_GPUShader* Pixel, std::span<const SDL_GPUColorTargetDescription> Targets)
	{
		SDL_GPUGraphicsPipelineCreateInfo Info{};
		Info.vertex_shader = Vertex;
		Info.fragment_shader = Pixel;
		Info.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
		Info.rasterizer_state.fill_mode = SDL_GPU_FILLMODE_FILL;
		Info.rasterizer_state.cull_mode = SDL_GPU_CULLMODE_NONE;
		Info.multisample_state.sample_count = SDL_GPU_SAMPLECOUNT_1;
		Info.target_info.color_target_descriptions = Targets.data();
		Info.target_info.num_color_targets = static_cast<Uint32>(Targets.size());
		SdlKit::FGpuPipeline Made(Device, Vertex != nullptr && Pixel != nullptr ? SDL_CreateGPUGraphicsPipeline(Device, &Info) : nullptr);
		if (!Made)
		{
			SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "Something cannot be drawn: %s", SDL_GetError());
		}
		return Made;
	}

	std::unique_ptr<FFramePipelines> FFramePipelines::Create(SDL_GPUDevice* Device, SDL_GPUTextureFormat Colours)
	{
		std::unique_ptr<FFramePipelines> Made(new FFramePipelines(Device, Colours));
		if (!Made->Make(EFrameKind::Plain))
		{
			return nullptr;
		}
		Made->Maker = std::thread([Pipelines = Made.get()]
		{
			Pipelines->Make(EFrameKind::ForLook);
			Pipelines->Make(EFrameKind::ForLookFinely);
		});
		return Made;
	}

	FFramePipelines::~FFramePipelines()
	{
		if (Maker.joinable())
		{
			Maker.join();
		}
	}

	bool FFramePipelines::Make(EFrameKind Kind)
	{
		bool bMade = true;
		for (std::size_t Index = 0; Index < FramePasses; ++Index)
		{
			const EFramePass Pass = static_cast<EFramePass>(Index);
			// But for these two both kinds for a look are the same.
			if (Kind == EFrameKind::ForLookFinely && Pass != EFramePass::Ground && Pass != EFramePass::Backdrop)
			{
				continue;
			}
			const FStage Vertex = VertexOf(Pass), Pixel = PixelOf(Pass, Kind);
			const SdlKit::FGpuShader First(Device, SdlKit::CreateShader(Device, Vertex.Code, SDL_GPU_SHADERSTAGE_VERTEX, Vertex.Bindings));
			const SdlKit::FGpuShader Second(Device, SdlKit::CreateShader(Device, Pixel.Code, SDL_GPU_SHADERSTAGE_FRAGMENT, Pixel.Bindings));
			const auto Targets = TargetsOf(Pass, Colours);
			SdlKit::FGpuPipeline& Into = All[static_cast<std::size_t>(Kind)][Index];
			Into = MakePipeline(Device, First.Get(), Second.Get(), std::span(Targets).first(Kind == EFrameKind::Plain ? 1 : TargetsForLook));
			bMade = bMade && Into;
		}
		return bMade;
	}

	SDL_GPUGraphicsPipeline* FFramePipelines::Find(EFramePass Pass, EFrameKind Kind)
	{
		if (Kind != EFrameKind::Plain && Maker.joinable())
		{
			Maker.join();
		}
		const bool bIsBehind = Pass == EFramePass::Ground || Pass == EFramePass::Backdrop;
		const EFrameKind Its = Kind == EFrameKind::ForLookFinely && !bIsBehind ? EFrameKind::ForLook : Kind;
		return All[static_cast<std::size_t>(Its)][static_cast<std::size_t>(Pass)].Get();
	}
}
