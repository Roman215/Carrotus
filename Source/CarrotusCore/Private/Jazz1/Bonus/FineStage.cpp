#include "FineStage.h"

#include "Jazz1/Play/Play.h"
#include "StagePlaces.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>

namespace Carrotus::Jazz1
{
	namespace
	{
		constexpr int32 Parts = 256;

		int32 InParts(double Place)
		{
			return static_cast<int32>(std::floor(Place * Parts));
		}

		uint8 FirstFree(const std::array<bool, 256>& Used)
		{
			const auto Found = std::ranges::find(Used, false);
			return static_cast<uint8>(Found == Used.end() ? 0 : Found - Used.begin());
		}

		void Use(std::array<bool, 256>& Used, const FBonusSprite& Sprite)
		{
			for (const int16 Pixel : Sprite.Pixels)
			{
				if (Pixel >= 0)
				{
					Used[static_cast<std::size_t>(Pixel)] = true;
				}
			}
		}
	}

	FFineStage::FFineStage(const FBonusWorld& InWorld, std::span<const std::vector<FBonusSprite>> InSizes) : World(InWorld), Sizes(InSizes)
	{
		std::array<bool, 256> Used{};
		for (std::size_t Letter = World.Sprites.FirstLetter; Letter < World.Sprites.Sprites.size(); ++Letter)
		{
			Use(Used, World.Sprites.Sprites[Letter]);
		}
		PageHole = FirstFree(Used);
	}

	FFineStage::FImage FFineStage::AddSprite(const FBonusSprite& Sprite)
	{
		if (Sprite.Pixels.empty())
		{
			return {};
		}
		std::array<bool, 256> Used{};
		Use(Used, Sprite);
		const uint8 Clear = FirstFree(Used);
		Pixels.resize(Sprite.Pixels.size());
		std::ranges::transform(Sprite.Pixels, Pixels.begin(), [Clear](int16 Pixel) { return Pixel < 0 ? Clear : static_cast<uint8>(Pixel); });
		return {Images.Add(Sprite.Width, Sprite.Height, Pixels), Clear};
	}

	void FFineStage::MakeSheet(int32 Width)
	{
		Images = {};
		PageWidth = Width;
		PageImage = Images.Add(Width, FBonusPage::Height, std::vector<uint8>(static_cast<std::size_t>(Width) * FBonusPage::Height));
		MapImage = Images.Add(BonusMapSize, BonusMapSize, World.Map.Tiles);
		constexpr int32 TileCount = static_cast<int32>(FBonusGround::TileCount);
		std::vector<uint8> SideBySide(FBonusGround::TileCount * FBonusGround::TilePixels);
		for (std::size_t Pixel = 0; Pixel < SideBySide.size(); ++Pixel)
		{
			const std::size_t Tile = Pixel / FBonusGround::TilePixels;
			const std::size_t InTile = Pixel % FBonusGround::TilePixels;
			SideBySide[(InTile / BonusTileSize * FBonusGround::TileCount + Tile) * BonusTileSize + InTile % BonusTileSize] = World.Ground.Tiles[Pixel];
		}
		TilesImage = Images.Add(TileCount * BonusTileSize, BonusTileSize, SideBySide);
		HorizonImage = Images.Add(FBonusGround::HorizonWidth, FBonusGround::HorizonHeight, World.Ground.Horizon);
		std::array<uint8, StagePlaces::HorizonRow> Sky{};
		for (int32 Row = 0; Row < StagePlaces::HorizonRow; ++Row)
		{
			Sky[static_cast<std::size_t>(Row)] = StagePlaces::SkyAt(Row);
		}
		SkyImage = Images.Add(1, StagePlaces::HorizonRow, Sky);
		Sprites.clear();
		std::ranges::transform(World.Sprites.Sprites, std::back_inserter(Sprites), [this](const FBonusSprite& Sprite) { return AddSprite(Sprite); });
		InSizes.assign(Sizes.size(), {});
		for (std::size_t Sprite = 0; Sprite < Sizes.size(); ++Sprite)
		{
			std::ranges::transform(Sizes[Sprite], std::back_inserter(InSizes[Sprite]), [this](const FBonusSprite& Size) { return AddSprite(Size); });
		}
	}

