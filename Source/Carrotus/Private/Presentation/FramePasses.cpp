#include "Presentation/FramePasses.h"

#include "Presentation/FramePass.h"
#include "Presentation/LookPasses.h"

namespace
{
	BEGIN_SHADER_PARAMETER_STRUCT(FQuadParameters, )
		SHADER_PARAMETER_STRUCT_INCLUDE(FPassParameters, Pass)
		SHADER_PARAMETER_RDG_BUFFER_SRV(StructuredBuffer<int4>, Quads)
		SHADER_PARAMETER(uint32, FirstQuad)
		SHADER_PARAMETER(uint32, bSmoothsRows)
		SHADER_PARAMETER_RDG_TEXTURE(Texture2D, Behind)
		SHADER_PARAMETER(FIntVector4, SeenThrough)
	END_SHADER_PARAMETER_STRUCT()

	BEGIN_SHADER_PARAMETER_STRUCT(FViewParameters, )
		SHADER_PARAMETER_STRUCT_INCLUDE(FPassParameters, Pass)
		SHADER_PARAMETER(FIntVector4, View)
		SHADER_PARAMETER_RDG_BUFFER_SRV(StructuredBuffer<int4>, GroundRows)
		SHADER_PARAMETER(FIntPoint, GroundPlace)
		SHADER_PARAMETER(FIntVector, GroundFar)
		SHADER_PARAMETER(FVector2f, GroundMiddle)
		SHADER_PARAMETER(FVector2f, GroundSeenAt)
		SHADER_PARAMETER(float, GroundSway)
		SHADER_PARAMETER(FIntPoint, FloorMap)
		SHADER_PARAMETER(FIntVector, FloorTiles)
		SHADER_PARAMETER(FVector2f, FloorPlace)
		SHADER_PARAMETER(FVector2f, FloorSeenAt)
		SHADER_PARAMETER(float, FloorHorizon)
		SHADER_PARAMETER(FVector2f, FloorAhead)
		SHADER_PARAMETER(FVector2f, FloorAside)
		SHADER_PARAMETER(int32, FloorKnown)
		SHADER_PARAMETER(int32, FloorEvery)
		SHADER_PARAMETER(FVector4f, FloorShadow)
		SHADER_PARAMETER(FIntPoint, BackdropPlace)
		SHADER_PARAMETER(FIntPoint, BackdropStep)
		SHADER_PARAMETER_RDG_TEXTURE(Texture2D, Picture)
		SHADER_PARAMETER_RDG_TEXTURE(Texture2D<uint>, PicturePlaces)
		SHADER_PARAMETER(FIntPoint, PictureCorner)
		SHADER_PARAMETER(int32, WaterSurface)
		SHADER_PARAMETER_RDG_BUFFER_SRV(StructuredBuffer<uint>, WaterRows)
		SHADER_PARAMETER_RDG_BUFFER_SRV(StructuredBuffer<int>, WaterWave)
		SHADER_PARAMETER(uint32, WaterColours)
		SHADER_PARAMETER_RDG_BUFFER_SRV(StructuredBuffer<uint>, LightCorners)
		SHADER_PARAMETER(int32, LightAcross)
	END_SHADER_PARAMETER_STRUCT()

	/** Whether a pass also tells what the look of the finished picture needs to know. */
	class FForLook : SHADER_PERMUTATION_BOOL("FOR_LOOK");
	/** Whether it looks up what it draws for each pixel of the display instead of for each of the game. */
	class FFinely : SHADER_PERMUTATION_BOOL("FINELY");

	class FQuadVS final : public FGlobalShader
	{
	public:
		DECLARE_GLOBAL_SHADER(FQuadVS);
		SHADER_USE_PARAMETER_STRUCT(FQuadVS, FGlobalShader);
		using FParameters = FQuadParameters;
	};

	class FQuadPS final : public FGlobalShader
	{
	public:
		DECLARE_GLOBAL_SHADER(FQuadPS);
		SHADER_USE_PARAMETER_STRUCT(FQuadPS, FGlobalShader);
		using FPermutationDomain = TShaderPermutationDomain<FForLook>;
		using FParameters = FQuadParameters;
	};

