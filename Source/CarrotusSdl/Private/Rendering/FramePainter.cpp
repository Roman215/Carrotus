#include "Rendering/FramePainter.h"

namespace Carrotus::Sdl
{
	namespace
	{
		constexpr Uint32 CornersOfBox = 6;

		SDL_GPUColorTargetInfo TargetOf(FDrawnTexture& Texture, const SDL_FColor& Fresh)
		{
			SDL_GPUColorTargetInfo Info{};
			Info.texture = Texture.Texture;
			Info.clear_color = Fresh;
			Info.load_op = Texture.bIsFresh ? SDL_GPU_LOADOP_CLEAR : Texture.bIsKept ? SDL_GPU_LOADOP_LOAD : SDL_GPU_LOADOP_DONT_CARE;
			Info.store_op = Texture.bIsKept ? SDL_GPU_STOREOP_STORE : SDL_GPU_STOREOP_DONT_CARE;
			Texture.bIsFresh = false;
			return Info;
		}
	}

	FFramePainter::FFramePainter(const FParts& InWith, SDL_GPUCommandBuffer* InCommands, const FFrameForCard& InFrame)
		: With(InWith), Commands(InCommands), Frame(InFrame)
	{
	}

	void FFramePainter::DrawInto(const FFrameTarget& Target)
	{
		if (Frame.NeedsPicture())
		{
			FDrawnTexture Colours{With.Pictures.Picture()}, Places{Target.Places != nullptr ? With.Pictures.PlacesOfPicture() : nullptr};
			if (Colours.Texture == nullptr || (Target.Places != nullptr && Places.Texture == nullptr))
			{
				return;
			}
			const FFrameTarget Picture{&Colours, Target.Places != nullptr ? &Places : nullptr, Target.Shine, Frame.Size[0], Frame.Size[1], {}};
			DrawPicture(Picture);
			Finish(Picture, Target);
		}
		else
		{
			DrawPicture(Target);
		}
		DrawRuns(Frame.FrontRuns, Target);
		End();
	}

	void FFramePainter::DrawPicture(const FFrameTarget& Target)
	{
		// Also where nothing is drawn it is black.
		Into(Target);
		for (std::size_t View = 0; View < Frame.Views.size(); ++View)
		{
			DrawBehind(View, Target);
		}
		DrawRuns(Frame.Runs, Target);
	}

	void FFramePainter::Into(const FFrameTarget& Target)
	{
		if (Pass != nullptr && Drawn == Target.Colours->Texture)
		{
			return;
		}
		End();
		constexpr SDL_FColor Black{0.0f, 0.0f, 0.0f, 1.0f}, Nowhere{0.0f, 0.0f, 0.0f, 0.0f};
		std::array<SDL_GPUColorTargetInfo, TargetsForLook> Targets{};
		Targets[0] = TargetOf(*Target.Colours, Black);
		if (Target.Places != nullptr)
		{
			Targets[1] = TargetOf(*Target.Places, Nowhere);
			Targets[2] = TargetOf(*Target.Shine, Black);
		}
		Pass = SDL_BeginGPURenderPass(Commands, Targets.data(), Target.Places != nullptr ? TargetsForLook : 1, nullptr);
		Drawn = Target.Colours->Texture;
	}

	void FFramePainter::End()
	{
		if (Pass != nullptr)
		{
			SDL_EndGPURenderPass(Pass);
			Pass = nullptr;
		}
	}

	bool FFramePainter::Use(EFramePass Of, const FFrameTarget& Target)
	{
		const EFrameKind Kind = Target.Places == nullptr ? EFrameKind::Plain : Frame.bIsFineBehind ? EFrameKind::ForLookFinely : EFrameKind::ForLook;
		SDL_GPUGraphicsPipeline* const Pipeline = With.Pipelines.Find(Of, Kind);
		if (Pipeline == nullptr)
		{
			return false;
		}
		Into(Target);
		SDL_BindGPUGraphicsPipeline(Pass, Pipeline);
		return true;
	}

	template <typename TConstants>
	void FFramePainter::Tell(const TConstants& Told)
	{
		SDL_PushGPUVertexUniformData(Commands, 0, &Told, sizeof(Told));
		SDL_PushGPUFragmentUniformData(Commands, 0, &Told, sizeof(Told));
	}

