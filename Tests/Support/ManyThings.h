#pragma once

#include "Presentation/Frame.h"
#include "Presentation/ImageSheet.h"

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <vector>

namespace Carrotus::Tests
{
	/** Numbers from a shared start, so that every run draws the same. */
	class FNumbers
	{
	public:
		int32 Below(int32 Most)
		{
			State ^= State << 13;
			State ^= State >> 17;
			State ^= State << 5;
			return static_cast<int32>(State % static_cast<uint32>(Most));
		}
		int32 Between(int32 Least, int32 Most) { return Least + Below(Most - Least + 1); }

	private:
		uint32 State = 0x1234567;
	};

	enum class EManyThings : uint8
	{
		Plain,
		InViews,
		/** And some of them seen through. */
		InViewsTranslucent,
	};

	/**
	 * Two steps of a frame with every kind of item in every kind of ink, some of it moving, over water and through a window's
	 * edge; or the same seen in two views beside each other, with ground, water and light, and with things in front of them.
	 */
	class FManyThings
	{
	public:
		explicit FManyThings(EManyThings InKind)
			: Kind(InKind)
		{
			for (int32 Image = 0; Image < Images; ++Image)
			{
				const int32 Width = Numbers.Between(8, 90);
				AddRandom(Width, Numbers.Between(8, 60));
			}
			Strip = Sheet.Add(1, 256, std::vector<uint8>(256, 0x33));
			Bubble = AddRandom(64, 32);
			Ground = AddRandom(FFrameGround::Side, FFrameGround::Side);
			Backdrop = AddRandom(FFrameBackdrop::Side, FFrameBackdrop::Side);
			Sheet.SetAside(64);
			MakeStep(Before);
			After = Before;
			After.Layers[0].X += 7;
			After.Layers[0].Y -= 3;
			for (FFrameItem& Item : After.Items)
			{
				Item.X += Item.Key == 0 ? 0 : Numbers.Between(-9, 9);
				Item.Y += Item.Key == 0 ? 0 : Numbers.Between(-9, 9);
			}
			for (FFrameView& View : After.Views)
			{
				View.Ground.U += 0x2a000;
				View.Ground.V -= 0x13800;
				View.Water.Surface -= 5;
				++View.Water.Steps;
			}
		}

		/** Every second image gets other pixels. */
		void ReplaceSome()
		{
			for (int32 Image = 0; Image < Images; Image += 2)
			{
				const FImageSheet::FPlace& Place = Sheet.Place(Image);
				Sheet.Replace(Image, std::vector<uint8>(static_cast<std::size_t>(Place.Width * Place.Height), static_cast<uint8>(0x20 + Image)));
			}
		}

		/** Shows an image that is made for one step alone, in front of all. */
		void MakeOfStep()
		{
			constexpr int32 Side = 40;
			Sheet.ClearAside();
			FFrameItem& Item = After.Items.back();
			Item = {};
			Item.X = 30;
			Item.Y = 10;
			Item.Image = Sheet.AddAside(Side, Side, std::vector<uint8>(Side * Side, static_cast<uint8>(Numbers.Below(256))));
		}

		FImageSheet Sheet;
		FFrame Before;
		FFrame After;

	private:
		static constexpr int32 Images = 12;
		static constexpr int32 KindCount = 5;

		int32 AddRandom(int32 Width, int32 Height)
		{
			std::vector<uint8> Pixels(static_cast<std::size_t>(Width * Height));
			for (uint8& Pixel : Pixels)
			{
				Pixel = static_cast<uint8>(Numbers.Below(256));
			}
			return Sheet.Add(Width, Height, Pixels);
		}

		void MakeStep(FFrame& Frame)
		{
			Frame.Width = 240;
			Frame.Height = 120;
			Frame.Colours.resize(Kind == EManyThings::Plain ? 1 : 3);
			for (FColourSet& Set : Frame.Colours)
			{
				for (FColour& Colour : Set)
				{
					Colour = {static_cast<uint8>(Numbers.Below(256)), static_cast<uint8>(Numbers.Below(256)), static_cast<uint8>(Numbers.Below(256))};
				}
			}
			Frame.Layers = {{40, 60, {0, 0, 240, 100}, 120}, {0, 0, {20, 0, 200, 100}, FFrameLayer::Dry}, {0, 0, {0, 100, 240, 20}, FFrameLayer::Dry}};
			AddItem(Frame, EFrameItem::Strip, Strip);
			for (int32 Item = 0; Item < 120; ++Item)
			{
				AddItem(Frame, static_cast<EFrameItem>(Item % KindCount), Item % KindCount == 1 ? Strip : Numbers.Below(Images));
			}
			if (Kind != EManyThings::Plain)
			{
				AddViews(Frame);
				return;
			}
			// In front of it all things in pixels of their own size, wet from the same line of the display on, and others of yet another.
			Frame.Layers.push_back({.Window = {30, 10, 400, 250}, .Scale = {2, 3}, .WaterOf = 0});
			Frame.Layers.push_back({.Window = {100, 40, 500, 200}, .Scale = {4, 4}});
			for (int32 Item = 0; Item < 20; ++Item)
			{
				AddItem(Frame, static_cast<EFrameItem>(Item % 3), Item % 3 == 1 ? Strip : Numbers.Below(Images));
				Frame.Items.back().Layer = static_cast<uint8>(Item < 14 ? 3 : 4);
			}
		}

