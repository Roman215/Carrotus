#include "Rendering/FrameRenderer.h"

#include "Kit/Gpu/RenderPass.h"
#include "Rendering/FramePainter.h"

#include <SDL3/SDL_log.h>

#include <algorithm>

namespace Carrotus::Sdl
{
	std::unique_ptr<FFrameRenderer> FFrameRenderer::Create(SDL_GPUDevice* Device, SDL_GPUTextureFormat Format)
	{
		std::unique_ptr<FFrameRenderer> Made(new FFrameRenderer(Device, Format));
		Made->Pipelines = FFramePipelines::Create(Device, Format);
		Made->Look = Made->Pipelines ? FLookRenderer::Create(Device, Format) : nullptr;
		return Made->Look && Made->Common.Create(Device) ? std::move(Made) : nullptr;
	}

	void FFrameRenderer::DrawNothing(SDL_GPUCommandBuffer* Commands, const FDrawnInto& Output)
	{
		SdlKit::FRenderPass::OnBlack(Commands, Output.Texture, Output.Width, Output.Height);
	}

	void FFrameRenderer::Draw(SDL_GPUCommandBuffer* Commands, const FFrameShown& Shown, FPixelScale Scale, const FDrawnInto& Output)
	{
		Layout.LayOut(Shown.Latest, Shown.Previous, Shown.Alpha, Shown.Sheet, Scale);
		const FFrameForCard Frame(Layout, Shown.Latest, Shown.Sheet, Scale, Shown.Look);
		SDL_GPUCopyPass* const Copy = SDL_BeginGPUCopyPass(Commands);
		const bool bSent = Sheet.Send(Copy, Shown.Sheet, Shown.SheetNumber) && Buffers.Send(Copy, Frame);
		SDL_EndGPUCopyPass(Copy);
		if (!bSent)
		{
			if (!std::exchange(bHasTold, true))
			{
				SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "A picture cannot be drawn: %s", SDL_GetError());
			}
			DrawNothing(Commands, Output);
			return;
		}

		Pictures.Begin(Frame.Size);
		FDrawnTexture OfWindow{Output.Texture};
		const FFrameTarget Window{&OfWindow, nullptr, nullptr, Output.Width, Output.Height, {(Output.Width - Frame.Size[0]) / 2, (Output.Height - Frame.Size[1]) / 2}};
		FFramePainter Painter({*Pipelines, Common, Sheet.Get(), Buffers, Pictures}, Commands, Frame);
		const bool bHasLook = !Frame.Look.IsPlain();
		// What is bent over the views' pictures is read from what it is drawn into, which a window does not allow.
		const bool bBendsInFront = std::ranges::any_of(Frame.FrontRuns, [](const FFrameForCard::FRun& Run) { return Run.bBends; });
		if (!bHasLook && !bBendsInFront)
		{
			Painter.DrawInto(Window);
			return;
		}
		FDrawnTexture Colours{Pictures.Whole()}, Places{bHasLook ? Pictures.PlacesOfWhole() : nullptr}, Shine{bHasLook ? Pictures.Shine() : nullptr};
		if (Colours.Texture == nullptr || (bHasLook && (Places.Texture == nullptr || Shine.Texture == nullptr)))
		{
			DrawNothing(Commands, Output);
			return;
		}
		Shine.bIsKept = Frame.Look.bGlows || Frame.Look.bLights;
		const FFrameTarget Whole{&Colours, bHasLook ? &Places : nullptr, bHasLook ? &Shine : nullptr, Frame.Size[0], Frame.Size[1], {}};
		Painter.DrawInto(Whole);
		Look->Draw(Commands, Frame, Pictures, Whole, Window);
	}
}
