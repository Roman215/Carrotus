#include "Rendering/LookRenderer.h"

#include "FrameLookMainVS.h"
#include "FrameLookOutPS.h"
#include "FrameLookShrinkPS.h"
#include "FrameLookSmoothPS.h"
#include "FrameLookSpreadPS.h"
#include "Kit/Gpu/GpuTextures.h"
#include "Kit/Gpu/RenderPass.h"
#include "Rendering/FramePipelines.h"

namespace Carrotus::Sdl
{
	namespace
	{
		constexpr Uint32 CornersOfBox = 6;

		FLookConstants TellOf(const FFrameForCard& Frame, int32 TargetWidth, int32 TargetHeight, const FBox& Window)
		{
			FLookConstants Told;
			Told.Window = {Window.X, Window.Y, Window.Width, Window.Height};
			Told.OwnPixels = {Frame.OwnScales[0].X, Frame.OwnScales[0].Y, Frame.OwnScales[1].X, Frame.OwnScales[1].Y};
			Told.PerTargetPixel = PerTargetPixelOf(TargetWidth, TargetHeight);
			Told.DisplayPixels = {Frame.Scale.X, Frame.Scale.Y};
			return Told;
		}
	}

	std::unique_ptr<FLookRenderer> FLookRenderer::Create(SDL_GPUDevice* Device, SDL_GPUTextureFormat Colours)
	{
		std::unique_ptr<FLookRenderer> Made(new FLookRenderer(Device, Colours));
		if (!Made->Common.Create(Device))
		{
			return nullptr;
		}
		// Far from a small thing its light is less than a step of the usual colours.
		constexpr SDL_GPUTextureFormat Finer = SDL_GPU_TEXTUREFORMAT_R11G11B10_UFLOAT;
		if (SDL_GPUTextureSupportsFormat(Device, Finer, SDL_GPU_TEXTURETYPE_2D, SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER))
		{
			Made->LightColours = Finer;
		}
		Made->Maker = std::thread([Look = Made.get()] { Look->MakePipelines(); });
		return Made;
	}

	FLookRenderer::~FLookRenderer()
	{
		if (Maker.joinable())
		{
			Maker.join();
		}
	}

	void FLookRenderer::MakePipelines()
	{
		constexpr SdlKit::FShaderBindings Corners{0, 0, 0, 1}, Pictures{5, 0, 0, 1};
		const auto Stage = [this](const SdlKit::FShaderCode& Code, SDL_GPUShaderStage Of, const SdlKit::FShaderBindings& Bindings)
		{
			return SdlKit::FGpuShader(Device, SdlKit::CreateShader(Device, Code, Of, Bindings));
		};
		const SdlKit::FGpuShader Vertex = Stage({FrameLookMainVSSpirv, FrameLookMainVSMsl, "MainVS"}, SDL_GPU_SHADERSTAGE_VERTEX, Corners);
		const auto Make = [&](EPass Pass, const SdlKit::FGpuShader& Pixel, SDL_GPUTextureFormat Format)
		{
			const SDL_GPUColorTargetDescription Target = ColoursOver(Format);
			Pipelines[static_cast<std::size_t>(Pass)] = MakePipeline(Device, Vertex.Get(), Pixel.Get(), {&Target, 1});
		};
		const SdlKit::FGpuShader Smooth = Stage({FrameLookSmoothPSSpirv, FrameLookSmoothPSMsl, "SmoothPS"}, SDL_GPU_SHADERSTAGE_FRAGMENT, Pictures);
		const SdlKit::FGpuShader Shrink = Stage({FrameLookShrinkPSSpirv, FrameLookShrinkPSMsl, "ShrinkPS"}, SDL_GPU_SHADERSTAGE_FRAGMENT, Pictures);
		const SdlKit::FGpuShader Spread = Stage({FrameLookSpreadPSSpirv, FrameLookSpreadPSMsl, "SpreadPS"}, SDL_GPU_SHADERSTAGE_FRAGMENT, Pictures);
		const SdlKit::FGpuShader Out = Stage({FrameLookOutPSSpirv, FrameLookOutPSMsl, "OutPS"}, SDL_GPU_SHADERSTAGE_FRAGMENT, Pictures);
		Make(EPass::Smooth, Smooth, Colours);
		Make(EPass::Shrink, Shrink, Colours);
		Make(EPass::Spread, Spread, Colours);
		Make(EPass::ShrinkLight, Shrink, LightColours);
		Make(EPass::SpreadLight, Spread, LightColours);
		Make(EPass::Out, Out, Colours);
	}

