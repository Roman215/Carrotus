#include "Jazz1/Picture/ViewPicture.h"

#include "Jazz1/Picture/ObjectPictures.h"
#include "Jazz1/Picture/Passages.h"
#include "Jazz1/Picture/PlayText.h"

#include <algorithm>
#include <utility>

namespace Carrotus::Jazz1
{
	namespace
	{
		/** A line of a sky of many colours whose colour stands for all of them. */
		constexpr int32 SkyAcrossMiddle = SkyNumberCount * LinesPerSkyNumber / 2;
	}

	FViewPicture::FViewPicture(const FPlayWorld& InWorld, const FPlayArt& Art, const FPlayImages& InImages, std::shared_ptr<const FHiddenGround> Hidden)
		: World(InWorld), ColoursOfPlayers(Art.Blocks.Colours), Images(InImages), Looks(&InImages.Level), ColoursOfBrought(InWorld.Level), Level(Art.Blocks, std::move(Hidden))
	{
		Colours.SetLevel(World.Level, Art.Blocks);
		for (std::size_t Set = 0; Set < SkyColours.size(); ++Set)
		{
			SkyColours[Set].SetSky(Art.Blocks, static_cast<int32>(Set));
		}
	}

	void FViewPicture::SetPlayers(const FPlayState& State, const FGuests& NewGuests, const FHeroes& NewHeroes)
	{
		Guests = NewGuests;
		Heroes = NewHeroes;
		ColoursOfPlayers.Set(World.Level, State, Guests, Heroes);
	}

	void FViewPicture::SetHud(const FPlayState& State, IPlayHud* NewHud)
	{
		bIsOutdated = bIsOutdated || NewHud != OtherHud;
		OtherHud = NewHud;
		if (NewHud == nullptr)
		{
			return;
		}
		ColoursOfHud.SetOthers(NewHud->Colours());
		ColoursOfHud.Begin(World.Level, State, {}, {});
		ColoursOfHud.EndFade();
		NewHud->Begin();
		NewHud->Step(PanelPicture.Content(State));
	}

	void FViewPicture::SetGuide(const FPlayState& State, const FGuide* NewGuide, const FGuideWishes& NewWishes)
	{
		bIsOutdated = bIsOutdated || NewWishes != Wishes;
		Wishes = NewWishes;
		if (NewGuide == Guide)
		{
			return;
		}
		bIsOutdated = true;
		Guide = NewGuide;
		GuidesColours.SetOthers(FGuide::Colours());
		GuidesColours.Begin(World.Level, State, {}, {});
		GuidesColours.EndFade();
	}

	void FViewPicture::ShowColours(FFrame& Frame)
	{
		const auto AnyGuest = std::ranges::find_if(Guests, [](const IGuest* Guest) { return Guest != nullptr; });
		const bool bHasGuests = AnyGuest != Guests.end();
		const FColourSet Own = Colours.Shown();
		const bool bManySkies = SeesMoreSky(World);
		Frame.Colours.assign(bManySkies ? FirstSkyColours : OtherHud != nullptr ? IPlayHud::OwnColours + 1 : bHasGuests ? IGuest::OwnColours + 1 : 1, Own);
		if (OtherHud != nullptr)
		{
			Frame.Colours[IPlayHud::OwnColours] = ColoursOfHud.Shown();
		}
		if (bManySkies)
		{
			for (const FPlayColours& Sky : SkyColours)
			{
				Frame.Colours.push_back(Sky.Shown());
			}
		}
		if (bHasGuests && bHasIce)
		{
			Frame.Colours.resize(ColoursInIce, Own);
			Frame.Colours.push_back((*AnyGuest)->InIce(Own));
		}
		if (Passages != nullptr)
		{
			Frame.Colours.resize(ColoursOfPassages, Own);
			// Where there is no sky behind a level's walls, there is the dark.
			Frame.Colours.push_back(FPassages::Pale(Own, World.Level.Background == ManySkies ? Own[SkyNumber(SkyAcrossMiddle)] : FColour{}));
		}
		if (Guide != nullptr)
		{
			Frame.Colours.resize(ColoursOfGuide, Own);
			Frame.Colours.push_back(GuidesColours.Shown());
		}
		Frame.WholeSets.clear();
		ColoursOfBrought.ShowIn(Frame, bHasGuests && bHasIce ? *AnyGuest : nullptr);
		ColoursOfPlayers.ShowIn(World.Level, Frame);
		Annex.ShowIn(Frame);
	}

