#include "Jazz1/Picture/ObjectPictures.h"

#include "Jazz1/Picture/AnnexPicture.h"
#include "Jazz1/Picture/Passages.h"
#include "Jazz1/Play/Objects.h"
#include "Jazz1/Play/PlayContext.h"

#include <algorithm>
#include <span>

namespace Carrotus::Jazz1
{
	namespace
	{
		constexpr int32 BlockSize = FBlocks::Size;
		constexpr uint8 SkyPixel = FBlocks::SkyPixel;

		const FSprite& SpriteOf(const FPictureContext& C, const FPicture& Picture)
		{
			return C.World.Sprites.Sprites[static_cast<std::size_t>(Picture.Sprite)];
		}

		struct FShown
		{
			const FSpriteImage& Image;
			/** Of the frame's sets. */
			uint8 Colours = 0;
		};

		/** What is shown of a picture's sprite: the level's image, or what stands in Jazz's stead for the player it is of. */
		FShown ShownOf(const FPictureContext& C, const FPicture& Picture)
		{
			const auto Number = static_cast<std::size_t>(Picture.Sprite);
			if (const FHeroImages* const Hero = C.Heroes[Picture.Who]; Hero != nullptr && Number < Hero->Sprites.size() && Hero->Sprites[Number].Image != FFrameItem::None)
			{
				return {Hero->Sprites[Number], C.ColoursOfHeroes[Picture.Who]};
			}
			const FSpriteImage& Image = C.Looks.Sprites[Number];
			return {Image, C.SetOf(Image.Colours)};
		}

		/** One that is shifted reaches into another column. */
		int32 ColumnsOf(const FSprite& Sprite, const FPicture& Picture)
		{
			return Sprite.Columns + (Sprite.bPlanes && Picture.Shift != 0 ? 1 : 0);
		}

		void AddObject(const FPictureContext& C, const FPicture& Picture)
		{
			constexpr uint8 FlashMask = 0x7f;
			FFrameItem Item;
			Item.Layer = PlayLayer::InLevel;
			Item.Key = Picture.Key;
			Item.X = (Picture.Column - Picture.FromColumn) * PixelsPerColumn;
			Item.Y = Picture.Y - Picture.FromRow;
			Item.OffsetX = Picture.FromColumn * PixelsPerColumn;
			Item.OffsetY = Picture.FromRow;
			if (Picture.bOnScreen)
			{
				Item.Layer = PlayLayer::OnScreen;
				Item.X -= C.State.Camera.X;
				Item.Y -= C.State.Camera.Y;
			}
			if (Picture.Kind == EPicture::Mirror || Picture.Kind == EPicture::OtherMirror)
			{
				Item.Kind = EFrameItem::Mirror;
				Item.Source = {0, 0, 32, 16};
				Item.Ink = {1, 0, 0x0f, static_cast<uint8>(Picture.Kind == EPicture::Mirror ? 0x20 : 0x30)};
				C.Frame.Items.push_back(Item);
				return;
			}
			const FSprite& Sprite = SpriteOf(C, Picture);
			const auto [Image, Colours] = ShownOf(C, Picture);
			if (Image.Image == FFrameItem::None)
			{
				return;
			}
			Item.X += Sprite.bPlanes ? Picture.Shift : 0;
			Item.OffsetX += Image.Box.X;
			Item.OffsetY += Image.Box.Y;
			Item.Image = Image.Image;
			Item.Ink = FInk::Clearing(Image.Clear);
			Item.Ink.Colours = Colours;
			Item.Ink.Shines = IsShot(Picture) ? FInk::AllQuarters : 0;
			if (Picture.bFrozen)
			{
				Item.Ink.Colours = FBroughtColours::Has(C.Looks.Sprites[static_cast<std::size_t>(Picture.Sprite)].Colours) ? FBroughtColours::InIce(Colours) : ColoursInIce;
				Item.Ink.Own = 2;
				Item.Ink.Below = 2;
			}
			else if (const uint8 Flash = Picture.Mode & FlashMask; Flash != 0)
			{
				// Sprites kept as planes keep their shades in it.
				const bool bShades = Flash == FPicture::Flash && Sprite.bPlanes;
				Item.Ink.Keep = bShades ? 0x0f : 0;
				Item.Ink.Set = bShades ? 0x20 : Flash;
			}
			C.Frame.Items.push_back(Item);
		}

