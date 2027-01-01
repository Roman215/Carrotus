#pragma once

#include "Kit/Gpu/GpuCommon.h"
#include "Rendering/CardConstants.h"
#include "Rendering/FrameBuffers.h"
#include "Rendering/FramePipelines.h"
#include "Rendering/FrameTargets.h"

namespace Carrotus::Sdl
{
	/** Records the passes of one frame. Passes that draw into the same target one after the other are one to the GPU. */
	class FFramePainter
	{
	public:
		/** What it draws with: all of it outlasts it. */
		struct FParts
		{
			FFramePipelines& Pipelines;
			const SdlKit::FGpuCommon& Common;
			SDL_GPUTexture* Sheet;
			const FFrameBuffers& Buffers;
			FFramePictures& Pictures;
		};
		FFramePainter(const FParts& InWith, SDL_GPUCommandBuffer* InCommands, const FFrameForCard& InFrame);
		~FFramePainter() { End(); }
		FFramePainter(const FFramePainter&) = delete;
		FFramePainter& operator=(const FFramePainter&) = delete;

		/** All of the frame but for its look. */
		void DrawInto(const FFrameTarget& Target);

	private:
		/** What lies behind everything, and all that lies below what the views do to their pictures. */
		void DrawPicture(const FFrameTarget& Target);
		void DrawBehind(std::size_t View, const FFrameTarget& Target);
		void DrawRuns(const std::vector<FFrameForCard::FRun>& Runs, const FFrameTarget& Target);
		void DrawQuads(const FFrameForCard::FRun& Run, const FFrameTarget& Target);
		/** Shows what lies below it bent. */
		void DrawBent(const FFrameForCard::FRun& Run, const FFrameTarget& Target);
		/** Brings the picture into the target, through the water and the light of its views. */
		void Finish(const FFrameTarget& Picture, const FFrameTarget& Target);
		void FinishView(const FViewForCard& View, const FFrameBuffers::FOfView& Lists, const FFrameTarget& Picture, const FFrameTarget& Target);

		/** What is recorded next draws into this. */
		void Into(const FFrameTarget& Target);
		void End();
		FViewConstants TellOf(const FBox& Window, const FFrameTarget& Target) const;
		/** A pass over a view; false where the GPU cannot do it. */
		bool Use(EFramePass Pass, const FFrameTarget& Target);
		template <typename TConstants>
		void Tell(const TConstants& Told);

		const FParts With;
		SDL_GPUCommandBuffer* const Commands;
		const FFrameForCard& Frame;
		SDL_GPURenderPass* Pass = nullptr;
		const SDL_GPUTexture* Drawn = nullptr;
	};
}