	FViewConstants FFramePainter::TellOf(const FBox& Window, const FFrameTarget& Target) const
	{
		FViewConstants Told;
		Told.View = {Window.X + Target.Corner[0], Window.Y + Target.Corner[1], Window.Width, Window.Height};
		Told.PerTargetPixel = PerTargetPixelOf(Target.Width, Target.Height);
		Told.DisplayPixels = {Frame.Scale.X, Frame.Scale.Y};
		return Told;
	}

	void FFramePainter::DrawBehind(std::size_t Index, const FFrameTarget& Target)
	{
		const FViewForCard& View = Frame.Views[Index];
		const auto Draw = [&](EFramePass Of, const FViewConstants& Told)
		{
			if (Use(Of, Target))
			{
				const SDL_GPUTextureSamplerBinding Sheet = With.Common.ReadNearest(With.Sheet);
				const std::array Lists{With.Buffers.Colours(), With.Buffers.OfView(Index).GroundRows};
				SDL_BindGPUFragmentSamplers(Pass, 0, &Sheet, 1);
				SDL_BindGPUFragmentStorageBuffers(Pass, 0, Lists.data(), static_cast<Uint32>(Lists.size()));
				Tell(Told);
				SDL_DrawGPUPrimitives(Pass, CornersOfBox, 1, 0, 0);
			}
		};
		if (View.bHasBackdrop)
		{
			FViewConstants Told = TellOf(View.Window, Target);
			Told.BackdropPlace = View.BackdropPlace;
			Told.BackdropStep = View.BackdropStep;
			Draw(EFramePass::Backdrop, Told);
		}
		if (View.HasGround())
		{
			FViewConstants Told = TellOf(View.Window, Target);
			Told.GroundPlace = View.GroundPlace;
			Told.GroundFar = View.GroundFar;
			Told.GroundMiddle = View.GroundMiddle;
			Told.GroundSeenAt = View.GroundSeenAt;
			Told.GroundSway = View.GroundSway;
			Draw(EFramePass::Ground, Told);
		}
		if (View.Floor)
		{
			const FFloorForCard& Floor = *View.Floor;
			const int32 Above = Floor.FirstRow * Frame.Scale.Y;
			FViewConstants Told = TellOf({View.Window.X, View.Window.Y + Above, View.Window.Width, View.Window.Height - Above}, Target);
			Told.FloorMap = Floor.Map;
			Told.FloorTiles = Floor.Tiles;
			Told.FloorPlace = Floor.Place;
			Told.FloorSeenAt = Floor.SeenAt;
			Told.FloorHorizon = Floor.Horizon;
			Told.FloorAhead = Floor.Ahead;
			Told.FloorAside = Floor.Aside;
			Told.FloorKnown = Floor.Known;
			Told.FloorEvery = Floor.Every;
			Told.FloorShadow = Floor.Shadow;
			Draw(EFramePass::Floor, Told);
		}
	}

	void FFramePainter::DrawRuns(const std::vector<FFrameForCard::FRun>& Runs, const FFrameTarget& Target)
	{
		for (const FFrameForCard::FRun& Run : Runs)
		{
			Run.bBends ? DrawBent(Run, Target) : DrawQuads(Run, Target);
		}
	}

	void FFramePainter::DrawQuads(const FFrameForCard::FRun& Run, const FFrameTarget& Target)
	{
		if (!Use(EFramePass::Quads, Target))
		{
			return;
		}
		FQuadConstants Told;
		Told.Corner = Target.Corner;
		Told.PerTargetPixel = PerTargetPixelOf(Target.Width, Target.Height);
		Told.DisplayPixels = {Frame.Scale.X, Frame.Scale.Y};
		Told.FirstQuad = static_cast<uint32>(Run.First);
		Told.bSmoothsRows = Frame.Look.bSmooths ? 1 : 0;
		const std::array Textures{With.Common.ReadNearest(With.Sheet), With.Common.ReadNearest(With.Common.Clear())};
		SDL_GPUBuffer* const Quads = With.Buffers.Quads();
		SDL_GPUBuffer* const Colours = With.Buffers.Colours();
		SDL_BindGPUVertexStorageBuffers(Pass, 0, &Quads, 1);
		SDL_BindGPUFragmentSamplers(Pass, 0, Textures.data(), static_cast<Uint32>(Textures.size()));
		SDL_BindGPUFragmentStorageBuffers(Pass, 0, &Colours, 1);
		Tell(Told);
		SDL_DrawGPUPrimitives(Pass, CornersOfBox, static_cast<Uint32>(Run.Count), 0, 0);
	}

