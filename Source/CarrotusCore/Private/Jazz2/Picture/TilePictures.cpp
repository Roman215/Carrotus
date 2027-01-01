#include "Jazz2/Picture/FrontWalls.h"
#include "Jazz2/Picture/HiddenTiles.h"
#include "Jazz2/Picture/ViewContext.h"
#include "Jazz2/Play/StepContext.h"

#include <algorithm>
#include <array>
#include <cstdlib>

namespace Carrotus::Jazz2
{
	namespace
	{
		/** The original's artists drew for a view of this size; in a larger one the layers keep their places about its middle. */
		constexpr int32 DrawnForWidth = 320;
		constexpr int32 DrawnForHeight = 200;

		struct FLayerPlace
		{
			int32 X = 0;
			int32 Y = 0;
		};

		int32 AtSpeed(int32 Speed, int32 Place)
		{
			return static_cast<int32>(static_cast<int64>(Speed) * Place >> 16);
		}

		/** Overflows as the original does, which after a long while shows a layer that moves by itself jump. */
		int32 ByItself(int32 Speed, int32 Steps)
		{
			return static_cast<int32>(static_cast<uint32>(Speed) * static_cast<uint32>(Steps));
		}

		FLayerPlace PlaceOf(const FLayer& Layer, const FViewContext& C, int32 CameraX, int32 CameraY)
		{
			const int32 MoreAcross = (C.Window.Width - DrawnForWidth) * (Pixel / 2);
			const int32 MoreDown = (C.Window.Height - DrawnForHeight) * (Pixel / 2);
			FLayerPlace Place;
			Place.X = (Layer.OwnSpeedX == 0 ? AtSpeed(Layer.SpeedX, CameraX + MoreAcross) : ByItself(Layer.OwnSpeedX, C.State.Steps)) - MoreAcross;
			Place.Y = Layer.OwnSpeedY == 0 ? AtSpeed(Layer.SpeedY, CameraY + MoreDown) : ByItself(Layer.OwnSpeedY, C.State.Steps);
			const bool bEndsWithView = (Layer.Flags & (FLayer::LimitsView | FLayer::RepeatsY)) == FLayer::LimitsView;
			Place.Y -= bEndsWithView ? MoreDown * 2 : MoreDown;
			return Place;
		}

		/** Somebody whose keys are reversed sees the level sway, each layer in its own time. */
		void Sway(std::array<FLayerPlace, LayerCount>& Places, const FViewContext& C)
		{
			constexpr int32 Most = 0x80;
			constexpr std::array<int32, 7> Strength{4, 3, 0, 0, 2, 2, 1};
			constexpr std::array<int32, 7> Later{-0x200, -0x100, 0, 0, 0, 0x100, 0x200};
			const FPlayer& P = C.Player();
			if (P.SinceReversed == 0)
			{
				return;
			}
			const int32 Amount = std::min({P.SinceReversed, P.ReversedTime - P.SinceReversed, Most});
			for (std::size_t Index = 0; Index < Strength.size(); ++Index)
			{
				const int32 Angle = Later[Index] + P.SinceReversed * 8;
				Places[Index].X += Sine(Angle) * Strength[Index] * Amount / 4;
				Places[Index].Y += Cosine(Angle) * Strength[Index] * Amount / 6;
				const FLayer& Layer = C.World.Level.Layers[Index];
				if ((Layer.Flags & (FLayer::LimitsView | FLayer::RepeatsY)) == FLayer::LimitsView)
				{
					Places[Index].Y = std::min(Places[Index].Y, (Layer.Height * TileSize - C.Window.Height) * Pixel);
				}
			}
		}

		/** The first and one past the last of the tiles that show in a stretch of pixels which moves from one place to another. */
		struct FTileSpan
		{
			FTileSpan(int32 Now, const int32* Before, int32 Size)
			{
				constexpr int32 Near = 64 * Pixel;
				const int32 Other = Before != nullptr && std::abs(static_cast<int64>(*Before) - Now) <= Near ? *Before : Now;
				First = (std::min(Now, Other) >> 16) >> 5;
				End = (((std::max(Now, Other) >> 16) + Size) >> 5) + 1;
			}

			int32 First;
			int32 End;
		};

		/** Whether a layer still fills the view where the level ends. In the rows that are seen below it its last one then goes on. */
		bool GoesOnBelow(const FLayer& Layer, const FViewContext& C)
		{
			if (C.World.ViewBelow == 0 || Layer.OwnSpeedY != 0 || (Layer.Flags & FLayer::RepeatsY) != 0)
			{
				return false;
			}
			const int32 Lowest = std::max(C.World.BottomEnd() - C.Window.Height * Pixel, 0);
			return Layer.Height * TileSize - PlaceOf(Layer, C, C.Player().CameraX, Lowest).Y / Pixel >= C.Window.Height;
		}

