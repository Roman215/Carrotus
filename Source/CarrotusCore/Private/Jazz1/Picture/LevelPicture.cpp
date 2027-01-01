#include "Jazz1/Picture/LevelPicture.h"

#include "Jazz1/Picture/Passages.h"
#include "Jazz1/Play/Objects.h"
#include "Presentation/FrameLayout.h"

#include <algorithm>
#include <cstdlib>

namespace Carrotus::Jazz1
{
	namespace
	{
		constexpr int32 BlockSize = FBlocks::Size;
		constexpr uint8 SkyPixel = FBlocks::SkyPixel;
		constexpr uint8 DarkSkyNumber = 0x1f;

		/** Whether some tiles of a background have a sky of their own dark colour. */
		bool HasDarkSky(const FLevel& Level)
		{
			return Level.Background == 1 || Level.Background == ManySkies || Level.HasWater();
		}

		/** The line above which a view that is drawn at once shows a sky, in a level with water. */
		int32 FreshSkyEnd(const FLevel& Level)
		{
			constexpr int32 DryLevel = 0x8a6;
			return (Level.WaterY > 0x7ff ? DryLevel : Level.WaterY) - PlayHeight;
		}

		uint32 TileXOf(const FPicture& Block)
		{
			return static_cast<uint32>(Block.Column * PixelsPerColumn / BlockSize);
		}

		uint32 TileYOf(const FPicture& Block)
		{
			return static_cast<uint32>(Block.Y / BlockSize);
		}

		FFrameItem FillOfSky(const FBox& Box, uint8 Number)
		{
			FFrameItem Fill;
			Fill.Kind = EFrameItem::Fill;
			Fill.Layer = PlayLayer::BehindLevel;
			Fill.Ink = FInk::Solid(Number);
			Fill.X = Box.X;
			Fill.Y = Box.Y;
			Fill.Source = {0, 0, Box.Width, Box.Height};
			return Fill;
		}

		/** Rows of the sky's numbers, which are the same all along a row. */
		void AddSkyRows(const FPictureContext& C, const FBox& Box, int32 Rows, uint8 Keep)
		{
			// A strip fills the whole width but where it is cut, here by its own box.
			const int32 Itself = static_cast<int32>(C.Frame.Items.size());
			FFrameItem& Sky = C.Frame.Items.emplace_back();
			Sky.Kind = EFrameItem::Strip;
			Sky.Layer = PlayLayer::BehindLevel;
			Sky.Image = C.Images.Sky;
			Sky.X = Box.X;
			Sky.Y = Box.Y;
			Sky.Source = {0, Box.Y, 1, Rows};
			Sky.CutBy = Itself;
			Sky.Cut = {0, 0, Box.Width, Box.Height};
			Sky.Ink.Keep = Keep;
		}

		/** A sky of which more is in sight than there are numbers: every hundred of them have another set of colours. */
		void AddWholeSky(const FPictureContext& C, const FBox& Box)
		{
			constexpr int32 LinesPerSet = SkyNumberCount * LinesPerSkyNumber;
			constexpr uint8 AllNumbers = 0xff;
			const int32 Bottom = Box.Y + Box.Height;
			for (int32 Top = Box.Y; Top < Bottom;)
			{
				const int32 Band = Top / LinesPerSet;
				const int32 Rows = std::min(Bottom, (Band + 1) * LinesPerSet) - Top;
				AddSkyRows(C, {Box.X, Top, Box.Width, Rows}, Rows, AllNumbers);
				C.Frame.Items.back().Ink.Colours = static_cast<uint8>(FirstSkyColours + Band % FPlayColours::SkySets);
				Top += Rows;
			}
		}
	}

	FLevelPicture::FLevelPicture(const FBlocks& Blocks, std::shared_ptr<const FHiddenGround> InHidden) : Hidden(std::move(InHidden))
	{
		for (std::size_t Number = 0; Number < BlankBlocks.size(); ++Number)
		{
			const std::span<const uint8> Pixels = Blocks.Block(static_cast<int32>(Number));
			const auto Skies = std::ranges::count(Pixels, SkyPixel);
			BlankBlocks[Number] = Skies == std::ssize(Pixels);
			SkyBlocks[Number] = Skies > std::ssize(Pixels) / 32;
		}
	}

	void FLevelPicture::Begin(const FPictureContext& C)
	{
		bStartsLevel = true;
		Step(C);
	}

	void FLevelPicture::Step(const FPictureContext& C)
	{
		StepFreshView(C);
		StepKeptBlocks(C);
	}

