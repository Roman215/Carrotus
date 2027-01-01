#include "Presentation/FrameLayout.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace Carrotus
{
	namespace
	{
		constexpr uint8 WetHalf = 0x80;

		/** For places that begin anew after the last one, unless it is far from one to the other. */
		int32 OnItsWay(int32 Before, int32 Now, double Alpha)
		{
			const auto Way = static_cast<int32>(static_cast<uint32>(Now) - static_cast<uint32>(Before));
			return IsStepAway(Way, 0, 0x10000) ? static_cast<int32>(static_cast<uint32>(Before) + static_cast<uint32>(std::lround(Way * Alpha))) : Now;
		}

		int32 Between(int32 From, int32 To, double Alpha, int32 Scale, int32 Parts)
		{
			const double Now = (From + (static_cast<double>(To) - From) * Alpha) * Scale / Parts;
			return static_cast<int32>(Parts == 1 ? std::lround(Now) : std::floor(Now));
		}

		/** From the corners of one step's light to those of the next. A wide view has thousands: whole numbers are many times as fast. */
		void Blend(const std::vector<uint8>& From, const std::vector<uint8>& To, double Alpha, std::vector<uint8>& Shown)
		{
			const auto Share = static_cast<int32>(std::lround(Alpha * 0x10000));
			const uint8* const Then = From.data();
			const uint8* const Now = To.data();
			uint8* const Out = Shown.data();
			const std::size_t Count = Shown.size();
			for (std::size_t Corner = 0; Corner < Count; ++Corner)
			{
				Out[Corner] = static_cast<uint8>((Then[Corner] * 0x10000 + (Now[Corner] - Then[Corner]) * Share + 0x8000) >> 16);
			}
		}

		FBox Scaled(const FBox& Box, FPixelScale Scale)
		{
			return {Box.X * Scale.X, Box.Y * Scale.Y, Box.Width * Scale.X, Box.Height * Scale.Y};
		}

		/** Cuts a quad to a box, and what of the sheet it shows with it. */
		void Cut(FFrameQuad& Quad, const FBox& Box)
		{
			const FBox Left = Common(Quad.Box, Box);
			const int32 Across = Left.X - Quad.Box.X;
			const int32 Down = Left.Y - Quad.Box.Y;
			Quad.U += Across * Quad.StepU;
			Quad.V += Down;
			if (Quad.MaskU != FFrameQuad::NoMask)
			{
				Quad.MaskU += Across;
				Quad.MaskV += Down;
			}
			Quad.Box = Left;
		}

		FFrameQuad CutTo(FFrameQuad Quad, const FBox& Box)
		{
			Cut(Quad, Box);
			return Quad;
		}
	}

	FInk FFrameLayout::Through(const FInk& Glass, FInk Ink) const
	{
		constexpr uint8 Hues = 0x70;
		uint8 Keep = Glass.Keep;
		uint8 Set = Glass.Set;
		const auto Its = std::ranges::find_if(WholeSets, [&Ink](const FWholeSet& Each) { return Each.Dry == Ink.Colours || Each.Wet == Ink.Colours; });
		if (Its != WholeSets.end())
		{
			// Here the set tells what is otherwise told by the number: whether it is wet.
			const bool bStaysWet = (Keep & WetHalf) != 0 && Ink.Colours != Its->Dry;
			if ((Keep & Hues) == 0)
			{
				Ink.Colours = Its->InGlass;
				Keep &= WetHalf - 1;
				Set |= bStaysWet ? WetHalf : uint8{0};
			}
			else
			{
				Ink.Colours = (Set & WetHalf) != 0 || bStaysWet ? Its->Wet : Its->Dry;
				Set &= WetHalf - 1;
			}
		}
		Ink.Keep &= Keep;
		Ink.Set = static_cast<uint8>((Ink.Set & Keep) | Set);
		return Ink;
	}

	void FFrameLayout::CutLast(const FBox& Box, int32 WetFrom)
	{
		FFrameQuad& Quad = Quads.back();
		Cut(Quad, Box);
		if (Quad.Box.IsEmpty())
		{
			Quads.pop_back();
			return;
		}
		if (Quad.Box.Y + Quad.Box.Height <= WetFrom)
		{
			return;
		}
		const int32 DryRows = std::max(WetFrom - Quad.Box.Y, 0);
		FFrameQuad Wet = CutTo(Quad, {Quad.Box.X, Quad.Box.Y + DryRows, Quad.Box.Width, Quad.Box.Height - DryRows});
		Wet.Ink = Through({1, 0, 0xff, WetHalf}, Quad.Ink);
		if (DryRows == 0)
		{
			Quad = Wet;
			return;
		}
		Quad.Box.Height = DryRows;
		Quads.push_back(Wet);
	}

	void FFrameLayout::FindLayers(const FFrame& Latest, const FFrame* Previous, double Alpha, FPixelScale Scale)
	{
		Layers.clear();
		LitWindows.clear();
		const int32 Parts = Latest.PartsOfPixel;
		const FBox Whole = Scaled({0, 0, Latest.Width, Latest.Height}, Scale);
		const bool bHasMirror = std::any_of(
			Latest.Items.begin(), Latest.Items.end(), [](const FFrameItem& Item) { return Item.Kind == EFrameItem::Mirror; });
		for (std::size_t Index = 0; Index < Latest.Layers.size(); ++Index)
		{
			const FFrameLayer& Now = Latest.Layers[Index];
			FFrameLayer Before = Now;
			if (Previous != nullptr && Index < Previous->Layers.size())
			{
				const FFrameLayer& Layer = Previous->Layers[Index];
				if (Layer.Scale == Now.Scale && IsStepAway(Layer.X, Now.X, Parts) && IsStepAway(Layer.Y, Now.Y, Parts))
				{
					Before = Layer;
				}
			}
			FLayerNow Found;
			Found.Scale = Now.HasOwnScale() ? Now.Scale : Scale;
			Found.bIsLit = Now.bIsLit;
			Found.Corner = {Between(Before.X, Now.X, Alpha, Found.Scale.X, Parts), Between(Before.Y, Now.Y, Alpha, Found.Scale.Y, Parts)};
			Found.ExactX = Before.X + (static_cast<double>(Now.X) - Before.X) * Alpha;
			Found.ExactY = Before.Y + (static_cast<double>(Now.Y) - Before.Y) * Alpha;
			Found.Window = Now.HasOwnScale() ? Now.Window : Scaled(Now.Window, Scale);
			Found.Reach = Common(Found.Window, Whole);
			if (bHasMirror && Now.Window.Y == 0)
			{
				Found.Reach.Y -= RowsAboveMirror * Found.Scale.Y;
				Found.Reach.Height += RowsAboveMirror * Found.Scale.Y;
			}
			if (Now.WaterOf != FFrameLayer::None)
			{
				Found.WetFrom = Layers[static_cast<std::size_t>(Now.WaterOf)].WetFrom;
			}
			else if (Now.WetFrom != FFrameLayer::Dry)
			{
				const int32 WetBefore = Before.WetFrom != FFrameLayer::Dry && IsStepAway(Before.WetFrom, Now.WetFrom, Parts) ? Before.WetFrom : Now.WetFrom;
				Found.WetFrom = Found.Window.Y + Between(WetBefore, Now.WetFrom, Alpha, Found.Scale.Y, Parts) - Found.Corner.Y;
			}
			if (Now.bIsLit && std::ranges::find(LitWindows, Found.Window) == LitWindows.end())
			{
				LitWindows.push_back(Found.Window);
			}
			Layers.push_back(Found);
		}
	}

	void FFrameLayout::FindViews(const FFrame& Latest, const FFrame* Previous, double Alpha, FPixelScale Scale)
	{
		Views.resize(Latest.Views.size());
		for (std::size_t Index = 0; Index < Views.size(); ++Index)
		{
			const FFrameView& Now = Latest.Views[Index];
			FFrameView& Shown = Views[Index];
			Shown = Now;
			Shown.Window = Common(Scaled(Now.Window, Scale), Scaled({0, 0, Latest.Width, Latest.Height}, Scale));
			const FFrameView* const Then = Previous != nullptr && Index < Previous->Views.size() ? &Previous->Views[Index] : nullptr;
			if (Now.Water.bShown)
			{
				const int32 Parts = Latest.PartsOfPixel;
				const FPlaceNow& Corner = Layers[Now.Water.Layer].Corner;
				const bool bRises = Then != nullptr && Then->Water.bShown && IsStepAway(Then->Water.Surface, Now.Water.Surface, Parts);
				Shown.Water.Surface = Between(bRises ? Then->Water.Surface : Now.Water.Surface, Now.Water.Surface, Alpha, Scale.Y, Parts) - Corner.Y;
				Shown.Water.ViewX = Corner.X / Scale.X;
			}
			if (Then == nullptr)
			{
				continue;
			}
			Shown.Ground.U = OnItsWay(Then->Ground.U, Now.Ground.U, Alpha);
			Shown.Ground.V = OnItsWay(Then->Ground.V, Now.Ground.V, Alpha);
			Shown.Backdrop.StepU = OnItsWay(Then->Backdrop.StepU, Now.Backdrop.StepU, Alpha);
			Shown.Backdrop.StepV = OnItsWay(Then->Backdrop.StepV, Now.Backdrop.StepV, Alpha);
			if (Then->Light.Across == Now.Light.Across && Then->Light.Corners.size() == Now.Light.Corners.size())
			{
				Blend(Then->Light.Corners, Now.Light.Corners, Alpha, Shown.Light.Corners);
			}
		}
	}

	void FFrameLayout::FindPlaces(const FFrame& Latest, const FFrame* Previous, double Alpha)
	{
		const int32 Parts = Latest.PartsOfPixel;
		if (Previous != nullptr)
		{
			ThingsBefore.Fill(*Previous);
		}
		Places.clear();
		for (const FFrameItem& Item : Latest.Items)
		{
			const FFrameItem* const Then = Previous != nullptr ? ThingsBefore.Before(Item) : nullptr;
			const FPlaceNow From = Then != nullptr ? FPlaceNow{Then->X, Then->Y} : FPlaceNow{Item.X, Item.Y};
			const FLayerNow& Layer = Layers[Item.Layer];
			const FPixelScale Scale = Layer.Scale;
			if (Item.bFromCorner)
			{
				const double X = From.X + (static_cast<double>(Item.X) - From.X) * Alpha - Layer.ExactX;
				const double Y = From.Y + (static_cast<double>(Item.Y) - From.Y) * Alpha - Layer.ExactY;
				Places.push_back({Layer.Window.X + static_cast<int32>(X * Scale.X / Parts), Layer.Window.Y + static_cast<int32>(Y * Scale.Y / Parts)});
				continue;
			}
			Places.push_back({Layer.Window.X - Layer.Corner.X + Between(From.X, Item.X, Alpha, Scale.X, Parts),
				Layer.Window.Y - Layer.Corner.Y + Between(From.Y, Item.Y, Alpha, Scale.Y, Parts)});
		}
	}

	void FFrameLayout::AddGlass(const FFrameItem& Item, const FBox& Box, const FBox& Shown, const FImageSheet& Sheet, FPixelScale Scale)
	{
		const std::size_t Below = Shown.IsEmpty() ? 0 : Quads.size();
		for (std::size_t Index = 0; Index < Below; ++Index)
		{
			FFrameQuad Quad = CutTo(Quads[Index], Shown);
			if (Quad.Box.IsEmpty())
			{
				continue;
			}
			Quad.Ink = Through(Item.Ink, Quad.Ink);
			if (Item.Mask != FFrameItem::None)
			{
				const FImageSheet::FPlace& Mask = Sheet.Place(Item.Mask);
				Quad.MaskU = Mask.X * Scale.X + Quad.Box.X - Box.X;
				Quad.MaskV = Mask.Y * Scale.Y + Quad.Box.Y - Box.Y;
			}
			Quads.push_back(Quad);
		}
	}

	void FFrameLayout::AddMirror(const FFrameItem& Item, const FBox& Box, const FBox& Shown, FPixelScale Scale)
	{
		constexpr int32 RowsUp = 4;
		constexpr int32 PixelsPerCell = 4;
		const std::size_t Below = Quads.size();
		const auto AddShown = [&](FFrameQuad Quad) {
			Quad.Ink = Through(Item.Ink, Quad.Ink);
			Quads.push_back(Quad);
		};
		// The first row shows itself, so its pixels have changed by the time the next ones read them: four become the first of them.
		for (int32 X = Box.X; X < Box.X + Box.Width; X += PixelsPerCell * Scale.X)
		{
			const FBox First = Common({X, Box.Y, Scale.X, Scale.Y}, Shown);
			for (std::size_t Index = 0; Index < Below && !First.IsEmpty(); ++Index)
			{
				FFrameQuad Quad = CutTo(Quads[Index], First);
				if (!Quad.Box.IsEmpty())
				{
					Quad.Box = Common({X, Box.Y, PixelsPerCell * Scale.X, Scale.Y}, Shown);
					Quad.StepU = 0;
					AddShown(Quad);
				}
			}
		}
		for (int32 Row = 1; Row < Item.Source.Height; ++Row)
		{
			const FBox Line = Common({Box.X, Box.Y + Row * Scale.Y, Box.Width, Scale.Y}, Shown);
			const int32 Up = Row * RowsUp * Scale.Y;
			for (std::size_t Index = 0; Index < Below && !Line.IsEmpty(); ++Index)
			{
				FFrameQuad Quad = CutTo(Quads[Index], {Line.X, Line.Y - Up, Line.Width, Line.Height});
				if (Quad.Box.IsEmpty())
				{
					continue;
				}
				Quad.Box.Y += Up;
				AddShown(Quad);
			}
		}
	}

	void FFrameLayout::AddItem(const FFrameItem& Item, std::size_t Index, const FImageSheet& Sheet)
	{
		const FLayerNow& Layer = Layers[Item.Layer];
		const FPixelScale Scale = Layer.Scale;
		// Made where it stays: a frame has hundreds, and to copy each of them takes longer than all the rest.
		FFrameQuad& Quad = Quads.emplace_back();
		Quad.Scale = Scale;
		Quad.bIsLit = Layer.bIsLit;
		Quad.Ink = Item.Ink;
		FBox Source = Item.Source;
		if (Item.Image != FFrameItem::None)
		{
			const FImageSheet::FPlace& Place = Sheet.Place(Item.Image);
			if (Source.IsEmpty())
			{
				Source = {0, 0, Place.Width, Place.Height};
			}
			Quad.U = (Place.X + Source.X) * Scale.X;
			Quad.V = (Place.Y + Source.Y) * Scale.Y;
			if (Item.bMirrored)
			{
				Quad.U += Source.Width * Scale.X - 1;
				Quad.StepU = -1;
			}
			if (Item.Kind == EFrameItem::Bubble || Item.Kind == EFrameItem::Pane)
			{
				Source.Width /= 2;
				Quad.bBends = true;
				Quad.Ink.Below = Item.Kind == EFrameItem::Pane ? FInk::AllQuarters / 2 : 0;
				Quad.MaskU = Quad.U + Source.Width * Scale.X;
				Quad.MaskV = Quad.V;
			}
		}
		const FPlaceNow& Place = Places[Index];
		Quad.Box = {Place.X + Item.OffsetX * Scale.X, Place.Y + Item.OffsetY * Scale.Y, Source.Width * Scale.X, Source.Height * Scale.Y};
		FBox Shown = Item.Kind == EFrameItem::Mirror ? Common(Layer.Window, Layer.Reach) : Layer.Reach;
		if (Item.CutBy != FFrameItem::None)
		{
			const FPlaceNow& Other = Places[static_cast<std::size_t>(Item.CutBy)];
			const FBox Cut = Scaled(Item.Cut, Scale);
			Shown = Common(Shown, {Other.X + Cut.X, Other.Y + Cut.Y, Cut.Width, Cut.Height});
		}
		switch (Item.Kind)
		{
		case EFrameItem::Glass:
		case EFrameItem::Mirror:
		{
			// These show others again and are none themselves.
			const FBox Box = Quad.Box;
			Quads.pop_back();
			if (Item.Kind == EFrameItem::Glass)
			{
				AddGlass(Item, Box, Common(Box, Shown), Sheet, Scale);
			}
			else
			{
				AddMirror(Item, Box, Common(Box, Shown), Scale);
			}
			return;
		}
		case EFrameItem::Strip:
			Quad.Box.X = Layer.Window.X;
			Quad.Box.Width = Layer.Window.Width;
			Quad.StepU = 0;
			break;
		case EFrameItem::Fill:
			Quad.StepU = 0;
			break;
		case EFrameItem::Image:
		case EFrameItem::Bubble:
		case EFrameItem::Pane:
			break;
		}
		CutLast(Shown, Layer.WetFrom);
	}

	void FFrameLayout::LayOut(const FFrame& Latest, const FFrame* Previous, double Alpha, const FImageSheet& Sheet, FPixelScale Scale)
	{
		Quads.clear();
		WholeSets = Latest.WholeSets;
		FirstInFront = 0;
		FindLayers(Latest, Previous, Alpha, Scale);
		FindViews(Latest, Previous, Alpha, Scale);
		FindPlaces(Latest, Previous, Alpha);
		for (std::size_t Index = 0; Index < Latest.Items.size(); ++Index)
		{
			if (Index == Latest.FrontFrom)
			{
				FirstInFront = Quads.size();
			}
			AddItem(Latest.Items[Index], Index, Sheet);
		}
		if (Latest.FrontFrom >= Latest.Items.size())
		{
			FirstInFront = Quads.size();
		}
		if (std::any_of(Layers.begin(), Layers.end(), [](const FLayerNow& Layer) { return Layer.Reach.Y < 0; }))
		{
			CutAbove();
		}
	}

	FBox FFrameLayout::WindowAround(const FFrameQuad& Quad) const
	{
		const auto Around = std::ranges::find_if(Views, [&](const FFrameView& View) { return !Common(View.Window, Quad.Box).IsEmpty(); });
		return Around != Views.end() ? Around->Window : Quad.Box;
	}

	void FFrameLayout::CutAbove()
	{
		for (FFrameQuad& Quad : Quads)
		{
			if (Quad.Box.Y < 0)
			{
				Quad = CutTo(Quad, {Quad.Box.X, 0, Quad.Box.Width, std::max(Quad.Box.Y + Quad.Box.Height, 0)});
			}
		}
		const auto IsGone = [](const FFrameQuad& Quad) { return Quad.Box.IsEmpty(); };
		FirstInFront -= static_cast<std::size_t>(std::count_if(Quads.begin(), Quads.begin() + static_cast<std::ptrdiff_t>(FirstInFront), IsGone));
		std::erase_if(Quads, IsGone);
	}
}
