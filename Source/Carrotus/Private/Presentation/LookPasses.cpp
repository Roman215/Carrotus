#include "Presentation/LookPasses.h"

#include "SystemTextures.h"

namespace
{
	BEGIN_SHADER_PARAMETER_STRUCT(FLookParameters, )
		SHADER_PARAMETER_STRUCT_INCLUDE(FPassParameters, Pass)
		SHADER_PARAMETER(FIntVector4, Window)
		SHADER_PARAMETER_RDG_TEXTURE(Texture2D, Picture)
		SHADER_PARAMETER_RDG_TEXTURE(Texture2D<uint>, Places)
		SHADER_PARAMETER_RDG_TEXTURE(Texture2D, Glow)
		SHADER_PARAMETER_RDG_TEXTURE(Texture2D, WideGlow)
		SHADER_PARAMETER_RDG_TEXTURE(Texture2D, Light)
		SHADER_PARAMETER_SAMPLER(SamplerState, Smoothly)
		SHADER_PARAMETER(FVector2f, PerGlowPixel)
		SHADER_PARAMETER(FVector2f, GlowStep)
		SHADER_PARAMETER(FVector4f, GlowBounds)
		SHADER_PARAMETER(FVector2f, PerPicturePixel)
		SHADER_PARAMETER(float, GlowStrength)
		SHADER_PARAMETER(FVector2f, PerLightPixel)
		SHADER_PARAMETER(float, LightStrength)
		SHADER_PARAMETER(int32, TubeLines)
		SHADER_PARAMETER(FIntVector4, OwnPixels)
	END_SHADER_PARAMETER_STRUCT()

	class FLookVS final : public FGlobalShader
	{
	public:
		DECLARE_GLOBAL_SHADER(FLookVS);
		SHADER_USE_PARAMETER_STRUCT(FLookVS, FGlobalShader);
		using FParameters = FLookParameters;
	};

	class FSmoothPS final : public FGlobalShader
	{
	public:
		DECLARE_GLOBAL_SHADER(FSmoothPS);
		SHADER_USE_PARAMETER_STRUCT(FSmoothPS, FGlobalShader);
		using FParameters = FLookParameters;
	};

	class FShrinkPS final : public FGlobalShader
	{
	public:
		DECLARE_GLOBAL_SHADER(FShrinkPS);
		SHADER_USE_PARAMETER_STRUCT(FShrinkPS, FGlobalShader);
		using FParameters = FLookParameters;
	};

	class FSpreadPS final : public FGlobalShader
	{
	public:
		DECLARE_GLOBAL_SHADER(FSpreadPS);
		SHADER_USE_PARAMETER_STRUCT(FSpreadPS, FGlobalShader);
		using FParameters = FLookParameters;
	};

	class FOutPS final : public FGlobalShader
	{
	public:
		DECLARE_GLOBAL_SHADER(FOutPS);
		SHADER_USE_PARAMETER_STRUCT(FOutPS, FGlobalShader);
		using FParameters = FLookParameters;
	};

	class FLookPainter
	{
	public:
		FLookPainter(FRDGBuilder& InGraphBuilder, const Carrotus::FFrameForCard& InFrame)
			: GraphBuilder(InGraphBuilder)
			, Frame(InFrame)
			, FrameSize(ToEngine(InFrame.Size))
		{
		}

		void Draw(const FFrameTarget& Whole, const FFrameTarget& Window)
		{
			FRDGTextureRef Picture = Whole.Texture;
			const Carrotus::FPixelScale Signs = Frame.OwnScales[0], Panel = Frame.OwnScales[1];
			if (Frame.HasStepsToSmooth())
			{
				Picture = MakeTexture(TEXT("FrameSmoothed"), FrameSize);
				FLookParameters* const Pass = MakeParameters({Picture}, FrameSize);
				Pass->Picture = Whole.Texture;
				Pass->Places = Whole.Places;
				Pass->OwnPixels = FIntVector4(Signs.X, Signs.Y, Panel.X, Panel.Y);
				AddPass<FLookVS, FSmoothPS>(GraphBuilder, RDG_EVENT_NAME("GameSmoothed"), Pass, FrameSize, 1);
			}
			const FRDGTextureRef Black = GSystemTextures.GetBlackDummy(GraphBuilder);
			FRDGTextureRef Glow = Black, WideGlow = Black, Light = Black;
			if (Frame.Look.bGlows)
			{
				Glow = Spread(Shrink(Whole.Shine));
				WideGlow = Spread(Shrink(Glow));
			}
			if (Frame.Look.bLights)
			{
				// Far from a small thing its light is less than a step of the usual colours.
				constexpr EPixelFormat Finer = PF_FloatR11G11B10;
				Light = Shrink(Shrink(Whole.Shine, Finer), Finer);
				for (const float Reach : Carrotus::LightReaches)
				{
					Light = Spread(Light, Reach, Finer);
				}
			}
			FLookParameters* const Pass = MakeParameters(Window, FrameSize);
			Pass->Picture = Picture;
			Pass->Places = Whole.Places;
			Pass->OwnPixels = FIntVector4(Signs.X, Signs.Y, Panel.X, Panel.Y);
			Pass->Glow = Glow;
			Pass->WideGlow = WideGlow;
			Pass->PerPicturePixel = FVector2f(1.0f / FrameSize.X, 1.0f / FrameSize.Y);
			Pass->GlowStrength = Frame.Look.bGlows ? Carrotus::GlowStrength : 0.0f;
			Pass->Light = Light;
			Pass->PerLightPixel = FVector2f(1.0f / Light->Desc.Extent.X, 1.0f / Light->Desc.Extent.Y);
			Pass->LightStrength = Frame.Look.bLights ? Carrotus::LightStrength : 0.0f;
			Pass->TubeLines = Frame.TubeLines();
			AddPass<FLookVS, FOutPS>(GraphBuilder, RDG_EVENT_NAME("GameLook"), Pass, Window.Texture->Desc.Extent, 1);
		}