		void AddFrontBlock(const FPictureContext& C, int32 TileX, int32 TileY, FFrameItem Item)
		{
			const uint16 Word = C.State.Grid[GridIndex(static_cast<uint32>(TileX), static_cast<uint32>(TileY))];
			const uint8 Number = static_cast<uint8>((Word & Tile::EventMask) >> 8);
			const FEvent& Event = C.State.Events[Number];
			uint8 Block = C.State.BlockPictures[Word & Tile::BlockMask];
			if (C.Passages != nullptr && C.Passages->IsWall(Word, Block))
			{
				return;
			}
			Item.X = TileX * BlockSize;
			Item.Y = TileY * BlockSize;
			if (Number == FrontEvent::WithSky || Event.Behaviour == ObjectBehaviour::TubeBehind)
			{
				Item.Ink = FInk::Clearing(SkyPixel);
			}
			else if (Number == FrontEvent::Whole || Event.Behaviour == ObjectBehaviour::TubeInFront)
			{
				Item.Ink = FInk::Clearing(0xff);
			}
			else if (Number == FrontEvent::Flickering)
			{
				Block = C.State.BlockPictures[C.State.bOddStep ? Event.A : Event.B];
				Item.Ink = FInk::Clearing(SkyPixel);
			}
			else if (Event.Behaviour == ObjectBehaviour::Shades)
			{
				Item.Kind = EFrameItem::Glass;
				Item.Source = {0, 0, BlockSize, BlockSize};
				Item.Ink = {1, 0, 0x8f, 0};
			}
			else if (Event.Behaviour == ObjectBehaviour::Glass)
			{
				FFrameItem Through = Item;
				Through.Kind = EFrameItem::Glass;
				Through.Source = {0, 0, BlockSize, BlockSize};
				Through.Ink = {1, 0, 0x0f, 0x80};
				Through.Mask = C.Looks.Blocks[Block];
				C.Frame.Items.push_back(Through);
				Item.Ink = {SkyPixel, 0xff, 0xff, 0};
			}
			else
			{
				return;
			}
			if (Item.Kind == EFrameItem::Image)
			{
				Item.Image = C.Looks.Blocks[Block];
			}
			C.Frame.Items.push_back(Item);
		}

		/** Draws the blocks that are in front of what lies in a box over it again. Cut is the box from the place that moves with Item. */
		void AddFrontBlocks(const FPictureContext& C, const FBox& Box, const FBox& Cut, int32 Item, const FThingsByKey& StepBefore)
		{
			const FFrameItem& Shown = C.Frame.Items[static_cast<std::size_t>(Item)];
			const FFrameItem* const Then = StepBefore.Before(Shown);
			// Between two steps it is seen on its way here, so the blocks in front of that have to be there too.
			const int32 WayX = Then != nullptr ? Then->X - Shown.X : 0;
			const int32 WayY = Then != nullptr ? Then->Y - Shown.Y : 0;
			FFrameItem Block;
			Block.Layer = PlayLayer::InLevel;
			Block.CutBy = Item;
			Block.Cut = Cut;
			const int32 LastX = std::min((Box.X + Box.Width - 1 + std::max(WayX, 0)) / BlockSize, LevelColumns - 1);
			const int32 LastY = std::min((Box.Y + Box.Height - 1 + std::max(WayY, 0)) / BlockSize, LevelRows - 1);
			for (int32 TileX = std::max(Box.X + std::min(WayX, 0), 0) / BlockSize; TileX <= LastX; ++TileX)
			{
				for (int32 TileY = std::max(Box.Y + std::min(WayY, 0), 0) / BlockSize; TileY <= LastY; ++TileY)
				{
					AddFrontBlock(C, TileX, TileY, Block);
				}
			}
		}

		void AddFrontBlocks(const FPictureContext& C, const FPicture& Picture, int32 Item, const FThingsByKey& StepBefore)
		{
			const FSprite& Sprite = SpriteOf(C, Picture);
			if (Sprite.Pixels.empty())
			{
				return;
			}
			const FBox Shown = ShownOf(C, Picture).Image.Box;
			const int32 Width = Shown.Width + (ColumnsOf(Sprite, Picture) - Sprite.Columns) * PixelsPerColumn;
			const int32 FromX = Picture.FromColumn * PixelsPerColumn - (Sprite.bPlanes ? Picture.Shift : 0);
			AddFrontBlocks(C, {Picture.Column * PixelsPerColumn + Shown.X, Picture.Y + Shown.Y, Width, Shown.Height},
				{FromX + Shown.X, Picture.FromRow + Shown.Y, Width, Shown.Height}, Item, StepBefore);
		}

		/** Guests bring their own pictures. */
		void AddGuest(const FPictureContext& C, uint8 Who)
		{
			constexpr uint32 KeysOfGuest = 0x02000000;
			const std::size_t First = C.Frame.Items.size();
			C.Guests[Who]->Show(C.Frame.Items);
			for (FFrameItem& Item : std::span(C.Frame.Items).subspan(First))
			{
				Item.Layer = PlayLayer::InLevel;
				Item.Key += Item.Key != 0 ? Who * KeysOfGuest : 0;
				uint8& Set = Item.Ink.Colours;
				Set = Set == IGuest::OwnColours ? C.ColoursOfGuests[Who] : Set == IGuest::HeroColours ? C.ColoursOfHeroes[Who] : Set;
			}
		}