	class FBendPS final : public FGlobalShader
	{
	public:
		DECLARE_GLOBAL_SHADER(FBendPS);
		SHADER_USE_PARAMETER_STRUCT(FBendPS, FGlobalShader);
		using FParameters = FQuadParameters;
	};

	class FViewVS final : public FGlobalShader
	{
	public:
		DECLARE_GLOBAL_SHADER(FViewVS);
		SHADER_USE_PARAMETER_STRUCT(FViewVS, FGlobalShader);
		using FParameters = FViewParameters;
	};

	class FGroundPS final : public FGlobalShader
	{
	public:
		DECLARE_GLOBAL_SHADER(FGroundPS);
		SHADER_USE_PARAMETER_STRUCT(FGroundPS, FGlobalShader);
		using FPermutationDomain = TShaderPermutationDomain<FForLook, FFinely>;
		using FParameters = FViewParameters;
	};

	class FFloorPS final : public FGlobalShader
	{
	public:
		DECLARE_GLOBAL_SHADER(FFloorPS);
		SHADER_USE_PARAMETER_STRUCT(FFloorPS, FGlobalShader);
		using FPermutationDomain = TShaderPermutationDomain<FForLook>;
		using FParameters = FViewParameters;
	};

	class FBackdropPS final : public FGlobalShader
	{
	public:
		DECLARE_GLOBAL_SHADER(FBackdropPS);
		SHADER_USE_PARAMETER_STRUCT(FBackdropPS, FGlobalShader);
		using FPermutationDomain = TShaderPermutationDomain<FForLook, FFinely>;
		using FParameters = FViewParameters;
	};

	class FFinishPS final : public FGlobalShader
	{
	public:
		DECLARE_GLOBAL_SHADER(FFinishPS);
		SHADER_USE_PARAMETER_STRUCT(FFinishPS, FGlobalShader);
		using FPermutationDomain = TShaderPermutationDomain<FForLook>;
		using FParameters = FViewParameters;
	};

	class FFramePainter
	{
	public:
		FFramePainter(FRDGBuilder& InGraphBuilder, const Carrotus::FFrameForCard& InFrame, FRHITexture* InSheet)
			: GraphBuilder(InGraphBuilder)
			, Frame(InFrame)
			, Size(ToEngine(InFrame.Size))
			, DisplayPixels(ToEngine(InFrame.Scale))
			, Sheet(InSheet)
			, Colours(Send(TEXT("FrameColours"), Frame.Colours))
			, Quads(Send(TEXT("FrameQuads"), Frame.Quads))
		{
		}

		void Draw(const FFrameTarget& Window)
		{
			if (Frame.Look.IsPlain())
			{
				DrawInto(Window);
				return;
			}
			FFrameTarget Whole = MakeTarget(TEXT("FrameWhole"), true);
			if (Frame.Look.bGlows || Frame.Look.bLights)
			{
				Whole.Shine = MakeTexture(TEXT("FrameShine"));
				AddClearRenderTargetPass(GraphBuilder, Whole.Shine, FLinearColor::Black);
			}
			DrawInto(Whole);
			AddLookPasses(GraphBuilder, Frame, Whole, Window);
		}

	private:
		void DrawInto(const FFrameTarget& Window)
		{
			if (Frame.NeedsPicture())
			{
				FFrameTarget Picture = MakeTarget(TEXT("FramePicture"), Window.Places != nullptr);
				Picture.Shine = Window.Shine;
				DrawPicture(Picture);
				Finish(Picture, Window);
			}
			else
			{
				DrawPicture(Window);
			}
			DrawRuns(Frame.FrontRuns, Window);
		}

		template <typename T>
		FRDGBufferSRVRef Send(const TCHAR* Name, const std::vector<T>& Parts)
		{
			// A buffer cannot be empty.
			static const T Nothing{};
			const int32 Count = FMath::Max(static_cast<int32>(Parts.size()), 1);
			const T* const Data = Parts.empty() ? &Nothing : Parts.data();
			return GraphBuilder.CreateSRV(CreateStructuredBuffer(GraphBuilder, Name, sizeof(T), Count, Data, sizeof(T) * Count, ERDGInitialDataFlags::NoCopy));
		}