	bool FLookRenderer::MakeRoom(const FInts2& Size)
	{
		if (RoomFor == Size)
		{
			return true;
		}
		const auto Make = [this](FSmall& Into, int32 Width, int32 Height, SDL_GPUTextureFormat Format)
		{
			constexpr SDL_GPUTextureUsageFlags Usage = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER;
			Into = {SdlKit::MakeTexture(Device, Format, Width, Height, Usage), SdlKit::MakeTexture(Device, Format, Width, Height, Usage), Width, Height};
			return Into.Texture && Into.Beside;
		};
		const int32 Width = (Size[0] + 3) / 4, Height = (Size[1] + 3) / 4, LessWidth = (Width + 3) / 4, LessHeight = (Height + 3) / 4;
		const bool bMade = Make(Glow, Width, Height, Colours) && Make(WideGlow, LessWidth, LessHeight, Colours) && Make(NearLight, Width, Height, LightColours)
			&& Make(Light, LessWidth, LessHeight, LightColours);
		RoomFor = bMade ? Size : FInts2{};
		return bMade;
	}

	void FLookRenderer::DrawPass(SDL_GPURenderPass* Into, SDL_GPUCommandBuffer* Commands, EPass Pass, const FLookConstants& Told, const FRead& Read)
	{
		SDL_GPUGraphicsPipeline* const Pipeline = Pipelines[static_cast<std::size_t>(Pass)].Get();
		if (Pipeline == nullptr)
		{
			return;
		}
		const auto Of = [this](SDL_GPUTexture* Texture) { return Texture != nullptr ? Texture : Common.Clear(); };
		const std::array Bindings{Common.ReadNearest(Of(Read.Picture)), Common.ReadNearest(Of(Read.Places)), Common.ReadLinear(Of(Read.Glow)),
			Common.ReadLinear(Of(Read.WideGlow)), Common.ReadLinear(Of(Read.Light))};
		SDL_BindGPUGraphicsPipeline(Into, Pipeline);
		SDL_BindGPUFragmentSamplers(Into, 0, Bindings.data(), static_cast<Uint32>(Bindings.size()));
		SDL_PushGPUVertexUniformData(Commands, 0, &Told, sizeof(Told));
		SDL_PushGPUFragmentUniformData(Commands, 0, &Told, sizeof(Told));
		SDL_DrawGPUPrimitives(Into, CornersOfBox, 1, 0, 0);
	}

	void FLookRenderer::Shrink(SDL_GPUCommandBuffer* Commands, SDL_GPUTexture* From, int32 Width, int32 Height, const FSmall& To, EPass Pass)
	{
		FLookConstants Told;
		Told.Window = {0, 0, To.Width, To.Height};
		Told.PerTargetPixel = PerTargetPixelOf(To.Width, To.Height);
		Told.PerGlowPixel = PerPixelOf(Width, Height);
		const SdlKit::FRenderPass Into = SdlKit::FRenderPass::OnBlack(Commands, To.Texture.Get(), To.Width, To.Height);
		DrawPass(Into.Handle(), Commands, Pass, Told, {.Glow = From});
	}