		void AddAnnex(const FPictureContext& C)
		{
			if (C.Annex != nullptr)
			{
				C.Annex->Show(C);
			}
		}

		/** What stands on the screen is there for one player alone. */
		bool IsForAnother(const FPictureContext& C, const FPicture& Picture)
		{
			return Picture.bOnScreen && Picture.Who != C.State.Turn;
		}

		void PutBehind(const FPictureContext& C, int32 Index, FWaterPicture& Water, const FThingsByKey& StepBefore)
		{
			const FFrameItem Item = C.Frame.Items[static_cast<std::size_t>(Index)];
			const FBox Box{Item.X + Item.OffsetX, Item.Y + Item.OffsetY, Item.Source.Width, Item.Source.Height};
			AddFrontBlocks(C, Box, {Item.OffsetX, Item.OffsetY, Box.Width, Box.Height}, Index, StepBefore);
			Water.AddFirstRow(C, Box.X / PixelsPerColumn, Box.Y, Box.Width / PixelsPerColumn, Box.Height);
		}
	}

	void AddObjects(const FPictureContext& C, const FLevelPicture& Level, FWaterPicture& Water, const FFrame* Before, const FThingsByKey& StepBefore)
	{
		const std::span<const FPicture> All = C.Pictures();
		std::array<int32, FPlayOutput::MaxPictures> ItemOf{};
		std::array<int32, FPlayOutput::MaxPictures> EndOfOthers{};
		for (const uint8 Front : {uint8{0}, FPicture::InFront})
		{
			if (Front != 0 && C.Passages != nullptr)
			{
				C.Passages->AddInFront(C, FLevelPicture::SeenOnTheWay(C, Before));
			}
			for (std::size_t Index = 0; Index < All.size(); ++Index)
			{
				const FPicture& Picture = All[Index];
				// The frame of the boss's bar is all that stands on the screen before the level.
				if (Picture.Kind == EPicture::BehindAll || IsForAnother(C, Picture) || (Picture.bOnScreen && !C.bHasPanel) || (Picture.Mode & FPicture::InFront) != Front)
				{
					continue;
				}
				if (Picture.Kind == EPicture::Block)
				{
					Level.AddChangedBlock(C, Picture);
					continue;
				}
				ItemOf[Index] = static_cast<int32>(C.Frame.Items.size());
				if (Picture.Kind == EPicture::Guest || Picture.Kind == EPicture::Annex)
				{
					Picture.Kind == EPicture::Guest ? AddGuest(C, Picture.Who) : AddAnnex(C);
					EndOfOthers[Index] = static_cast<int32>(C.Frame.Items.size());
					continue;
				}
				AddObject(C, Picture);
			}
		}
		for (std::size_t Index = 0; Index < All.size(); ++Index)
		{
			const FPicture& Picture = All[Index];
			for (int32 Item = ItemOf[Index]; Item < EndOfOthers[Index]; ++Item)
			{
				PutBehind(C, Item, Water, StepBefore);
			}
			if (Picture.Kind != EPicture::Sprite || IsForAnother(C, Picture))
			{
				continue;
			}
			if ((Picture.Mode & FPicture::InFront) == 0)
			{
				AddFrontBlocks(C, Picture, ItemOf[Index], StepBefore);
			}
			if (Picture.bOnScreen && !C.ScreenLiesInCells())
			{
				continue;
			}
			const FSprite& Sprite = SpriteOf(C, Picture);
			Water.AddFirstRow(C, Picture.Column, Picture.Y, ColumnsOf(Sprite, Picture), Sprite.Rows);
		}
	}

	void AddBossBar(const FPictureContext& C, FWaterPicture& Water)
	{
		constexpr uint8 Colour = 0x20;
		constexpr int32 X = 280;
		constexpr int32 Bottom = 0x8c;
		constexpr int32 Width = 12;
		const FBoss& Boss = C.State.Boss;
		if (Boss.Health <= 0 || !C.bHasPanel)
		{
			return;
		}
		const bool bHit = C.State.ObjectFlash[static_cast<std::size_t>(Boss.Object)] >= 2;
		FFrameItem& Item = C.Frame.Items.emplace_back();
		Item.Kind = EFrameItem::Fill;
		Item.Layer = PlayLayer::OnScreen;
		Item.Ink = FInk::Solid(bHit ? 0 : Colour);
		Item.X = X;
		Item.Y = Bottom - Boss.Health;
		Item.Source = {0, 0, Width, Boss.Health};
		if (!C.ScreenLiesInCells())
		{
			return;
		}
		const FScreenCorner Corner = C.ScreenCorner();
		const int32 Beyond = Corner.X % PixelsPerColumn == 0 ? 0 : 1;
		Water.AddFirstRow(C, (Corner.X + X) / PixelsPerColumn, Corner.Y + Item.Y, Width / PixelsPerColumn + Beyond, Boss.Health);
	}
}
