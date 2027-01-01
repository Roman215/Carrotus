#pragma once

#include "Editor/Desk.h"
#include "Editor/KitImages.h"

namespace Carrotus::Editor
{
	/** Planets on a page's sheet, each with colours of its own. */
	class FPlanetImages
	{
	public:
		static constexpr int32 Width = Jazz1::FPlanet::Width;
		static constexpr int32 Height = Jazz1::FPlanet::SeenHeight;

		explicit FPlanetImages(FImageSheet& InSheet) : Sheet(InSheet) {}

		/** The colours of all that are there: once for each frame. */
		void ShowColours(FUiPainter& Painter) const;
		/** Paints the one a level lies on. One that is not on the sheet yet comes there, but not two in one step. */
		void Paint(FUi& Ui, FDesk& Desk, const IShellHost& Host, const std::optional<Episodes::FGameLevel>& Where, int32 X, int32 Y);

	private:
		struct FImage
		{
			int32 Image = FFrameItem::None;
			FColourSet Colours{};
		};
		FImageSheet& Sheet;
		/** By the names of the levels. */
		std::map<std::string, std::size_t> Known;
		std::vector<FImage> Images;
		int32 LatestStep = 0;
	};
}
