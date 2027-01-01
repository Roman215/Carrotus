#include "Guests/FirstThings.h"
#include "Jazz2/Picture/MadePictures.h"
#include "Jazz2/Picture/ShieldPictures.h"
#include "Jazz2/Picture/Shining.h"
#include "Jazz2/Picture/ViewContext.h"
#include "Jazz2/Play/StepContext.h"

#include <cstdlib>

namespace Carrotus::Jazz2
{
	namespace
	{
		constexpr uint8 White = 0x0f;

		/** Half of it is what lies behind. */
		void ShineThrough(FInk& Ink)
		{
			Ink.Own = 2;
			Ink.Below = 2;
		}

		bool IsFirstThing(const FViewContext& C, int32 Frame) { return C.Bank.IsOf(Frame, Guests::FFirstThings::SetNumber); }

		/** Whether it is painted in others than the level's. */
		bool HasOwnColours(const FViewContext& C, int32 Frame) { return C.Bank.IsOf(Frame, Character::FirstJazz) || C.Bank.LookOf(Frame) != 0 || IsFirstThing(C, Frame); }

		/** All of it in one colour of the first game's, but for those of its sprites that keep their shades in the flash of who is hit. */
		void FlashAsAtHome(const FViewContext& C, const FPicture& Picture, FInk& Ink)
		{
			const auto Sprite = static_cast<std::size_t>(Picture.Frame - C.Bank.Animation(C.Bank.First(Guests::FFirstThings::SetNumber)).FirstFrame);
			const bool bShades = Picture.Param == Jazz1::FPicture::Flash && C.World.Level.Lent->World.Sprites.Sprites[Sprite].bPlanes;
			Ink.Keep = bShades ? 0x0f : 0;
			Ink.Set = bShades ? 0x20 : Picture.Param;
		}

		FInk InkOf(const FViewContext& C, const FPicture& Picture, FInk Ink)
		{
			Ink.Colours = HasOwnColours(C, Picture.Frame) ? C.Colours.FindPlayer(C.Bank, Picture.Frame, 0) : Ink.Colours;
			switch (Picture.Mode)
			{
			case EDrawMode::Translucent:
				ShineThrough(Ink);
				break;
			case EDrawMode::Gem:
			case EDrawMode::TurnedTranslucent:
				Ink.Colours = C.Colours.Find(EColours::Gem, Picture.Mode == EDrawMode::Gem ? Picture.Param : Picture.Variant);
				Ink.Below = 1;
				break;
			case EDrawMode::Flat:
				Ink.Keep = 0;
				Ink.Set = White;
				break;
			case EDrawMode::PlayerColours:
				Ink.Colours = C.Colours.FindPlayer(C.Bank, Picture.Frame, C.State.Players[Picture.Param].OwnColours);
				break;
			case EDrawMode::Frozen:
				Ink.Colours = C.Colours.Find(EColours::Ice);
				ShineThrough(Ink);
				break;
			case EDrawMode::Turned:
				if (Picture.bFlashes)
				{
					Ink.Colours = C.Colours.Find(EColours::Flash);
				}
				else if (Picture.bFrozen)
				{
					Ink.Colours = C.Colours.Find(EColours::IceByColour);
					ShineThrough(Ink);
				}
				else if (Picture.Variant != 0)
				{
					Ink.Colours = C.Colours.Find(EColours::Lit, Picture.Variant);
				}
				break;
			case EDrawMode::Plain:
				if (Picture.Param != 0 && IsFirstThing(C, Picture.Frame))
				{
					FlashAsAtHome(C, Picture, Ink);
				}
				break;
			default:
				break;
			}
			return Ink;
		}

		FFrameItem& AddPlain(const FViewContext& C, const FPicture& Picture)
		{
			const FLoadedFrame& Frame = C.Bank.Drawn(Picture.Frame);
			FFrameItem& Item = C.Add(ViewLayer::Things, C.Images.Sprite(Picture.Frame));
			Item.bMirrored = Picture.Direction < 0;
			Item.OffsetX = Item.bMirrored ? -Frame.Hot.X - Frame.Width + 1 : Frame.Hot.X;
			Item.OffsetY = Frame.Hot.Y;
			return Item;
		}