	void FFramePainter::DrawBent(const FFrameForCard::FRun& Run, const FFrameTarget& Target)
	{
		SDL_GPUTexture* const Behind = With.Pictures.Behind();
		const FBox& Seen = Run.SeenThrough;
		if (Behind == nullptr || Seen.IsEmpty())
		{
			return;
		}
		// Only a picture of the frame's own is ever bent, so that its corner is the frame's.
		End();
		SDL_GPUCopyPass* const Copy = SDL_BeginGPUCopyPass(Commands);
		const Uint32 X = static_cast<Uint32>(Seen.X), Y = static_cast<Uint32>(Seen.Y);
		const SDL_GPUTextureLocation From{Target.Colours->Texture, 0, 0, X, Y, 0}, To{Behind, 0, 0, X, Y, 0};
		SDL_CopyGPUTextureToTexture(Copy, &From, &To, static_cast<Uint32>(Seen.Width), static_cast<Uint32>(Seen.Height), 1, false);
		SDL_EndGPUCopyPass(Copy);
		if (!Use(EFramePass::Bent, Target))
		{
			return;
		}
		FQuadConstants Told;
		Told.PerTargetPixel = PerTargetPixelOf(Target.Width, Target.Height);
		Told.DisplayPixels = {Frame.Scale.X, Frame.Scale.Y};
		Told.FirstQuad = static_cast<uint32>(Run.First);
		Told.SeenThrough = {Seen.X, Seen.Y, Seen.Width, Seen.Height};
		const std::array Textures{With.Common.ReadNearest(With.Sheet), With.Common.ReadNearest(Behind)};
		SDL_GPUBuffer* const Quads = With.Buffers.Quads();
		SDL_GPUBuffer* const Colours = With.Buffers.Colours();
		SDL_BindGPUVertexStorageBuffers(Pass, 0, &Quads, 1);
		SDL_BindGPUFragmentSamplers(Pass, 0, Textures.data(), static_cast<Uint32>(Textures.size()));
		SDL_BindGPUFragmentStorageBuffers(Pass, 0, &Colours, 1);
		Tell(Told);
		SDL_DrawGPUPrimitives(Pass, CornersOfBox, static_cast<Uint32>(Run.Count), 0, 0);
	}

	void FFramePainter::Finish(const FFrameTarget& Picture, const FFrameTarget& Target)
	{
		if (Frame.HasRoomBesideViews())
		{
			FViewForCard All;
			All.Window = {0, 0, Frame.Size[0], Frame.Size[1]};
			All.WaterSurface = Frame.Size[1];
			FinishView(All, With.Buffers.OfRest(), Picture, Target);
		}
		for (std::size_t View = 0; View < Frame.Views.size(); ++View)
		{
			FinishView(Frame.Views[View], With.Buffers.OfView(View), Picture, Target);
		}
	}

	void FFramePainter::FinishView(const FViewForCard& View, const FFrameBuffers::FOfView& Lists, const FFrameTarget& Picture, const FFrameTarget& Target)
	{
		if (!Use(EFramePass::Finish, Target))
		{
			return;
		}
		FViewConstants Told = TellOf(View.Window, Target);
		Told.PictureCorner = {View.Window.X, View.Window.Y};
		Told.WaterSurface = View.WaterSurface;
		Told.WaterColours = View.WaterColours;
		Told.LightAcross = View.LightAcross;
		const std::array Textures{With.Common.ReadNearest(Picture.Colours->Texture),
			With.Common.ReadNearest(Picture.Places != nullptr ? Picture.Places->Texture : With.Common.Clear())};
		const std::array Read{With.Buffers.Colours(), Lists.WaterRows, With.Buffers.Wave(), Lists.LightCorners};
		SDL_BindGPUFragmentSamplers(Pass, 0, Textures.data(), static_cast<Uint32>(Textures.size()));
		SDL_BindGPUFragmentStorageBuffers(Pass, 0, Read.data(), static_cast<Uint32>(Read.size()));
		Tell(Told);
		SDL_DrawGPUPrimitives(Pass, CornersOfBox, 1, 0, 0);
	}
}