		FRDGTextureRef MakeTexture(const TCHAR* Name)
		{
			return GraphBuilder.CreateTexture(FRDGTextureDesc::Create2D(Size, PF_B8G8R8A8, FClearValueBinding::Black,
				ETextureCreateFlags::RenderTargetable | ETextureCreateFlags::ShaderResource), Name);
		}

		FFrameTarget MakeTarget(const TCHAR* Name, bool bWithPlaces)
		{
			FFrameTarget Made;
			Made.Texture = MakeTexture(Name);
			AddClearRenderTargetPass(GraphBuilder, Made.Texture, FLinearColor::Black);
			if (bWithPlaces)
			{
				Made.Places = GraphBuilder.CreateTexture(FRDGTextureDesc::Create2D(Size, PF_R32_UINT, FClearValueBinding::Black,
					ETextureCreateFlags::RenderTargetable | ETextureCreateFlags::ShaderResource), TEXT("FramePlaces"));
				AddClearRenderTargetPass(GraphBuilder, Made.Places);
			}
			return Made;
		}

		template <typename TShader>
		static typename TShader::FPermutationDomain KindFor(const FFrameTarget& Target)
		{
			typename TShader::FPermutationDomain Kind;
			Kind.template Set<FForLook>(Target.Places != nullptr);
			return Kind;
		}

		template <typename TShader>
		typename TShader::FPermutationDomain KindBehind(const FFrameTarget& Target) const
		{
			typename TShader::FPermutationDomain Kind = KindFor<TShader>(Target);
			Kind.template Set<FFinely>(Frame.bIsFineBehind);
			return Kind;
		}

		template <typename FParameters>
		FParameters* MakeParameters(const FFrameTarget& Target)
		{
			FParameters* const Made = GraphBuilder.AllocParameters<FParameters>();
			const FIntPoint Extent = Target.Texture->Desc.Extent;
			Made->Pass.Sheet = Sheet;
			Made->Pass.Colours = Colours;
			Made->Pass.Corner = Target.Corner;
			Made->Pass.PerTargetPixel = FVector2f(2.0f / Extent.X, 2.0f / Extent.Y);
			Made->Pass.DisplayPixels = DisplayPixels;
			Made->Pass.RenderTargets[0] = FRenderTargetBinding(Target.Texture, ERenderTargetLoadAction::ELoad);
			if (Target.Places != nullptr)
			{
				Made->Pass.RenderTargets[1] = FRenderTargetBinding(Target.Places, ERenderTargetLoadAction::ELoad);
			}
			return Made;
		}

		/** What lies behind everything, and all that lies below what the views do to their pictures. */
		void DrawPicture(const FFrameTarget& Target)
		{
			for (const Carrotus::FViewForCard& View : Frame.Views)
			{
				if (View.bHasBackdrop)
				{
					FViewParameters* const Pass = MakeViewParameters(View.Window, Target);
					Pass->BackdropPlace = ToEngine(View.BackdropPlace);
					Pass->BackdropStep = ToEngine(View.BackdropStep);
					AddPass<FViewVS, FBackdropPS>(GraphBuilder, RDG_EVENT_NAME("GameBackdrop"), Pass, Target.Texture->Desc.Extent, 1, KindBehind<FBackdropPS>(Target));
				}
				if (View.HasGround())
				{
					FViewParameters* const Pass = MakeViewParameters(View.Window, Target);
					Pass->GroundRows = Send(TEXT("GroundRows"), View.GroundRows);
					Pass->GroundPlace = ToEngine(View.GroundPlace);
					Pass->GroundFar = ToEngine(View.GroundFar);
					Pass->GroundMiddle = ToEngine(View.GroundMiddle);
					Pass->GroundSeenAt = ToEngine(View.GroundSeenAt);
					Pass->GroundSway = View.GroundSway;
					AddPass<FViewVS, FGroundPS>(GraphBuilder, RDG_EVENT_NAME("GameGround"), Pass, Target.Texture->Desc.Extent, 1, KindBehind<FGroundPS>(Target));
				}
				if (View.Floor)
				{
					DrawFloor(*View.Floor, View.Window, Target);
				}
			}
			DrawRuns(Frame.Runs, Target);
		}

