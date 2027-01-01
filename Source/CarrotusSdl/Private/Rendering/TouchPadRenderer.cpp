#include "Rendering/TouchPadRenderer.h"

#include "Input/TouchPad.h"
#include "Kit/Gpu/FullscreenPipeline.h"
#include "Kit/Gpu/RenderPass.h"
#include "Rendering/FrameRenderer.h"

#include "TouchControlMainPS.h"

#include <cmath>
#include <utility>

namespace Carrotus::Sdl
{
	namespace
	{
		/** TouchControl.hlsl's constants. */
		struct FParameters
		{
			float Middle[2] = {};
			float Radius = 0.0f;
			uint32 Sign = 0;
			float Knob[2] = {};
			uint32 Held = 0;
			float Strength = 1.0f;
		};
		static_assert(sizeof(FParameters) == 32);

		/** The two of the shader's signs that are no ETouch. */
		constexpr uint32 CrossSign = TouchCount, StickSign = TouchCount + 1;

		/** The share of the stick's radius that the knob reaches past the bowl. */
		constexpr float KnobReaches = 0.45f;
	}

	std::unique_ptr<FTouchPadRenderer> FTouchPadRenderer::Create(SDL_GPUDevice* Device, SDL_GPUTextureFormat Format)
	{
		// Its colours come weighed by their alpha.
		SDL_GPUColorTargetBlendState Over{};
		Over.enable_blend = true;
		Over.src_color_blendfactor = Over.src_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE;
		Over.dst_color_blendfactor = Over.dst_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
		Over.color_blend_op = Over.alpha_blend_op = SDL_GPU_BLENDOP_ADD;
		std::unique_ptr<FTouchPadRenderer> Made(new FTouchPadRenderer);
		Made->Pipeline = SdlKit::MakeFullscreenPipeline(Device, {TouchControlMainPSSpirv, TouchControlMainPSMsl, "MainPS"}, {0, 0, 0, 1}, Format, Over);
		return Made->Pipeline ? std::move(Made) : nullptr;
	}

	void FTouchPadRenderer::Draw(SDL_GPUCommandBuffer* Commands, const FTouchPad& Pad, float Strength, const FDrawnInto& Output) const
	{
		const SdlKit::FRenderPass Pass = SdlKit::FRenderPass::Over(Commands, Output.Texture, Output.Width, Output.Height);
		SDL_BindGPUGraphicsPipeline(Pass.Handle(), Pipeline.Get());
		const float Heights = static_cast<float>(Output.Height);
		const bool bHasStick = Pad.Layout().bHasStick;
		for (const FTouchControl& Control : Pad.Controls())
		{
			const bool bIsStick = !Control.Does && bHasStick;
			const float X = Control.X * Heights, Y = Control.Y * Heights, Radius = Control.Radius * Heights;
			const float Far = Radius * (bIsStick ? 1.0f + KnobReaches : 1.0f) + 2.0f;
			const int Left = static_cast<int>(std::floor(X - Far)), Top = static_cast<int>(std::floor(Y - Far)), Across = static_cast<int>(std::ceil(Far * 2.0f)) + 1;
			if (!Pass.SetArea({Left, Top, Across, Across}))
			{
				continue;
			}
			const std::array<float, 2> Push = Control.Does ? std::array<float, 2>{} : Pad.Push();
			const uint32 Sign = Control.Does ? static_cast<uint32>(*Control.Does) : bIsStick ? StickSign : CrossSign;
			const FParameters Parameters{{X, Y}, Radius, Sign, {Push[0], Push[1]}, Pad.IsHeld(Control) ? 1u : 0u, Strength};
			SDL_PushGPUFragmentUniformData(Commands, 0, &Parameters, sizeof(Parameters));
			SDL_DrawGPUPrimitives(Pass.Handle(), 3, 1, 0, 0);
		}
	}
}
