#pragma once

#include "Editor/EditorPage.h"
#include "Editor/KitImages.h"
#include "Editor/LevelCanvas.h"
#include "Editor/LevelSettings.h"
#include "Editor/LevelTools.h"
#include "Editor/OpenLevel.h"
#include "Editor/Palettes.h"

namespace Carrotus::Editor
{
	/** Where a level is painted. */
	class FLevelPage final : public FEditorPage
	{
	public:
		enum class EWish : uint8
		{
			None,
			/** To the episode. */
			Leave,
			Try,
		};

		FLevelPage(FFrame& Frame, FUiInput& Input, FOpenLevel& Level, FSurroundings Around, FThingLender Lender);

		EWish Step(FDisplaySize Area, const FStepInput& Input);

	private:
		/** Between what is in a bar or panel and its edge. */
		static constexpr int32 Edge = 4;

		struct FPlan
		{
			FBox Bar;
			FBox Canvas;
			FBox Side;
			FBox Status;
			/** How many pixels of the display one of the palette's tiles covers. */
			int32 TileZoom = 1;
		};
		FPlan Plan() const;

		void StepKeys(FLevelCanvas& Canvas);
		void StepView(FLevelCanvas& Canvas);
		void StepBar(FLevelCanvas& Canvas, const FBox& Box);
		void StepSide(const FPlan& Plan);
		void StepLayers(const FBox& Box);
		void StepOptions(const FBox& Box);
		void StepMap(const FLevelCanvas& Canvas, const FBox& Box);
		void StepStatus(const FLevelCanvas& Canvas, const FBox& Box);
		void OfferLayer(const FBox& Canvas);
		/** Begins where the level does. */
		void ShowStart(FLevelCanvas& Canvas);
		void ShowThings(bool bIs);
		void SetLayer(std::size_t Layer);
		void Copy(bool bCuts);
		void ClearSelected();
		void Do(void (FLevelWork::*What)());

		FOpenLevel& Level;
		FSurroundings Around;
		FKitImages Kit;
		FLevelTools Tools;
		FTilePalette Tiles;
		FThingPalette Things;
		FLevelSettingsDialog Settings;
		uint32 MapVersion = 0;
		EWish Wish = EWish::None;
	};
}