	void FLevelPicture::StepFreshView(const FPictureContext& C)
	{
		const FCamera& Camera = C.State.Camera;
		if (C.Output.bViewPut)
		{
			// The water falls to its place in the first step, and dries what was put in it too.
			bStartsLevel = bStartsLevel && C.State.Step <= 1;
			bShowsFreshSky = C.World.Level.HasWater() && (!C.SeesMore() || OriginalSeesSky(C, FreshSkyEnd(C.World.Level)));
			FreshView = {(C.ViewLeft() - Camera.MovedX) / PixelsPerColumn * PixelsPerColumn, C.ViewTop() - Camera.MovedY,
				C.World.ViewWidth + PixelsPerColumn, C.World.ViewHeight};
		}
		// What is only seen beside a panel comes into view above it.
		FBox AbovePanel = C.View();
		AbovePanel.Height = C.World.ViewHeight;
		FreshView = Common(FreshView, AbovePanel);
	}

	FLevelPicture::FSeenBlock FLevelPicture::BlockAt(const FPictureContext& C, int32 TileX, int32 TileY) const
	{
		const uint32 X = static_cast<uint32>(TileX);
		const uint32 Y = static_cast<uint32>(TileY);
		const std::size_t Place = GridIndex(X, Y);
		const uint16 Word = !C.SeesMore() ? C.State.Grid[Place] : TileY < LevelRows ? Hidden->Shown(Place, C.State.Grid[Place]) : Hidden->Below(TileX, TileY - LevelRows);
		return {X, Y, Word, C.State.BlockPictures[Word & Tile::BlockMask], false, {TileX * BlockSize, TileY * BlockSize, BlockSize, BlockSize}};
	}

	void FLevelPicture::StepKeptBlocks(const FPictureContext& C)
	{
		const FBox View = C.View();
		const auto Drop = [&](uint32 TileX, uint32 TileY) {
			std::erase_if(KeptBlocks, [&](const FSeenBlock& Block) { return Block.TileX == TileX && Block.TileY == TileY; });
		};
		if (C.Output.bGridReloaded)
		{
			for (const FSeenBlock& Block : BlocksInSight)
			{
				const bool bKept = std::any_of(KeptBlocks.begin(), KeptBlocks.end(),
					[&](const FSeenBlock& Other) { return Other.TileX == Block.TileX && Other.TileY == Block.TileY; });
				if (BlockAt(C, static_cast<int32>(Block.TileX), static_cast<int32>(Block.TileY)).Word != Block.Word && !bKept)
				{
					KeptBlocks.push_back(Block);
				}
			}
		}
		for (const FPicture& Picture : C.Pictures())
		{
			if (Picture.Kind == EPicture::Block)
			{
				const uint32 TileX = TileXOf(Picture);
				const uint32 TileY = TileYOf(Picture);
				Drop(TileX, TileY);
				FSeenBlock Block = BlockAt(C, static_cast<int32>(TileX), static_cast<int32>(TileY));
				Block.Picture = C.State.BlockPictures[static_cast<uint8>(Picture.Sprite)];
				Block.bChanged = true;
				KeptBlocks.push_back(Block);
			}
		}
		std::erase_if(KeptBlocks, [&](FSeenBlock& Block) {
			Block.Left = Common(Block.Left, View);
			return C.Output.bViewPut || Block.Left.IsEmpty();
		});
		BlocksInSight.clear();
		for (int32 TileX = View.X / BlockSize; TileX <= (View.X + View.Width - 1) / BlockSize; ++TileX)
		{
			for (int32 TileY = View.Y / BlockSize; TileY <= (View.Y + View.Height - 1) / BlockSize; ++TileY)
			{
				BlocksInSight.push_back(BlockAt(C, TileX, TileY));
			}
		}
	}

	void FLevelPicture::AddSky(const FPictureContext& C, const FBox& Box) const
	{
		if (C.World.Level.Background != ManySkies)
		{
			C.Frame.Items.push_back(FillOfSky(Box, SkyPixel));
			return;
		}
		const FBox InSky = Common(Box, {0, 0, LevelColumns * BlockSize, (LevelRows + FHiddenGround::RowsBelow) * BlockSize});
		if (SeesMoreSky(C.World))
		{
			AddWholeSky(C, InSky);
			return;
		}
		AddSkyRows(C, InSky, InSky.Height, 0xff);
	}

	bool FLevelPicture::OriginalSeesSky(const FPictureContext& C, int32 Above) const
	{
		const FCamera& Camera = C.State.Camera;
		const int32 Top = std::max<int32>(Camera.Y, 0);
		const int32 Bottom = std::min(Camera.Y + PlayHeight, Above);
		for (int32 TileX = Camera.X / BlockSize; TileX <= (Camera.X + PictureWidth - 1) / BlockSize; ++TileX)
		{
			for (int32 TileY = Top / BlockSize; TileY * BlockSize < Bottom; ++TileY)
			{
				const FSeenBlock Block = BlockAt(C, TileX, TileY);
				if (SkyBlocks[Block.Picture] && (Block.Word & Tile::DarkSky) == 0)
				{
					return true;
				}
			}
		}
		return false;
	}

