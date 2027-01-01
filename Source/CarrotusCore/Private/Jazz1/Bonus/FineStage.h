#pragma once

#include "BonusView.h"
#include "Jazz1/Bonus/BonusPage.h"
#include "Presentation/Frame.h"
#include "Presentation/ImageSheet.h"

#include <span>
#include <vector>

namespace Carrotus::Jazz1
{
	/** A sprite in the size it is seen in, with its corner between two pixels of the original's picture. */
	struct FFineThing
	{
		std::size_t Sprite = 0;
		/** The number of its size; none for the sprite as it is. */
		std::optional<std::size_t> Size;
		double X = 0;
		double Y = 0;
	};

	/**
	 * A bonus stage as finely as the display can show it: its ground is looked up for each of the display's pixels, and what stands
	 * there moves by them. The original's page has only the words then, and leaves the rest to be seen through.
	 */
	class FFineStage
	{
	public:
		FFineStage(const FBonusWorld& InWorld, std::span<const std::vector<FBonusSprite>> InSizes);

		/** What of the page is of this number lets through what lies below it. */
		uint8 Hole() const { return PageHole; }
		/** Things from the farthest to the nearest. */
		void Show(const FBonusPage& Page, const FBonusSight& Now, std::span<const FFineThing> Things, bool bWholeGround, int32 FloorEvery);
		void SetColours(const FColourSet& Colours) { Shown.Colours.front() = Colours; }

		const FFrame& Frame() const { return Shown; }
		const FImageSheet& Sheet() const { return Images; }

	private:
		struct FImage
		{
			int32 Number = FFrameItem::None;
			uint8 Clear = 0;
		};

		void MakeSheet(int32 Width);
		FImage AddSprite(const FBonusSprite& Sprite);
		void AddFloor(const FBonusSight& Now, bool bWholeGround, int32 Every);
		void AddSky(double Angle);

		const FBonusWorld& World;
		std::span<const std::vector<FBonusSprite>> Sizes;
		uint8 PageHole = 0;

		FImageSheet Images;
		int32 PageWidth = 0;
		int32 PageImage = FFrameItem::None;
		int32 SkyImage = FFrameItem::None;
		int32 HorizonImage = FFrameItem::None;
		int32 MapImage = FFrameItem::None;
		int32 TilesImage = FFrameItem::None;
		std::vector<FImage> Sprites;
		std::vector<std::vector<FImage>> InSizes;

		std::vector<uint8> Pixels;
		FFrame Shown;
	};
}