		void AddViews(FFrame& Frame)
		{
			// The first view is dark to one side, has water from its middle on and bubbles; the others only glare.
			Frame.Views.push_back({{0, 0, 112, 120}, {Ground, 0x123456, 0x345678, {10, 60, 200}, 100}, {true, 1, 50, 77, 0, 1}, MakeLight(112, 120, 0, 90)});
			Frame.Views.push_back({{120, 0, 120, 64}, {Ground, 0x7123456, 0x1345678, {90, 0, 20}, 0}, {}, MakeLight(120, 64, 60, 127)});
			Frame.Views.push_back({{120, 64, 120, 56}, {}, {}, MakeLight(120, 56, 60, 127), {Backdrop, 0x12000, -0x9000}});
			Frame.Items.resize(40);
			for (FFrameItem& Item : Frame.Items)
			{
				Item.Ink.Colours = static_cast<uint8>(Numbers.Below(3));
				if (Kind == EManyThings::InViewsTranslucent)
				{
					Item.Ink.Own = static_cast<uint8>(Numbers.Between(1, 4));
					Item.Ink.Below = static_cast<uint8>(Numbers.Below(5));
				}
				Item.bMirrored = Item.Kind == EFrameItem::Image && Numbers.Below(2) == 0;
			}
			for (const int32 X : {10, 40, 130, 190})
			{
				FFrameItem Item;
				Item.Kind = EFrameItem::Bubble;
				Item.Layer = 1;
				Item.X = X - 20;
				Item.Y = X / 3;
				Item.Image = Bubble;
				Frame.Items.push_back(Item);
				AddItem(Frame, EFrameItem::Image, Numbers.Below(Images));
			}
			Frame.FrontFrom = Frame.Items.size();
			for (int32 Item = 0; Item < 5; ++Item)
			{
				AddItem(Frame, EFrameItem::Image, Numbers.Below(Images));
			}
		}

		FFrameLight MakeLight(int32 Width, int32 Height, int32 Least, int32 Most)
		{
			FFrameLight Light;
			Light.Across = Width / FFrameLight::CellSize + 1;
			Light.Corners.resize(static_cast<std::size_t>(Light.Across * (Height / FFrameLight::CellSize + 1)));
			for (std::size_t Corner = 0; Corner < Light.Corners.size(); ++Corner)
			{
				Light.Corners[Corner] = static_cast<uint8>(Corner % 7 < 3 ? static_cast<int32>(FFrameLight::Full) : Numbers.Between(Least, Most));
			}
			return Light;
		}

		void AddItem(FFrame& Frame, EFrameItem ItemKind, int32 Image)
		{
			FFrameItem Item;
			Item.Kind = ItemKind;
			const bool bIsFirst = Frame.Items.empty();
			Item.Layer = static_cast<uint8>(bIsFirst ? 0 : Numbers.Below(3));
			Item.X = bIsFirst ? 0 : Numbers.Between(-20, 280);
			Item.Y = bIsFirst ? 0 : Numbers.Between(-20, 180);
			Item.Key = static_cast<uint16>(Numbers.Below(2) * (Frame.Items.size() + 1));
			switch (Numbers.Below(4))
			{
			case 0: Item.Ink = FInk::Clearing(0x7f); break;
			case 1: Item.Ink = {0x40, 0xc0, 0x8f, 0x20}; break;
			case 2: Item.Ink = {1, 0, 0x0f, 0x80}; break;
			default: break;
			}
			if (ItemKind == EFrameItem::Fill || ItemKind == EFrameItem::Glass || ItemKind == EFrameItem::Mirror)
			{
				Item.Source = {0, 0, Numbers.Between(4, 60), Numbers.Between(4, 30)};
				Item.Ink = ItemKind == EFrameItem::Fill ? FInk::Solid(static_cast<uint8>(Numbers.Below(256))) : Item.Ink;
			}
			else
			{
				Item.Image = Image;
				if (ItemKind == EFrameItem::Image && Numbers.Below(3) == 0)
				{
					const FImageSheet::FPlace& Place = Sheet.Place(Image);
					Item.Source = {2, 3, Place.Width - 4, Place.Height - 5};
					Item.Mask = Image;
				}
			}
			Frame.Items.push_back(Item);
		}

		FNumbers Numbers;
		EManyThings Kind;
		int32 Strip = 0;
		int32 Bubble = 0;
		int32 Ground = 0;
		int32 Backdrop = 0;
	};
}
