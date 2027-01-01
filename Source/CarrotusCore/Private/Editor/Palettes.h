#pragma once

#include "Editor/KitImages.h"
#include "Editor/LevelView.h"
#include "Editor/ThingLender.h"
#include "Editor/Ui/Dialogs.h"

namespace Carrotus::Editor
{
	/** What a palette shows, and what is chosen by it. */
	struct FPaletteContext
	{
		FUi& Ui;
		const FKit& Kit;
		FKitImages& Images;
		FLevelView& View;
	};

	/** The tiles a level can be painted with. A block of them is chosen by drawing over it. */
	class FTilePalette
	{
	public:
		/** As the games' own tiles lie side by side. */
		static constexpr int32 Across = 10;

		/** Zoom is how many pixels of the display one of a tile covers. */
		void Step(const FPaletteContext& C, const FBox& Box, int32 Zoom);

	private:
		std::optional<FCell> From;
	};

	/** The things that can stand in a level, by their groups: its own, or those of another world. */
	class FThingPalette
	{
	public:
		explicit FThingPalette(FThingLender InLender) : Lender(InLender), bHasFirstGame(InLender.HasFirstGame()) {}

		/** False where the thing the player wants cannot be had. */
		bool Step(const FPaletteContext& C, FOpenLevel& Level, const FBox& Box);
		/** The worlds to choose from lie before everything else while they are open. */
		bool IsOpen() const { return Worlds.IsOpen(); }
		void StepWorlds(FUi& Ui, FOpenLevel& Level);

	private:
		void StepSource(const FPaletteContext& C, FBox& Box);
		void StepGroups(const FPaletteContext& C, FBox& Box) const;
		void AskWorld(const FPaletteContext& C);
		/** One of those that are shown; its source where it is not the level's yet. */
		struct FOffer
		{
			const FThingKind* Kind = nullptr;
			const FThingShelf::FEntry* Entry = nullptr;
		};
		void Gather(const FOpenLevel& Level);
		bool IsInHand(const FPaletteContext& C, const FOpenLevel& Level, const FOffer& Offer) const;

		FThingLender Lender;
		bool bHasFirstGame;
		FListDialog Worlds;
		std::vector<FOffer> Offers;
	};

	/** What can be said of the thing in hand, or of the one the player has touched in the level: so high is that. */
	int32 HeightOfThing(const FPaletteContext& C, const FDrawing& Drawing);
	void StepThing(const FPaletteContext& C, FLevelWork& Work, const FBox& Box);
}