	private:
		FRDGTextureRef MakeTexture(const TCHAR* Name, FIntPoint Size, EPixelFormat Format = PF_B8G8R8A8)
		{
			return GraphBuilder.CreateTexture(FRDGTextureDesc::Create2D(Size, Format, FClearValueBinding::Black,
				ETextureCreateFlags::RenderTargetable | ETextureCreateFlags::ShaderResource), Name);
		}

		FLookParameters* MakeParameters(const FFrameTarget& Target, FIntPoint Size)
		{
			FLookParameters* const Made = GraphBuilder.AllocParameters<FLookParameters>();
			const FIntPoint Extent = Target.Texture->Desc.Extent;
			Made->Pass.PerTargetPixel = FVector2f(2.0f / Extent.X, 2.0f / Extent.Y);
			Made->Pass.DisplayPixels = ToEngine(Frame.Scale);
			Made->Pass.RenderTargets[0] = FRenderTargetBinding(Target.Texture, ERenderTargetLoadAction::ELoad);
			Made->Window = FIntVector4(Target.Corner.X, Target.Corner.Y, Size.X, Size.Y);
			Made->Smoothly = TStaticSamplerState<SF_Bilinear, AM_Clamp, AM_Clamp, AM_Clamp>::GetRHI();
			return Made;
		}

		/** A quarter as wide and high. */
		FRDGTextureRef Shrink(FRDGTextureRef Shine, EPixelFormat Format = PF_B8G8R8A8)
		{
			const FIntPoint From = Shine->Desc.Extent;
			const FIntPoint Size = FIntPoint::DivideAndRoundUp(From, 4);
			const FRDGTextureRef Made = MakeTexture(TEXT("FrameGlow"), Size, Format);
			FLookParameters* const Pass = MakeParameters({Made}, Size);
			Pass->Glow = Shine;
			Pass->PerGlowPixel = FVector2f(1.0f / From.X, 1.0f / From.Y);
			AddPass<FLookVS, FShrinkPS>(GraphBuilder, RDG_EVENT_NAME("GameGlowShrunk"), Pass, Size, 1);
			return Made;
		}

		/** Across, and then down, in each lit window by itself. */
		FRDGTextureRef Spread(FRDGTextureRef Glow, float Reach = 1.0f, EPixelFormat Format = PF_B8G8R8A8)
		{
			const FIntPoint Size = Glow->Desc.Extent;
			const Carrotus::FSpreadSteps Steps = Carrotus::SpreadStepsFor(Frame.Scale, Reach);
			for (const Carrotus::FFloats2& Step : {Steps.Across, Steps.Down})
			{
				const FRDGTextureRef Made = MakeTexture(TEXT("FrameGlow"), Size, Format);
				AddClearRenderTargetPass(GraphBuilder, Made, FLinearColor::Black);
				for (const Carrotus::FBox& Window : Frame.LitWindows)
				{
					const Carrotus::FShrunkWindow Shrunk = Carrotus::ShrinkWindow(Window, Frame.Size, {Size.X, Size.Y});
					FLookParameters* const Pass = MakeParameters({Made, FIntPoint(Shrunk.Part.X, Shrunk.Part.Y)}, FIntPoint(Shrunk.Part.Width, Shrunk.Part.Height));
					Pass->Glow = Glow;
					Pass->PerGlowPixel = FVector2f(1.0f / Size.X, 1.0f / Size.Y);
					Pass->GlowStep = ToEngine(Step);
					Pass->GlowBounds = ToEngine(Shrunk.Bounds);
					AddPass<FLookVS, FSpreadPS>(GraphBuilder, RDG_EVENT_NAME("GameGlowSpread"), Pass, Size, 1);
				}
				Glow = Made;
			}
			return Glow;
		}

		FRDGBuilder& GraphBuilder;
		const Carrotus::FFrameForCard& Frame;
		const FIntPoint FrameSize;
	};
}

IMPLEMENT_GLOBAL_SHADER(FLookVS, "/Carrotus/Private/FrameLook.usf", "MainVS", SF_Vertex);
IMPLEMENT_GLOBAL_SHADER(FSmoothPS, "/Carrotus/Private/FrameLook.usf", "SmoothPS", SF_Pixel);
IMPLEMENT_GLOBAL_SHADER(FShrinkPS, "/Carrotus/Private/FrameLook.usf", "ShrinkPS", SF_Pixel);
IMPLEMENT_GLOBAL_SHADER(FSpreadPS, "/Carrotus/Private/FrameLook.usf", "SpreadPS", SF_Pixel);
IMPLEMENT_GLOBAL_SHADER(FOutPS, "/Carrotus/Private/FrameLook.usf", "OutPS", SF_Pixel);

void AddLookPasses(FRDGBuilder& GraphBuilder, const Carrotus::FFrameForCard& Frame, const FFrameTarget& Whole, const FFrameTarget& Window)
{
	FLookPainter(GraphBuilder, Frame).Draw(Whole, Window);
}