		/** A cell's place in a layer of this size, or -1 where there is none. */
		int32 Wrapped(int32 Cell, int32 Size, bool bRepeats)
		{
			if (bRepeats)
			{
				return (Cell % Size + Size) % Size;
			}
			return Cell >= 0 && Cell < Size ? Cell : -1;
		}
	}

	void AddLayers(const FViewContext& C)
	{
		std::array<FLayerPlace, LayerCount> Places{};
		// The last layer stands still.
		for (std::size_t Index = 0; Index + 1 < Places.size(); ++Index)
		{
			Places[Index] = PlaceOf(C.World.Level.Layers[Index], C, C.Player().CameraX, C.Player().CameraY);
		}
		Sway(Places, C);
		for (std::size_t Index = 0; Index < Places.size(); ++Index)
		{
			const FLayer& Layer = C.World.Level.Layers[Index];
			const bool bGoesWithView = Layer.SpeedX == Pixel && Layer.SpeedY == Pixel && Layer.OwnSpeedX == 0 && Layer.OwnSpeedY == 0;
			C.Frame.Layers.push_back({.X = Places[Index].X, .Y = Places[Index].Y, .Window = C.Seen(), .bIsLit = bGoesWithView});
		}
		C.Frame.Layers.push_back({.X = C.Player().CameraX, .Y = C.Player().CameraY, .Window = C.Seen(), .bIsLit = true});
		C.Frame.Layers.push_back({0, 0, C.Seen(), FFrameLayer::Dry});
		C.Frame.Layers.push_back(C.ScreenLayer());
	}

	void AddTiles(const FViewContext& C, int32 Index)
	{
		const FLevelFile& Level = C.World.Level;
		const FLayer& Layer = Level.Layers[static_cast<std::size_t>(Index)];
		if (!Layer.bHasTiles)
		{
			return;
		}
		const uint8 Number = C.LayerOf(Index);
		const FFrameLayer& Now = C.Frame.Layers[Number];
		const FFrameLayer* const Before = C.Previous != nullptr ? &C.Previous->Layers[Number] : nullptr;
		const FTileSpan Columns(Now.X, Before != nullptr ? &Before->X : nullptr, C.Window.Width);
		const FTileSpan Rows(Now.Y, Before != nullptr ? &Before->Y : nullptr, C.Seen().Height);
		const bool bAround = (Layer.Flags & FLayer::RepeatsX) != 0;
		// A layer's last group of four tiles is whole, whether the layer is as wide or not.
		const int32 Across = bAround ? Layer.RepeatedWidth : Layer.GroupsAcross() * 4;
		const bool bGoesOnBelow = GoesOnBelow(Layer, C);
		for (int32 Row = Rows.First; Row < Rows.End; ++Row)
		{
			const int32 CellY = Wrapped(bGoesOnBelow ? std::min(Row, Layer.Height - 1) : Row, Layer.Height, (Layer.Flags & FLayer::RepeatsY) != 0);
			for (int32 Column = Columns.First; CellY >= 0 && Column < Columns.End; ++Column)
			{
				const int32 CellX = Wrapped(Column, Across, bAround);
				if (CellX < 0)
				{
					continue;
				}
				const uint16 Group = Layer.Groups[static_cast<std::size_t>(CellY * Layer.GroupsAcross() + CellX / 4)];
				const uint16 There = C.State.Groups[Group][static_cast<std::size_t>(CellX % 4)];
				const uint16 Word = Index == PlayLayer && C.Hidden != nullptr ? C.Hidden->Shown(CellX, CellY, There) : There;
				const int32 Named = Word & TileWord::NumberMask;
				if (Named == 0)
				{
					continue;
				}
				const int32 Animated = Named - Level.FirstAnimated;
				const int32 Shown = Animated >= 0 && Animated < static_cast<int32>(C.State.TileCycles.size()) ? C.State.TilesNow[static_cast<std::size_t>(Animated)] : Named;
				FFrameItem& Item = C.Add(Index, C.Images.Tile(Shown & TileWord::NumberMask));
				Item.OffsetX = Column * TileSize;
				Item.OffsetY = Row * TileSize;
				Item.bMirrored = ((Word | Shown) & TileWord::Flipped) != 0;
				// An animated tile is what it shows now; a picture of it that is mirrored is a plain tile.
				if ((Shown & TileWord::Flipped) == 0 && Level.TileKinds[static_cast<std::size_t>(Shown)] == static_cast<uint8>(ETileKind::Translucent))
				{
					Item.Ink.Own = 3;
					Item.Ink.Below = 1;
				}
				if (C.FrontWalls != nullptr && C.FrontWalls->Has(Index, CellX, CellY))
				{
					Item.Ink.Own = 1;
					Item.Ink.Below = FInk::AllQuarters - 1;
				}
			}
		}
	}
}