		void DrawFloor(const Carrotus::FFloorForCard& Floor, Carrotus::FBox Window, const FFrameTarget& Target)
		{
			const int32 Above = Floor.FirstRow * Frame.Scale.Y;
			Window.Y += Above;
			Window.Height -= Above;
			FViewParameters* const Pass = MakeViewParameters(Window, Target);
			Pass->FloorMap = ToEngine(Floor.Map);
			Pass->FloorTiles = ToEngine(Floor.Tiles);
			Pass->FloorPlace = ToEngine(Floor.Place);
			Pass->FloorSeenAt = ToEngine(Floor.SeenAt);
			Pass->FloorHorizon = Floor.Horizon;
			Pass->FloorAhead = ToEngine(Floor.Ahead);
			Pass->FloorAside = ToEngine(Floor.Aside);
			Pass->FloorKnown = Floor.Known;
			Pass->FloorEvery = Floor.Every;
			Pass->FloorShadow = ToEngine(Floor.Shadow);
			AddPass<FViewVS, FFloorPS>(GraphBuilder, RDG_EVENT_NAME("GameFloor"), Pass, Target.Texture->Desc.Extent, 1, KindFor<FFloorPS>(Target));
		}

		void DrawRuns(const std::vector<Carrotus::FFrameForCard::FRun>& Runs, const FFrameTarget& Target)
		{
			for (const Carrotus::FFrameForCard::FRun& Run : Runs)
			{
				FQuadParameters* const Pass = MakeParameters<FQuadParameters>(Target);
				Pass->Quads = Quads;
				Pass->FirstQuad = Run.First;
				Pass->bSmoothsRows = Frame.Look.bSmooths ? 1 : 0;
				if (Run.bBends)
				{
					const FIntVector Seen(Run.SeenThrough.X + Target.Corner.X, Run.SeenThrough.Y + Target.Corner.Y, 0);
					FRDGTextureRef& Behind = BehindOf(Target.Texture);
					FRHICopyTextureInfo Part;
					Part.Size = FIntVector(Run.SeenThrough.Width, Run.SeenThrough.Height, 1);
					Part.SourcePosition = Part.DestPosition = Seen;
					AddCopyTexturePass(GraphBuilder, Target.Texture, Behind, Part);
					Pass->Behind = Behind;
					Pass->SeenThrough = FIntVector4(Seen.X, Seen.Y, Part.Size.X, Part.Size.Y);
					// It shows what is there anyway, moved by whole pixels of the game.
					Pass->Pass.RenderTargets[1] = {};
					AddPass<FQuadVS, FBendPS>(GraphBuilder, RDG_EVENT_NAME("GameBubble"), Pass, Target.Texture->Desc.Extent, Run.Count);
				}
				else
				{
					if (Target.Shine != nullptr)
					{
						Pass->Pass.RenderTargets[2] = FRenderTargetBinding(Target.Shine, ERenderTargetLoadAction::ELoad);
					}
					AddPass<FQuadVS, FQuadPS>(GraphBuilder, RDG_EVENT_NAME("GameFrame"), Pass, Target.Texture->Desc.Extent, Run.Count, KindFor<FQuadPS>(Target));
				}
			}
		}

		/** Room for a copy of what has been drawn into a texture. */
		FRDGTextureRef& BehindOf(FRDGTextureRef Drawn)
		{
			FRDGTextureRef& Behind = AllBehind.FindOrAdd(Drawn);
			if (Behind == nullptr)
			{
				FRDGTextureDesc Desc = FRDGTextureDesc::Create2D(Drawn->Desc.Extent, Drawn->Desc.Format, FClearValueBinding::Black, TexCreate_ShaderResource);
				Behind = GraphBuilder.CreateTexture(Desc, TEXT("FrameBehind"));
			}
			return Behind;
		}

		FViewParameters* MakeViewParameters(const Carrotus::FBox& Window, const FFrameTarget& Target)
		{
			FViewParameters* const Made = MakeParameters<FViewParameters>(Target);
			Made->View = FIntVector4(Window.X + Target.Corner.X, Window.Y + Target.Corner.Y, Window.Width, Window.Height);
			return Made;
		}