	void FFineStage::AddFloor(const FBonusSight& Now, bool bWholeGround, int32 Every)
	{
		// The original's row of the ground, counted from the picture's foot, is 66736 / (446 - 5 * Row) away, 65536ths of its pixels to a part of its sines.
		constexpr double Nearness = 66736.0 / 5 / 65536;
		constexpr int32 RowOfPlayer = FBonusPage::Height - 1 - 30;
		constexpr double PixelsOfPlace = 0x10000 / BonusTileSize;
		constexpr double SineSize = 32767;
		constexpr int32 KnownToOriginal = 256;
		constexpr int32 ColumnsOfCell = 4;

		const double Turn = Now.Angle * 2 * std::numbers::pi / FBonusState::AngleCount;
		const double Ahead = Nearness * SineSize / Now.Height;
		const double Aside = Ahead / ColumnsOfCell;
		const double Margin = (PageWidth - PictureWidth) / 2;
		FFrameFloor& Floor = Shown.Views.front().Floor;
		Floor.Map = MapImage;
		Floor.Tiles = TilesImage;
		Floor.FirstRow = StagePlaces::HorizonRow + FBonusGround::HorizonHeight;
		Floor.Horizon = FBonusPage::Height - 1 - 446.0 / 5;
		Floor.X = Now.X / PixelsOfPlace;
		Floor.Y = Now.Y / PixelsOfPlace;
		Floor.Column = PictureWidth / 2 + Margin;
		Floor.Row = RowOfPlayer;
		Floor.AheadX = Ahead * std::sin(Turn);
		Floor.AheadY = -Ahead * std::cos(Turn);
		Floor.AsideX = Aside * std::cos(Turn);
		Floor.AsideY = Aside * std::sin(Turn);
		Floor.Known = bWholeGround ? FFrameFloor::MapSize * FFrameFloor::TileSize : KnownToOriginal;
		Floor.Every = Every;
		Floor.ShadowX = StagePlaces::ShadowColumn + Margin;
		Floor.ShadowY = StagePlaces::ShadowRow;
		Floor.ShadowAcross = StagePlaces::ShadowAcross;
		Floor.ShadowDown = StagePlaces::ShadowDown;
	}

	void FFineStage::AddSky(double Angle)
	{
		FFrameItem& Sky = Shown.Items.emplace_back();
		Sky.Kind = EFrameItem::Strip;
		Sky.Image = SkyImage;
		constexpr int32 Around = FBonusGround::HorizonWidth;
		const int32 Margin = (PageWidth - PictureWidth) / 2;
		const double First = Margin - std::fmod(Angle * 2 + Around * 4, Around);
		for (double X = First - std::ceil(std::max(First, 0.0) / Around) * Around; X < PageWidth; X += Around)
		{
			FFrameItem& Horizon = Shown.Items.emplace_back();
			Horizon.Image = HorizonImage;
			Horizon.X = InParts(X);
			Horizon.Y = StagePlaces::HorizonRow * Parts;
		}
	}

	void FFineStage::Show(const FBonusPage& Page, const FBonusSight& Now, std::span<const FFineThing> Things, bool bWholeGround, int32 FloorEvery)
	{
		const int32 Width = Page.SeenEnd() - Page.FirstColumn();
		if (Width != PageWidth)
		{
			MakeSheet(Width);
		}
		Pixels.resize(static_cast<std::size_t>(Width) * FBonusPage::Height);
		for (int32 Row = 0; Row < FBonusPage::Height; ++Row)
		{
			std::copy_n(Page.At(Page.FirstColumn(), Row), Width, Pixels.begin() + static_cast<std::ptrdiff_t>(Row) * Width);
		}
		Images.Replace(PageImage, Pixels);

		Shown.Clear();
		Shown.Width = Width;
		Shown.Height = FBonusPage::Height;
		Shown.PartsOfPixel = Parts;
		const FBox Whole{0, 0, Width, FBonusPage::Height};
		Shown.Layers.push_back({0, 0, Whole, FFrameLayer::Dry});
		Shown.Views.emplace_back().Window = Whole;
		AddFloor(Now, bWholeGround, FloorEvery);
		AddSky(Now.Angle);
		FFrameItem& Words = Shown.Items.emplace_back();
		Words.Image = PageImage;
		Words.Ink = FInk::Clearing(PageHole);
		for (const FFineThing& Thing : Things)
		{
			const FImage& Image = Thing.Size ? InSizes[Thing.Sprite][*Thing.Size] : Sprites[Thing.Sprite];
			if (Image.Number == FFrameItem::None)
			{
				continue;
			}
			FFrameItem& Item = Shown.Items.emplace_back();
			Item.Image = Image.Number;
			Item.Ink = FInk::Clearing(Image.Clear);
			Item.X = InParts(Thing.X - Page.FirstColumn());
			Item.Y = InParts(Thing.Y);
		}
		Shown.FrontFrom = Shown.Items.size();
	}
}
