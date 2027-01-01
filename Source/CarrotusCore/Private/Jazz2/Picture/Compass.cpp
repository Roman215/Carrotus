#include "Jazz2/Picture/Compass.h"

#include "Jazz2/Picture/FrontWalls.h"
#include "Jazz2/Play/StepContext.h"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <span>

namespace Carrotus::Jazz2
{
	namespace
	{
		constexpr int32 Brightest = 255;
		/** No other keys in a frame are as high as these. */
		constexpr uint32 KeyOfArrows = 0xa0000000;
		constexpr uint32 KeyOfGlow = 0xb0000000;
		constexpr uint32 KeyOfHidden = 0xc0000000;

		/** A rabbit's middle is a little below the place that moves. */
		constexpr int32 MiddleBelow = 4;

		/** To where a thing is, or to the nearest end of a way out that is several tiles large. */
		FGuideWay WayTo(const FPlayer& P, const FThingLeft& Thing)
		{
			const int32 X = P.X / Pixel;
			const int32 Y = P.Y / Pixel + MiddleBelow;
			return {std::clamp(X, Thing.Place.X, Thing.Place.X + Thing.Place.Width) - X, std::clamp(Y, Thing.Place.Y, Thing.Place.Y + Thing.Place.Height) - Y};
		}

		EGuided GuidedBy(FThingLeft::EKind Kind)
		{
			switch (Kind)
			{
			case FThingLeft::EKind::Item:
				return EGuided::Item;
			case FThingLeft::EKind::Exit:
				return EGuided::Exit;
			default:
				return EGuided::Enemy;
			}
		}

		/** What is added to the picture where something shines, up to all of a colour. */
		FColourSet MakeGlow(const FColour& Colour)
		{
			FColourSet Made{};
			for (std::size_t Number = 0; Number < Made.size(); ++Number)
			{
				std::ranges::transform(Colour, Made[Number].begin(), [Number](uint8 Part) { return static_cast<uint8>(Part * static_cast<int32>(Number) / Brightest); });
			}
			return Made;
		}

		bool IsHidden(const FFrontWalls& Walls, const FThingLeft& Thing)
		{
			const int32 CellX = Thing.Place.X / TileSize;
			const int32 CellY = Thing.Place.Y / TileSize;
			for (int32 Layer = 0; Layer < PlayLayer; ++Layer)
			{
				if (Thing.Place.X >= 0 && Thing.Place.Y >= 0 && Walls.Has(Layer, CellX, CellY))
				{
					return true;
				}
			}
			return false;
		}

		/** The object that a picture shows, or 0. */
		std::size_t ObjectOf(const FPicture& Picture)
		{
			constexpr uint32 Others = 0x40000000;
			constexpr uint32 ObjectMask = 0xffff;
			return Picture.Key < Others ? Picture.Key & ObjectMask : 0;
		}
	}

	bool FCompass::HasMade(const FFrameItem& Item) { return Item.Key >= KeyOfArrows; }

	void FCompass::AddHidden(const FViewContext& C, const FFrontWalls& Walls)
	{
		static const FColourSet Gold = MakeGlow({255, 196, 70});
		static const FColourSet Red = MakeGlow({255, 70, 50});
		constexpr float StepsOfBreath = 90.0f;
		constexpr float Turn = 2.0f * std::numbers::pi_v<float>;
		const float Breath = (1.0f + std::sin(static_cast<float>(C.State.Steps) * Turn / StepsOfBreath)) / 2.0f;
		const FSheetPicture& Glow = C.Images.Glow(Breath);
		const int32 Radius = C.Images.Sheet().Place(Glow.Image).Width / 2;
		Hidden.assign(C.State.Objects.size(), uint8{0});
		for (const FThingLeft& Thing : Left)
		{
			if (Thing.Object == 0 || !IsHidden(Walls, Thing))
			{
				continue;
			}
			Hidden[static_cast<std::size_t>(Thing.Object)] = 1;
			const FObject& O = C.State.Objects[static_cast<std::size_t>(Thing.Object)];
			FFrameItem& Item = C.Add(ViewLayer::Things, Glow);
			Item.Ink.Colours = C.Colours.FindOther(Thing.Kind == FThingLeft::EKind::Item ? Gold : Red);
			Item.Ink.Below = FInk::AllQuarters;
			Item.X = O.X;
			Item.Y = O.Y;
			Item.OffsetX = -Radius;
			Item.OffsetY = -Radius;
			Item.Key = KeyOfGlow + static_cast<uint32>(Thing.Object);
		}
		const std::size_t First = C.Frame.Items.size();
		for (const FPicture& Picture : C.Output.Pictures)
		{
			if (Hidden[ObjectOf(Picture)] != 0)
			{
				AddThing(C, Picture);
			}
		}
		for (FFrameItem& Shown : std::span(C.Frame.Items).subspan(First))
		{
			Shown.Key += KeyOfHidden;
			Shown.Ink.Own = 3;
			Shown.Ink.Below = 1;
		}
	}

	const FThingLeft& FCompass::Choose(const FPlayer& P, FGuidedTo& To) const
	{
		// It stays with one thing until another is clearly nearer.
		constexpr int32 ClearlyNearer = 24;
		const int32 LastOfAll = (World.TileColumns() + World.TileRows()) * TileSize;
		const auto Length = [&](const FThingLeft& Thing) { return WayTo(P, Thing).Length() - (Thing.From == To.From ? ClearlyNearer : 0) + (Thing.bIsAway ? LastOfAll : 0); };
		const FThingLeft& Nearest = *std::ranges::min_element(Left, {}, Length);
		To.From = Nearest.From;
		return Nearest;
	}

	void FCompass::AddArrows(const FViewContext& C)
	{
		static const FColourSet Colours = FGuideArrows::Colours(Brightest);
		constexpr int32 Radius = 50;
		const FPlayer& P = C.Player();
		if (Left.empty() || P.Health <= 0 || P.Finished != 0 || C.State.LevelEnd != ELevelEnd::NotYet)
		{
			return;
		}
		FGuidedTo& To = Guided[static_cast<std::size_t>(C.Index)];
		const bool bIsDone = Left.front().Kind == FThingLeft::EKind::Exit;
		const std::span<const FThingLeft> Shown = bIsDone ? std::span<const FThingLeft>(Left) : std::span(&Choose(P, To), 1);
		Ways.clear();
		for (const FThingLeft& Thing : Shown)
		{
			Ways.push_back(WayTo(P, Thing));
		}
		FGuideArrows::Turn(To.Angles, Ways);
		for (std::size_t Index = 0; Index < Shown.size(); ++Index)
		{
			C.Images.Arrows().Add(C.Frame, {.Layer = C.LayerOf(ViewLayer::Things), .Colours = C.Colours.FindOther(Colours), .Key = KeyOfArrows + static_cast<uint32>(Index),
				.Guided = GuidedBy(Shown[Index].Kind), .X = P.X, .Y = P.Y + MiddleBelow * Pixel, .Radius = Radius, .Angle = To.Angles[Index], .Away = Ways[Index].Length()});
		}
	}
}