		/** Brings the picture into the window, through the water and the light of its views. */
		void Finish(const FFrameTarget& Picture, const FFrameTarget& Window)
		{
			if (Frame.HasRoomBesideViews())
			{
				Carrotus::FViewForCard All;
				All.Window = {0, 0, Size.X, Size.Y};
				All.WaterSurface = Size.Y;
				FinishView(All, Picture, Window);
			}
			for (const Carrotus::FViewForCard& View : Frame.Views)
			{
				FinishView(View, Picture, Window);
			}
		}

		void FinishView(const Carrotus::FViewForCard& View, const FFrameTarget& Picture, const FFrameTarget& Window)
		{
			static const std::vector<int32> Wave(Carrotus::WaterWave().begin(), Carrotus::WaterWave().end());
			FViewParameters* const Pass = MakeViewParameters(View.Window, Window);
			Pass->Picture = Picture.Texture;
			Pass->PicturePlaces = Picture.Places;
			Pass->PictureCorner = FIntPoint(View.Window.X, View.Window.Y);
			Pass->WaterSurface = View.WaterSurface;
			Pass->WaterRows = Send(TEXT("WaterRows"), View.WaterRows);
			Pass->WaterWave = Send(TEXT("WaterWave"), Wave);
			Pass->WaterColours = View.WaterColours;
			Pass->LightCorners = Send(TEXT("LightCorners"), View.LightCorners);
			Pass->LightAcross = View.LightAcross;
			AddPass<FViewVS, FFinishPS>(GraphBuilder, RDG_EVENT_NAME("GameView"), Pass, Window.Texture->Desc.Extent, 1, KindFor<FFinishPS>(Window));
		}

		FRDGBuilder& GraphBuilder;
		const Carrotus::FFrameForCard& Frame;
		/** The picture in pixels of the display, and how many of these a pixel of the game covers. */
		const FIntPoint Size;
		const FIntPoint DisplayPixels;
		FRHITexture* Sheet;
		FRDGBufferSRVRef Colours;
		FRDGBufferSRVRef Quads;
		/** What was drawn before a bubble, to look at while it is drawn over: of the picture, and of the window. */
		TMap<FRDGTextureRef, FRDGTextureRef> AllBehind;
	};
}

IMPLEMENT_GLOBAL_SHADER(FQuadVS, "/Carrotus/Private/Frame.usf", "MainVS", SF_Vertex);
IMPLEMENT_GLOBAL_SHADER(FQuadPS, "/Carrotus/Private/Frame.usf", "MainPS", SF_Pixel);
IMPLEMENT_GLOBAL_SHADER(FBendPS, "/Carrotus/Private/Frame.usf", "BendPS", SF_Pixel);
IMPLEMENT_GLOBAL_SHADER(FViewVS, "/Carrotus/Private/FrameView.usf", "MainVS", SF_Vertex);
IMPLEMENT_GLOBAL_SHADER(FGroundPS, "/Carrotus/Private/FrameBehind.usf", "GroundPS", SF_Pixel);
IMPLEMENT_GLOBAL_SHADER(FFloorPS, "/Carrotus/Private/FrameBehind.usf", "FloorPS", SF_Pixel);
IMPLEMENT_GLOBAL_SHADER(FBackdropPS, "/Carrotus/Private/FrameBehind.usf", "BackdropPS", SF_Pixel);
IMPLEMENT_GLOBAL_SHADER(FFinishPS, "/Carrotus/Private/FrameView.usf", "FinishPS", SF_Pixel);

void DrawFrameOnCard(FRHICommandListImmediate& RHICmdList, const Carrotus::FFrameForCard& Frame, FRHITexture* Sheet, FRHITexture* Target)
{
	FRDGBuilder GraphBuilder(RHICmdList, RDG_EVENT_NAME("CarrotusFrame"));
	const FRDGTextureRef Window = RegisterExternalTexture(GraphBuilder, Target, TEXT("GameWindow"));
	AddClearRenderTargetPass(GraphBuilder, Window, FLinearColor::Black);
	const FIntPoint Corner = (Window->Desc.Extent - ToEngine(Frame.Size)) / 2;
	FFramePainter(GraphBuilder, Frame, Sheet).Draw({Window, Corner});
	GraphBuilder.Execute();
}
