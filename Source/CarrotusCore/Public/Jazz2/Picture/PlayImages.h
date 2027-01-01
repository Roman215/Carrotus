#pragma once

#include "Jazz2/Picture/PlayPanel.h"
#include "Jazz2/Play/PlayWorld.h"
#include "Presentation/Frame.h"
#include "Presentation/GuideArrows.h"
#include "Presentation/ImageSheet.h"

#include <array>
#include <optional>
#include <span>
#include <vector>

namespace Carrotus::Jazz2
{
	/** A picture on the sheet, and the ink that leaves out what is not drawn of it. */
	struct FSheetPicture
	{
		int32 Image = FFrameItem::None;
		FInk Ink;
	};

	/** The number of the white that all pictures of things share. */
	inline constexpr uint8 SpriteWhite = 0x0f;
	/** Puts all pictures of a bank on a sheet and says where each is, by its number. Their white can be given another number. */
	std::vector<FSheetPicture> PutSprites(FImageSheet& Sheet, const FAnimationBank& Bank, uint8 White = SpriteWhite);

	/** Everything a level draws: its tiles and the pictures of its things once and for all, and those that every step makes anew. */
	class FPlayImages
	{
	public:
		explicit FPlayImages(const FPlayWorld& World, IPlayPanel* Panel = nullptr);
		/** The pictures of things alone, with room for so many rows of a step's own. */
		FPlayImages(const FAnimationBank& Bank, int32 RowsOfStep, uint8 White = SpriteWhite);

		const FImageSheet& Sheet() const { return Images; }

		/** A tile by its number, without the swapping of left and right. */
		const FSheetPicture& Tile(int32 Number) const { return Tiles[static_cast<std::size_t>(Number) < Tiles.size() ? static_cast<std::size_t>(Number) : 0]; }
		/** A picture by its number among all that are loaded. */
		const FSheetPicture& Sprite(int32 Frame) const { return Sprites[static_cast<std::size_t>(Frame)]; }
		/** How often light falls on each pixel around the middle when a ring of it is drawn; 0 is clear. */
		static constexpr int32 WidestRing = 40;
		const FSheetPicture& Ring(int32 Radius) const { return Rings[static_cast<std::size_t>(Radius)]; }
		/** For players who are shown the way; only among a level's pictures. */
		const FGuideArrows& Arrows() const { return *GuideArrows; }
		/** A light that is brightest in its middle, from 0 for its weakest to 1. */
		const FSheetPicture& Glow(float Strength) const;
		/** What lies below the sky of a level that has one, FFrameGround::Side to both sides; none in the others. */
		int32 Ground() const { return GroundImage; }
		/** The number of a picture's pixel, and whether it is drawn at all. */
		uint8 At(const FSheetPicture& Picture, int32 X, int32 Y) const
		{
			const FImageSheet::FPlace& Place = Images.Place(Picture.Image);
			return Images.At(Place.X + X, Place.Y + Y);
		}

		void BeginStep() { Images.ClearAside(); }
		/** Shows pixels of this step alone, of which Clear is not drawn. */
		FSheetPicture AddOfStep(int32 Width, int32 Height, std::span<const uint8> Pixels, uint8 Clear);

	private:
		void AddTiles(const FPlayWorld& World);
		void AddGround(const FPlayWorld& World);
		void AddRings();
		void AddGlows();

		FImageSheet Images;
		std::vector<FSheetPicture> Tiles;
		std::vector<FSheetPicture> Sprites;
		std::vector<FSheetPicture> Rings;
		std::optional<FGuideArrows> GuideArrows;
		static constexpr std::size_t GlowCount = 12;
		std::array<FSheetPicture, GlowCount> Glows;
		int32 GroundImage = FFrameItem::None;
	};
}