		FFrameItem* AddMade(const FViewContext& C, const FMadePicture& Made)
		{
			if (!Made.IsThere())
			{
				return nullptr;
			}
			FFrameItem& Item = C.Add(ViewLayer::Things, Made.Picture);
			Item.OffsetX = Made.X;
			Item.OffsetY = Made.Y;
			return &Item;
		}

		/** The rope of a swinging vine, row by row further aside. */
		void AddVine(const FViewContext& C, const FPicture& Picture)
		{
			constexpr int32 VineSet = 0x6a;
			constexpr uint8 FirstClear = 0x80;
			const FObject& Vine = C.State.Objects[static_cast<std::size_t>(Picture.Frame)];
			const int32 Number = C.Bank.Animation(C.Bank.First(VineSet) + 1).FirstFrame;
			const FLoadedFrame& Frame = C.Bank.Drawn(Number);
			const int32 Swing = Vine.Own[4];
			const int32 Length = Vine.Own[3] - std::abs(Swing / 0x800);
			for (int32 Row = 0; Frame.Height != 0 && Row < Length; ++Row)
			{
				FFrameItem& Item = C.Add(ViewLayer::Things, C.Images.Sprite(Number));
				Item.Ink.ClearFrom = FirstClear;
				Item.Ink.ClearTo = 0xff;
				Item.X = Picture.X;
				Item.Y = Picture.Y;
				Item.OffsetX = (Row * Row + 0x20) * (Swing / 0x40) / Pixel + Frame.Hot.X;
				Item.OffsetY = Row;
				Item.Source = {0, Row % Frame.Height, Frame.Width, 1};
			}
		}

		FMadePicture MakeFrozenThing(const FViewContext& C, const FPicture& Picture)
		{
			const FColourSet& Seen = HasOwnColours(C, Picture.Frame) ? C.Colours.All()[C.Colours.FindPlayer(C.Bank, Picture.Frame, 0)] : C.World.Tileset.Colours;
			return MakeFrozen(C.Bank, C.Images, Seen, Picture.Frame, Picture.Direction < 0);
		}
	}

	void AddThing(const FViewContext& C, const FPicture& Picture)
	{
		FFrameItem* Item = nullptr;
		switch (Picture.Mode)
		{
		case EDrawMode::Turned:
		case EDrawMode::TurnedTranslucent:
			Item = AddMade(C, MakeTurned(C.Bank, C.Images, Picture.Frame, Picture.Direction, Picture.Param));
			if (Item != nullptr)
			{
				Item->bFromCorner = true;
			}
			break;
		case EDrawMode::Scaled:
			Item = AddMade(C, MakeScaled(C.Bank, C.Images, Picture.Frame, Picture.Param));
			break;
		case EDrawMode::Frozen:
			Item = AddMade(C, MakeFrozenThing(C, Picture));
			break;
		case EDrawMode::Vine:
			AddVine(C, Picture);
			break;
		case EDrawMode::Bubble:
		case EDrawMode::Shine:
		case EDrawMode::Fire:
		case EDrawMode::Plasma:
			C.Shields.Add(C, Picture);
			break;
		default:
			Item = &AddPlain(C, Picture);
			break;
		}
		if (Item != nullptr)
		{
			Item->Ink = InkOf(C, Picture, Item->Ink);
			Item->Ink.Shines = Shines(C.State, Picture) ? FInk::AllQuarters : 0;
			Item->X = Picture.X;
			Item->Y = Picture.Y;
			Item->OffsetX += Picture.FromX;
			Item->OffsetY += Picture.FromY;
			Item->Key = Picture.Key;
		}
	}

	void AddThings(const FViewContext& C, int32 Layer)
	{
		for (const FPicture& Picture : C.Output.Pictures)
		{
			if (Picture.Layer == Layer)
			{
				AddThing(C, Picture);
			}
		}
	}
}
