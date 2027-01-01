#pragma once

#include "Jazz1/Formats/Blocks.h"
#include "Jazz1/Formats/PanelPictures.h"
#include "Jazz1/Play/Play.h"
#include "Presentation/Frame.h"
#include "Presentation/ImageSheet.h"

#include <array>
#include <vector>

namespace Carrotus::Jazz1
{
	/** The panel's pictures on a sheet. */
	struct FPanelImages
	{
		FPanelImages() = default;
		FPanelImages(FImageSheet& Sheet, const FPanelPictures& Pictures);
		/** More windows of weapons, as FPanelPictures has them. */
		void AddWeapons(FImageSheet& Sheet, std::span<const uint8> Pixels);

		int32 Panel = FFrameItem::None;
		std::vector<int32> Weapons;
	};

	struct FSpriteImage
	{
		int32 Image = FFrameItem::None;
		/** The colour number that is clear, one the sprite has no other use for. */
		uint8 Clear = 0;
		/** Which set of colours it is in: the level's, or a guest's. */
		uint8 Colours = 0;
		/** Where the picture lies from the sprite's left upper corner. */
		FBox Box;
	};

	/** Where the pictures lie that a level and its things are made of. */
	struct FLevelImages
	{
		std::array<int32, FBlocks::Count> Blocks{};
		/** By their numbers, those that a level was brought last. */
		std::vector<FSpriteImage> Sprites;
		/** Blocks with an empty board, for the face of who plays, and where on them it is. None are where that is Jazz, who is painted on his. */
		std::array<bool, FBlocks::Count> Boards{};
		FSpriteImage Face;
		FBox FacePlace;
	};

	/** Every picture a level is drawn with, on one sheet, and where each of them lies. */
	struct FPlayImages
	{
		FImageSheet Sheet;
		FLevelImages Level;
		FPanelImages Panel;
		/** The numbers of the sky by line of the level, one pixel wide. */
		int32 Sky = FFrameItem::None;
		/** As large as the original's screen: room for what is drawn in front of the level. */
		int32 Cover = FFrameItem::None;
		/** As large as what a saved game shows of its moment. */
		int32 Moment = FFrameItem::None;
	};

	FSpriteImage AddSprite(FImageSheet& Sheet, const FSprite& Sprite);

	/** A level's own pictures beside those of FPlayWorld. */
	struct FPlayArt
	{
		FBlocks Blocks;
		FPanelPictures Panel;
	};

	CARROTUSCORE_API TResult<FPlayArt> LoadPlayArt(const FGameFolder& Folder, const FPlayWorld& World);
	CARROTUSCORE_API FPlayImages MakePlayImages(const FPlayWorld& World, const FPlayArt& Art);

	/** The background that is a sky of many colours: a hundred numbers, each of them for two lines of the level. */
	inline constexpr uint8 ManySkies = 2;
	inline constexpr int32 FirstSkyNumber = 0x9c;
	inline constexpr int32 SkyNumberCount = 100;
	inline constexpr int32 LinesPerSkyNumber = 2;

	/** The number a line of the level has there. */
	constexpr uint8 SkyNumber(int32 Line)
	{
		return static_cast<uint8>(FirstSkyNumber + Line / LinesPerSkyNumber % SkyNumberCount);
	}
}