	void FLookRenderer::Spread(SDL_GPUCommandBuffer* Commands, const FFrameForCard& Frame, const FSmall& Of, float Reach, EPass Pass)
	{
		const FSpreadSteps Steps = SpreadStepsFor(Frame.Scale, Reach);
		const auto Go = [&](SDL_GPUTexture* From, SDL_GPUTexture* To, const FFloats2& Step)
		{
			const SdlKit::FRenderPass Into = SdlKit::FRenderPass::OnBlack(Commands, To, Of.Width, Of.Height);
			for (const FBox& Window : Frame.LitWindows)
			{
				const FShrunkWindow Shrunk = ShrinkWindow(Window, Frame.Size, {Of.Width, Of.Height});
				FLookConstants Told = TellOf(Frame, Of.Width, Of.Height, Shrunk.Part);
				Told.PerGlowPixel = PerPixelOf(Of.Width, Of.Height);
				Told.GlowStep = Step;
				Told.GlowBounds = Shrunk.Bounds;
				DrawPass(Into.Handle(), Commands, Pass, Told, {.Glow = From});
			}
		};
		Go(Of.Texture.Get(), Of.Beside.Get(), Steps.Across);
		Go(Of.Beside.Get(), Of.Texture.Get(), Steps.Down);
	}

	void FLookRenderer::Draw(
		SDL_GPUCommandBuffer* Commands, const FFrameForCard& Frame, FFramePictures& Pictures, const FFrameTarget& Whole, const FFrameTarget& Window)
	{
		if (Maker.joinable())
		{
			Maker.join();
		}
		const int32 Width = Frame.Size[0], Height = Frame.Size[1];
		const FPictureLook& Look = Frame.Look;
		FRead Read{.Picture = Whole.Colours->Texture, .Places = Whole.Places != nullptr ? Whole.Places->Texture : nullptr};
		if (SDL_GPUTexture* const Smoothed = Frame.HasStepsToSmooth() ? Pictures.Smoothed() : nullptr)
		{
			const SdlKit::FRenderPass Into = SdlKit::FRenderPass::OnBlack(Commands, Smoothed, Width, Height);
			DrawPass(Into.Handle(), Commands, EPass::Smooth, TellOf(Frame, Width, Height, {0, 0, Width, Height}), Read);
			Read.Picture = Smoothed;
		}
		FLookConstants Told = TellOf(Frame, Window.Width, Window.Height, {Window.Corner[0], Window.Corner[1], Width, Height});
		Told.PerPicturePixel = PerPixelOf(Width, Height);
		Told.TubeLines = Frame.TubeLines();
		const bool bShines = (Look.bGlows || Look.bLights) && Whole.Shine != nullptr && MakeRoom(Frame.Size);
		if (bShines && Look.bGlows)
		{
			Shrink(Commands, Whole.Shine->Texture, Width, Height, Glow, EPass::Shrink);
			Spread(Commands, Frame, Glow, 1.0f, EPass::Spread);
			Shrink(Commands, Glow.Texture.Get(), Glow.Width, Glow.Height, WideGlow, EPass::Shrink);
			Spread(Commands, Frame, WideGlow, 1.0f, EPass::Spread);
			Read.Glow = Glow.Texture.Get();
			Read.WideGlow = WideGlow.Texture.Get();
			Told.GlowStrength = GlowStrength;
		}
		if (bShines && Look.bLights)
		{
			Shrink(Commands, Whole.Shine->Texture, Width, Height, NearLight, EPass::ShrinkLight);
			Shrink(Commands, NearLight.Texture.Get(), NearLight.Width, NearLight.Height, Light, EPass::ShrinkLight);
			for (const float Reach : LightReaches)
			{
				Spread(Commands, Frame, Light, Reach, EPass::SpreadLight);
			}
			Read.Light = Light.Texture.Get();
			Told.PerLightPixel = PerPixelOf(Light.Width, Light.Height);
			Told.LightStrength = LightStrength;
		}
		const SdlKit::FRenderPass Into = SdlKit::FRenderPass::OnBlack(Commands, Window.Colours->Texture, Window.Width, Window.Height);
		DrawPass(Into.Handle(), Commands, EPass::Out, Told, Read);
	}
}