	template <typename TDo>
	void FViewPicture::ForEachOther(TDo Do)
	{
		ColoursOfPlayers.ForEach(Do);
		Do(ColoursOfHud);
		Do(GuidesColours);
		ColoursOfBrought.ForEach(Do);
		Annex.ForEach(Do);
		for (FPlayColours& Sky : SkyColours)
		{
			Do(Sky);
		}
	}

	void FViewPicture::Begin(const FPlayState& State, std::optional<FColour> From)
	{
		FPlayOutput Output;
		Output.bViewPut = true;
		const FPictureContext C = ContextOf(State, Output);
		const FColourView View = C.ColourView();
		Colours.Begin(World.Level, State, From, View);
		ForEachOther([&](FPlayColours& Other) { Other.Begin(World.Level, State, From, View); });
		GuidedTo.Tile = FGuidedTo::Nowhere;
		GuidedTo.Angles.clear();
		PanelPicture.Begin(State);
		if (OtherHud != nullptr)
		{
			OtherHud->Begin();
			// Who goes on in the middle of a level has been greeted before.
			if (State.Step == 0)
			{
				OtherHud->Greet();
			}
		}
		bAwaitsLife = false;
		Level.Begin(C);
		Water.Step(C);
		bHasPrevious = false;
	}

	void FViewPicture::SetFit(const FPlayFit& NewFit, FPixelScale NewHudScale)
	{
		bIsOutdated = bIsOutdated || !(NewFit == FittedTo) || NewHudScale != HudScale;
		FittedTo = NewFit;
		HudScale = NewHudScale;
	}

	void FViewPicture::SetPassages(const FPassages* NewPassages)
	{
		bIsOutdated = bIsOutdated || NewPassages != Passages;
		Passages = NewPassages;
	}

	void FViewPicture::AddLayers(const FPictureContext& C) const
	{
		const int32 WetFrom = C.World.Level.HasWater() ? C.State.WaterY + 1 : FFrameLayer::Dry;
		const FBox View{0, 0, C.World.ViewWidth, C.RowsInSight()};
		const FHudPlace Hud = PlaceHud(C.Fit, C.World, C.bHasPanel);
		std::vector<FFrameLayer>& Layers = C.Frame.Layers;
		Layers.resize(PlayLayer::Panel + 1);
		Layers[PlayLayer::InLevel] = {.X = C.ViewLeft(), .Y = C.ViewTop(), .Window = View, .WetFrom = WetFrom, .bIsLit = true};
		Layers[PlayLayer::BehindLevel] = Layers[PlayLayer::InLevel];
		Layers[PlayLayer::BehindLevel].bIsLit = false;
		Layers[PlayLayer::InSky] = {.Window = View, .WaterOf = PlayLayer::InLevel};
		Layers[PlayLayer::OnScreen] = {.Window = Hud.Screen, .Scale = Hud.Scale, .WaterOf = PlayLayer::InLevel};
		Layers[PlayLayer::OverWater] = {.Window = Hud.Screen, .Scale = Hud.Scale};
		Layers[PlayLayer::Panel] = C.bHasPanel ? FFrameLayer{.Window = Hud.Panel, .Scale = Hud.Scale} : FFrameLayer{.Window = C.Fit.Seen, .Scale = HudScale};
	}

	void FViewPicture::StepLastFade(const FPlayState& State)
	{
		Colours.StepLastFade(State.Fade);
		ForEachOther([&](FPlayColours& Other) { Other.StepLastFade(State.Fade); });
		ShowColours(Frames[Newest]);
	}

	void FViewPicture::Step(const FPlayState& State, const FPlayOutput& Output)
	{
		bHasPrevious = bHasPrevious || !Frames[Newest].Items.empty();
		Newest = 1 - Newest;
		const FPictureContext C = ContextOf(State, Output);
		const FColourView View = C.ColourView();
		Colours.Step(World.Level, State, Output, View);
		ForEachOther([&](FPlayColours& Other) { Other.Step(World.Level, State, Output, View); });
		PanelPicture.Step(State, Output);
		const bool bIsBack = std::exchange(bAwaitsLife, State.Player.RespawnWait != 0) && !bAwaitsLife;
		if (OtherHud != nullptr)
		{
			if (bIsBack && !State.Player.bOut)
			{
				OtherHud->Greet();
			}
			OtherHud->Step(PanelPicture.Content(State));
		}
		Level.Step(C);
		Water.Step(C);
		Draw(C);
	}

