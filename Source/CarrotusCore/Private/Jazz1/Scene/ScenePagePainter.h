#pragma once

#include "Jazz1/Formats/Font.h"
#include "Jazz1/Formats/Scene.h"

namespace Carrotus::Jazz1
{
	/** The letters a scene writes with; a place without a font has only spaces, of no width. */
	using FSceneFonts = std::array<FFont, FScene::FontCount>;

	/** The page being drawn, and which of how many it is. */
	struct FPageOnPaper
	{
		const FScene& Scene;
		const FSceneFonts& Fonts;
		int32 Number = 1;
		std::span<uint8> Pixels;
	};

	/** Draws the pages of a scene. How it writes holds from page to page, whichever way the player goes through them. */
	class FScenePagePainter
	{
	public:
		/** Draws a page whole on black. */
		void Paint(const FPageOnPaper& Paper);

	private:
		void Do(const FPageOnPaper& Paper, const SceneOrder::FDrawPicture& Order) const;
		void Do(const FPageOnPaper& Paper, const SceneOrder::FDrawFirstFrame& Order) const;
		void Do(const FPageOnPaper&, const SceneOrder::FSetWindow& Order);
		void Do(const FPageOnPaper& Paper, const SceneOrder::FDarken& Order) const;
		void Do(const FPageOnPaper& Paper, const SceneOrder::FWrite& Order);
		void Do(const FPageOnPaper&, const SceneOrder::FGoTo& Order);
		void Do(const FPageOnPaper&, const SceneOrder::FSetFont& Order) { Font = Order.Font; }
		void Do(const FPageOnPaper&, const SceneOrder::FSetTint& Order) { Tint = static_cast<uint8>(Order.Tint); }
		void Do(const FPageOnPaper&, const SceneOrder::FSetShadow& Order) { Shadow = Order; }
		void Do(const FPageOnPaper&, const SceneOrder::FSetSpacing& Order) { Spacing = Order.Spacing; }
		void Do(const FPageOnPaper&, const SceneOrder::FAlign& Order) { Alignment = Order.Alignment; }

		SceneOrder::FSetWindow Window;
		/** Where the next letter goes. */
		int32 X = 0;
		int32 Y = 0;

		std::size_t Font = 0;
		uint8 Tint = 0;
		SceneOrder::FSetShadow Shadow;
		int32 Spacing = 0;
		SceneOrder::EAlignment Alignment = SceneOrder::EAlignment::Left;
		/** The line being written, its numbers put in. */
		std::vector<uint8> Line;
	};
}
