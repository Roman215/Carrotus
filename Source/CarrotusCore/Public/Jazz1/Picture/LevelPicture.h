#pragma once

#include "Jazz1/Picture/HiddenGround.h"
#include "Jazz1/Picture/PictureContext.h"

#include <array>
#include <memory>
#include <vector>

namespace Carrotus::Jazz1
{
	/** The level itself: its sky and its blocks, as the original has them in sight, which is not always as they are by now. */
	class FLevelPicture
	{
	public:
		FLevelPicture(const FBlocks& Blocks, std::shared_ptr<const FHiddenGround> InHidden);

		void Begin(const FPictureContext& C);
		void Step(const FPictureContext& C);

		/** Draws what is in sight, and what was in the step before. */
		void AddLevel(const FPictureContext& C, const FFrame* Before) const;
		void AddMoons(const FPictureContext& C, const FFrame* Before) const;
		void AddKeptBlocks(const FPictureContext& C) const;
		/** A block that changes is drawn at its place among the sprites, over those that came before it. */
		void AddChangedBlock(const FPictureContext& C, const FPicture& Picture) const;

		/** What of the level is in sight, or was on the way there from the step before. */
		static FBox SeenOnTheWay(const FPictureContext& C, const FFrame* Before);

	private:
		struct FSeenBlock
		{
			uint32 TileX = 0;
			uint32 TileY = 0;
			uint16 Word = 0;
			uint8 Picture = 0;
			/** Drawn by itself as it changed, which gives it a dark sky. */
			bool bChanged = false;
			/** What of it has been in sight ever since, in pixels of the level. */
			FBox Left;
		};

		/** Follows what is left in sight of the last time the original drew its whole view at once. */
		void StepFreshView(const FPictureContext& C);
		/**
		 * The original draws a block where it comes into view and leaves it at that: until it goes out of view a block that changed
		 * keeps the sky it was drawn with, and one that a lost life made whole again still looks broken.
		 */
		void StepKeptBlocks(const FPictureContext& C);
		FSeenBlock BlockAt(const FPictureContext& C, int32 TileX, int32 TileY) const;
		void AddFreshSky(const FPictureContext& C) const;
		/** Whether the original's own view has sky in it above a line of the level. */
		bool OriginalSeesSky(const FPictureContext& C, int32 Above) const;
		void AddSky(const FPictureContext& C, const FBox& Box) const;
		/** Where in a box the sky behind a tile is dark. */
		FBox DarkPart(const FPictureContext& C, uint16 TileWord, const FBox& Box) const;
		void AddBlock(const FPictureContext& C, const FSeenBlock& Block) const;
		/** The face of who plays, on a block that has a board for it. */
		void AddFace(const FPictureContext& C, const FSeenBlock& Block) const;
		void AddMoon(const FPictureContext& C, const FPicture& Moon, const FBox& Seen) const;

		/** Blocks that show nothing but sky. */
		std::array<bool, FBlocks::Count> BlankBlocks{};
		/** Those that show some, and more than a speck. */
		std::array<bool, FBlocks::Count> SkyBlocks{};
		std::shared_ptr<const FHiddenGround> Hidden;
		/** In pixels of the level. */
		FBox FreshView;
		/** Whether it shows its odd sky: a wider view does not where the original's had none in sight. */
		bool bShowsFreshSky = false;
		/** The first time a view is drawn at once, the water then dries all that is above it. */
		bool bStartsLevel = false;
		std::vector<FSeenBlock> BlocksInSight;
		std::vector<FSeenBlock> KeptBlocks;
	};
}