	/** Above the depth its water makes it see, a level whose view is drawn at once shows the numbers of a sky it has no colours for. */
	void FLevelPicture::AddFreshSky(const FPictureContext& C) const
	{
		constexpr uint8 AllNumbers = 0xff;
		constexpr uint8 DryNumbers = 0x7f;
		if (!bShowsFreshSky || FreshView.IsEmpty())
		{
			return;
		}
		const int32 SkyEnd = FreshSkyEnd(C.World.Level);
		if (FreshView.Y < SkyEnd)
		{
			AddSkyRows(C, FreshView, std::min(FreshView.Height, SkyEnd - FreshView.Y), bStartsLevel ? DryNumbers : AllNumbers);
		}
	}

	FBox FLevelPicture::DarkPart(const FPictureContext& C, uint16 TileWord, const FBox& Box) const
	{
		if ((TileWord & Tile::DarkSky) == 0)
		{
			return {};
		}
		// Where a level has no dark sky, its view still gets one when all of it is drawn at once.
		return HasDarkSky(C.World.Level) ? Box : Common(Box, FreshView);
	}

	void FLevelPicture::AddBlock(const FPictureContext& C, const FSeenBlock& Block) const
	{
		const FBox& Shown = Block.Left;
		if (const FBox Dark = Block.bChanged ? Shown : DarkPart(C, Block.Word, Shown); !Dark.IsEmpty())
		{
			C.Frame.Items.push_back(FillOfSky(Dark, DarkSkyNumber));
		}
		if (!BlankBlocks[Block.Picture])
		{
			FFrameItem& Item = C.Frame.Items.emplace_back();
			Item.Kind = EFrameItem::Image;
			Item.Layer = PlayLayer::InLevel;
			Item.Ink = FInk::Clearing(SkyPixel);
			Item.Image = C.Looks.Blocks[Block.Picture];
			Item.X = Shown.X;
			Item.Y = Shown.Y;
			Item.Source = {Shown.X % BlockSize, Shown.Y % BlockSize, Shown.Width, Shown.Height};
			if (C.Passages != nullptr && C.Passages->IsWall(Block.Word, Block.Picture))
			{
				C.Passages->MakePale(C, Block.Picture);
			}
		}
	}

	void FLevelPicture::AddFace(const FPictureContext& C, const FSeenBlock& Block) const
	{
		if (!C.Looks.Boards[Block.Picture])
		{
			return;
		}
		const FBox& Place = C.Looks.FacePlace;
		const FBox Face{static_cast<int32>(Block.TileX) * BlockSize + Place.X, static_cast<int32>(Block.TileY) * BlockSize + Place.Y, Place.Width, Place.Height};
		const FBox Shown = Common(Block.Left, Face);
		if (Shown.IsEmpty())
		{
			return;
		}
		FFrameItem& Item = C.Frame.Items.emplace_back();
		Item.Kind = EFrameItem::Image;
		Item.Layer = PlayLayer::InLevel;
		Item.Ink = FInk::Clearing(C.Looks.Face.Clear);
		Item.Ink.Colours = C.SetOf(C.Looks.Face.Colours);
		Item.Image = C.Looks.Face.Image;
		Item.X = Shown.X;
		Item.Y = Shown.Y;
		Item.Source = {Shown.X - Face.X, Shown.Y - Face.Y, Shown.Width, Shown.Height};
	}

	FBox FLevelPicture::SeenOnTheWay(const FPictureContext& C, const FFrame* Before)
	{
		const FFrameLayer& View = C.Frame.Layers[PlayLayer::InLevel];
		const FFrameLayer& Then = Before != nullptr ? Before->Layers[PlayLayer::InLevel] : View;
		if (!IsStepAway(Then.X, View.X, C.Frame.PartsOfPixel) || !IsStepAway(Then.Y, View.Y, C.Frame.PartsOfPixel))
		{
			return {View.X, View.Y, C.World.ViewWidth, C.RowsInSight()};
		}
		return {std::min(View.X, Then.X), std::min(View.Y, Then.Y), C.World.ViewWidth + std::abs(Then.X - View.X), C.RowsInSight() + std::abs(Then.Y - View.Y)};
	}