	void FViewPicture::DrawAgain(const FPlayState& State, const FPlayOutput& Output)
	{
		const FPictureContext C = ContextOf(State, Output);
		for (FPlayColours& Sky : SkyColours)
		{
			Sky.FollowSky(C.ColourView());
		}
		Draw(C);
	}

	FPictureContext FViewPicture::ContextOf(const FPlayState& State, const FPlayOutput& Output)
	{
		return {World, Images, *Looks, State, Output, Frames[Newest], FittedTo, Guests, ColoursOfPlayers.OfGuests(), Heroes, ColoursOfPlayers.OfHeroes(), OtherHud == nullptr, Passages, &Annex};
	}

	void FViewPicture::DrawHud(const FPictureContext& C) const
	{
		const FBox& Window = C.Frame.Layers[PlayLayer::Panel].Window;
		const std::size_t First = C.Frame.Items.size();
		OtherHud->Show(Window.Width / HudScale.X, Window.Height / HudScale.Y, C.Frame.Items);
		for (FFrameItem& Item : std::span(C.Frame.Items).subspan(First))
		{
			Item.Layer = PlayLayer::Panel;
			Item.Ink.Colours = C.SetOf(Item.Ink.Colours);
		}
	}

	void FViewPicture::DrawPanel(const FPictureContext& C) const
	{
		PanelPicture.Draw(World.Number + 1, C.State, Images.Panel, PlayLayer::Panel, C.Frame);
		const auto Player = static_cast<std::size_t>(C.State.Turn);
		const std::size_t First = C.Frame.Items.size();
		if (const FHeroImages* const Hero = Heroes[Player]; Hero != nullptr && Hero->OnPanel != FFrameItem::None)
		{
			FFrameItem& Item = C.Frame.Items.emplace_back();
			Item.Image = Hero->OnPanel;
			Item.Source = {0, 0, FHeroLook::FaceWidth, FHeroLook::FaceHeight};
			Item.Ink.Colours = C.SetOf(IGuest::HeroColours);
		}
		if (const IGuest* const Guest = Guests[Player]; Guest != nullptr)
		{
			Guest->ShowFace(C.Frame.Items);
		}
		for (FFrameItem& Item : std::span(C.Frame.Items).subspan(First))
		{
			Item.Layer = PlayLayer::Panel;
			Item.X += FPanelPicture::Face.X;
			Item.Y += FPanelPicture::Face.Y;
		}
	}

	void FViewPicture::Draw(const FPictureContext& C)
	{
		const FPlayState& State = C.State;
		FFrame& Frame = C.Frame;
		Frame.Clear();
		Frame.Width = World.ViewWidth;
		Frame.Height = FittedTo.Level.Height;
		bIsOutdated = false;
		bHasIce = std::ranges::any_of(C.Pictures(), &FPicture::bFrozen);
		Annex.Clear();
		ShowColours(Frame);
		AddLayers(C);
		const FFrame* const Before = Previous();
		if (Before != nullptr)
		{
			ThingsBefore.Fill(*Before);
		}
		else
		{
			ThingsBefore.Clear();
		}
		Level.AddLevel(C, Before);
		Level.AddMoons(C, Before);
		Level.AddKeptBlocks(C);
		if (World.Level.HasWater())
		{
			Water.AddLine(C);
		}
		AddObjects(C, Level, Water, Before, ThingsBefore);
		if (Guide != nullptr)
		{
			Guide->Show(C, Wishes, GuidedTo);
		}
		AddBossBar(C, Water);
		const EEndPhase Phase = State.End.Phase;
		if (C.Output.bMessageStepped)
		{
			AddMessage(C, Water);
		}
		else if (Phase == EEndPhase::Counting)
		{
			AddCountingSums(C, Water);
		}
		if (World.Level.HasWater())
		{
			Water.AddFirstRows(C);
		}
		if (Phase > EEndPhase::Approach)
		{
			AddLevelEnd(C);
		}
		OtherHud != nullptr ? DrawHud(C) : DrawPanel(C);
	}
}
