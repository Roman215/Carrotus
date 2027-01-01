#include "Jazz1/Picture/PlayImages.h"

#include "Jazz1/Formats/BroughtArt.h"
#include "Jazz1/Formats/SavedMoment.h"
#include "Jazz1/Mods/GameArt.h"
#include "Jazz1/Picture/HiddenGround.h"
#include "Jazz1/Picture/PictureContext.h"

#include <algorithm>
#include <numeric>
#include <utility>

namespace Carrotus::Jazz1
{
	FSpriteImage AddSprite(FImageSheet& Sheet, const FSprite& Sprite)
	{
		const std::vector<int16>& Shown = Sprite.ShownPixels();
		const FBox Box = Sprite.ShownBox();
		if (Shown.empty())
		{
			return {};
		}
		std::array<bool, 256> Used{};
		for (const int16 Pixel : Shown)
		{
			if (Pixel != FSprite::Clear)
			{
				Used[static_cast<std::size_t>(Pixel)] = true;
			}
		}
		const auto Free = std::find(Used.begin(), Used.end(), false);
		const uint8 Clear = static_cast<uint8>(Free == Used.end() ? 0 : Free - Used.begin());
		std::vector<uint8> Pixels(Shown.size());
		std::transform(Shown.begin(), Shown.end(), Pixels.begin(),
			[Clear](int16 Pixel) { return Pixel == FSprite::Clear ? Clear : static_cast<uint8>(Pixel); });
		return {.Image = Sheet.Add(Box.Width, Box.Height, Pixels), .Clear = Clear, .Box = Box};
	}

	TResult<FPlayArt> LoadPlayArt(const FGameFolder& Folder, const FPlayWorld& World)
	{
		TResult<FBlocks> Blocks = LoadBlocks(Folder, BlocksOf(World.Level, World.World));
		if (!Blocks)
		{
			return Blocks.Error();
		}
		TResult<FPanelPictures> Panel = LoadPanelPictures(Folder);
		if (!Panel)
		{
			return Panel.Error();
		}
		return FPlayArt{std::move(Blocks.Value()), std::move(Panel.Value())};
	}

	FPanelImages::FPanelImages(FImageSheet& Sheet, const FPanelPictures& Pictures) : Panel(Sheet.Add(FPanelPictures::Width, FPanelPictures::Height, Pictures.Panel))
	{
		AddWeapons(Sheet, Pictures.Weapons);
	}

	void FPanelImages::AddWeapons(FImageSheet& Sheet, std::span<const uint8> Pixels)
	{
		constexpr std::size_t WeaponArea = std::size_t{FPanelPictures::WeaponWidth} * FPanelPictures::WeaponHeight;
		for (std::size_t First = 0; First < Pixels.size(); First += WeaponArea)
		{
			Weapons.push_back(Sheet.Add(FPanelPictures::WeaponWidth, FPanelPictures::WeaponHeight, Pixels.subspan(First, WeaponArea)));
		}
	}

	FPlayImages MakePlayImages(const FPlayWorld& World, const FPlayArt& Art)
	{
		// The sky goes on where a view shows more than the level has.
		constexpr int32 LevelHeight = (LevelRows + FHiddenGround::RowsBelow) * FBlocks::Size;

		FPlayImages Images;
		for (std::size_t Number = 0; Number < Images.Level.Blocks.size(); ++Number)
		{
			Images.Level.Blocks[Number] = Images.Sheet.Add(FBlocks::Size, FBlocks::Size, Art.Blocks.Block(static_cast<int32>(Number)));
		}
		Images.Panel = FPanelImages(Images.Sheet, Art.Panel);
		// Of like height side by side they fill the sheet with less waste.
		std::vector<std::size_t> Order(World.Sprites.Sprites.size());
		std::iota(Order.begin(), Order.end(), std::size_t{0});
		std::stable_sort(Order.begin(), Order.end(),
			[&](std::size_t A, std::size_t B) { return World.Sprites.Sprites[A].Rows > World.Sprites.Sprites[B].Rows; });
		Images.Level.Sprites.resize(Order.size());
		for (const std::size_t Index : Order)
		{
			Images.Level.Sprites[Index] = AddSprite(Images.Sheet, World.Sprites.Sprites[Index]);
		}
		if (const std::shared_ptr<const FBroughtArt>& Brought = World.Level.Brought; Brought != nullptr)
		{
			for (const FBroughtArt::FPicture& Picture : Brought->Pictures)
			{
				Images.Level.Sprites[Picture.Number].Colours = FBroughtColours::SetOf(Picture.World);
			}
		}
		std::vector<uint8> Sky(LevelHeight);
		for (int32 Line = 0; Line < LevelHeight; ++Line)
		{
			Sky[static_cast<std::size_t>(Line)] = SkyNumber(Line);
		}
		Images.Sky = Images.Sheet.Add(1, LevelHeight, Sky);
		constexpr std::size_t ScreenArea = std::size_t{PictureWidth} * PictureHeight;
		Images.Cover = Images.Sheet.Add(PictureWidth, PictureHeight, std::vector<uint8>(ScreenArea));
		constexpr std::size_t MomentArea = std::size_t{FSavedMoment::PictureWidth} * FSavedMoment::PictureHeight;
		Images.Moment = Images.Sheet.Add(FSavedMoment::PictureWidth, FSavedMoment::PictureHeight, std::vector<uint8>(MomentArea));
		return Images;
	}
}