	void FLevelPicture::AddLevel(const FPictureContext& C, const FFrame* Before) const
	{
		constexpr int32 Reach = 64;
		AddSky(C, {-Reach, -Reach, LevelColumns * BlockSize + 2 * Reach, (LevelRows + FHiddenGround::RowsBelow) * BlockSize + 2 * Reach});
		AddFreshSky(C);

		const FBox Seen = SeenOnTheWay(C, Before);
		const int32 Right = Seen.X + Seen.Width - 1;
		const int32 Bottom = Seen.Y + Seen.Height - 1;
		int32 Top = Seen.Y;
		for (const FPicture& Picture : C.Pictures())
		{
			if (Picture.Kind == EPicture::Mirror || Picture.Kind == EPicture::OtherMirror)
			{
				Top = std::min(Top, C.ViewTop() - FFrameLayout::RowsAboveMirror);
			}
		}
		for (int32 TileX = std::max(Seen.X, 0) / BlockSize; TileX <= Right / BlockSize; ++TileX)
		{
			// A warp to the very top puts the view above the level, where the column before ends.
			for (int32 TileY = (Top + LevelRows * BlockSize) / BlockSize - LevelRows; TileY <= Bottom / BlockSize; ++TileY)
			{
				const FSeenBlock Block = BlockAt(C, TileX, TileY);
				AddBlock(C, Block);
				AddFace(C, Block);
			}
		}
	}

	void FLevelPicture::AddKeptBlocks(const FPictureContext& C) const
	{
		for (const FSeenBlock& Block : KeptBlocks)
		{
			AddSky(C, Block.Left);
			AddBlock(C, Block);
			AddFace(C, Block);
		}
	}

	void FLevelPicture::AddChangedBlock(const FPictureContext& C, const FPicture& Picture) const
	{
		for (const FSeenBlock& Block : KeptBlocks)
		{
			if (Block.TileX == TileXOf(Picture) && Block.TileY == TileYOf(Picture))
			{
				AddBlock(C, Block);
				AddFace(C, Block);
			}
		}
	}

	void FLevelPicture::AddMoons(const FPictureContext& C, const FFrame* Before) const
	{
		for (const FPicture& Picture : C.Pictures())
		{
			if (Picture.Kind == EPicture::BehindAll && Picture.Who == C.State.Turn)
			{
				AddMoon(C, Picture, SeenOnTheWay(C, Before));
			}
		}
	}

	void FLevelPicture::AddMoon(const FPictureContext& C, const FPicture& Moon, const FBox& Seen) const
	{
		constexpr int32 Rows = 28;
		std::vector<FFrameItem>& Items = C.Frame.Items;
		const int32 Item = static_cast<int32>(Items.size());
		FFrameItem& Shown = Items.emplace_back();
		Shown.Layer = PlayLayer::InSky;
		Shown.X = (C.World.ViewWidth - PictureWidth) / 2 + Moon.Column * PixelsPerColumn - C.State.Camera.X;
		// As high up in a view from far away as in the original's.
		Shown.Y = (Moon.Y - C.State.Camera.Y) * C.World.ViewHeight / PlayHeight;
		Shown.Image = C.Looks.Blocks[static_cast<std::size_t>(Moon.Sprite) % C.Looks.Blocks.size()];
		Shown.Source = {0, 0, BlockSize, Rows};
		Shown.Ink = FInk::Clearing(SkyPixel);
		// It stands still in the view, so all the level that passes it on the way from the step before has to hide it.
		const FBox Passed{Seen.X + Shown.X, Seen.Y + Shown.Y, Seen.Width - C.World.ViewWidth + BlockSize, Seen.Height - C.RowsInSight() + Rows};
		// Whatever is not sky hides it: a block's numbers below the sky's, and a dark sky where the block has none of its own.
		for (int32 TileX = Passed.X / BlockSize; TileX <= (Passed.X + Passed.Width) / BlockSize; ++TileX)
		{
			for (int32 TileY = Passed.Y / BlockSize; TileY <= (Passed.Y + Passed.Height) / BlockSize; ++TileY)
			{
				const std::size_t First = Items.size();
				const FSeenBlock Before = BlockAt(C, TileX, TileY);
				AddBlock(C, Before);
				for (std::size_t Index = First; Index < Items.size(); ++Index)
				{
					FFrameItem& Block = Items[Index];
					Block.CutBy = Item;
					Block.Cut = {0, 0, BlockSize, Rows};
					if (Block.Kind == EFrameItem::Image)
					{
						Block.Ink.ClearFrom = SkyPixel;
						Block.Ink.ClearTo = 0xff;
					}
					else if (Index + 1 < Items.size())
					{
						Block.Kind = EFrameItem::Image;
						Block.Image = Items[Index + 1].Image;
						Block.Source.X = Block.X - TileX * BlockSize;
						Block.Source.Y = Block.Y - TileY * BlockSize;
						Block.Ink = {SkyPixel + 1, 0xff, 0, DarkSkyNumber};
					}
				}
				AddFace(C, Before);
			}
		}
	}
}
