#include "Jazz2/Picture/PlayPicture.h"

#include "Jazz2/Picture/Compass.h"
#include "Jazz2/Picture/FrontWalls.h"
#include "Jazz2/Picture/HiddenTiles.h"
#include "Jazz2/Picture/LightGrid.h"
#include "Jazz2/Picture/PlayCover.h"
#include "Jazz2/Picture/ScreenPictures.h"
#include "Jazz2/Picture/ShieldPictures.h"
#include "Jazz2/Picture/SkyPicture.h"
#include "Jazz2/Picture/ViewContext.h"

namespace Carrotus::Jazz2
{
	FPlayPicture::FPlayPicture(const FPlayWorld& InWorld, FPlayArt InArt, IPlayPanel* InPanel)
		: World(InWorld)
		, Art(std::move(InArt))
		, Panel(InPanel)
		, Images(std::make_unique<FPlayImages>(InWorld, InPanel))
		, Colours(std::make_unique<FPictureColours>(InWorld.Tileset.Colours, InWorld.Tables.Gems, InWorld.FirstJazz, InWorld.Looks, InWorld.Level.Lent))
		, Sky(std::make_unique<FSkyPicture>())
		, Shields(std::make_unique<FShieldPictures>(std::move(Art.Fire)))
		, Lights(static_cast<std::size_t>(InWorld.PlayerCount))
	{
		for (FFrame& Frame : Frames)
		{
			Frame.PartsOfPixel = 0x10000;
		}
	}

	FPlayPicture::~FPlayPicture() = default;

	const FImageSheet& FPlayPicture::Sheet() const
	{
		return Images->Sheet();
	}

	int32 FPlayPicture::RowsOfLevel() const
	{
		return World.ViewHeight * World.Views().Down;
	}

	void FPlayPicture::SeeThroughPassages(bool bOn)
	{
		bSeesThrough = bOn;
		FindFrontWalls();
	}

	void FPlayPicture::ShowWhatIsLeft(const FGuideWishes& Wishes)
	{
		if (Wishes.HasAny() != (Compass != nullptr))
		{
			Compass = Wishes.HasAny() ? std::make_unique<FCompass>(World) : nullptr;
		}
		if (Compass != nullptr)
		{
			Compass->SetWishes(Wishes);
		}
		FindFrontWalls();
	}

	void FPlayPicture::FindFrontWalls()
	{
		if (const bool bWanted = bSeesThrough || Compass != nullptr; bWanted != (FrontWalls != nullptr))
		{
			FrontWalls = bWanted ? std::make_unique<FFrontWalls>(World) : nullptr;
		}
	}

	void FPlayPicture::BeginLight(const std::array<int32, 2>& OfPlayers)
	{
		for (std::size_t View = 0; View < Lights.size(); ++View)
		{
			Lights[View].BeginWith(OfPlayers[Lights.size() > OfPlayers.size() ? 0 : View]);
		}
	}

	void FPlayPicture::DrawLevel(const FViewContext& C)
	{
		const std::size_t FirstOfView = C.Frame.Items.size();
		for (int32 Index = LayerCount - 1; Index >= 0; --Index)
		{
			const FLayer& Layer = World.Level.Layers[static_cast<std::size_t>(Index)];
			if (Layer.bHasTiles && (Layer.Flags & FLayer::Textured) != 0)
			{
				Sky->Draw(C, Layer, FirstOfView);
			}
			else
			{
				AddTiles(C, Index);
			}
			AddThings(C, Index);
			if (Index == PlayLayer)
			{
				AddParticles(C);
			}
		}
		AddWater(C);
		if (bAmbientLight)
		{
			Lights[static_cast<std::size_t>(C.Index)].Step(C);
		}
	}

	void FPlayPicture::DrawPanel(const FPlayState& State, bool bGreets, FFrame& Frame)
	{
		std::size_t First = Frame.Items.size();
		const auto PutIn = [&](const FBox& Window)
		{
			for (FFrameItem& Item : std::span(Frame.Items).subspan(First))
			{
				Item.Layer = static_cast<uint8>(Frame.Layers.size());
				Item.X *= Frame.PartsOfPixel;
				Item.Y *= Frame.PartsOfPixel;
			}
			Frame.Layers.push_back({.Window = Window, .Scale = PanelFit.Scale});
			First = Frame.Items.size();
		};
		const uint8 PanelColours = Colours->FindOther(Panel->Colours());
		Panel->GoTo(World, State, Place);
		Panel->Show(PanelColours, World.Wears.front() != 0 ? Colours->Find(EColours::Look, 0, World.Wears.front()) : uint8{0}, Frame.Items);
		PutIn(PanelFit.Window);
		if (bGreets)
		{
			Panel->Greet(PanelColours, Frame.Items);
		}
		if (Frame.Items.size() > First)
		{
			PutIn(PanelFit.Above);
		}
	}

	void FPlayPicture::DrawWhite(FFrame& Frame)
	{
		FColourSet White;
		White.fill({0xff, 0xff, 0xff});
		FInk Ink = FInk::Solid(0);
		Ink.Colours = Colours->FindOther(White);
		// A quarter of white over another, and one less of them each time.
		Ink.Own = 1;
		Ink.Below = FInk::AllQuarters - 1;
		Frame.Layers.push_back({0, 0, {0, 0, Frame.Width, Frame.Height}, FFrameLayer::Dry});
		for (int32 Quarter = 0; Quarter * StepsOfWhite < WhiteSteps; ++Quarter)
		{
			FFrameItem& Item = Frame.Items.emplace_back();
			Item.Kind = EFrameItem::Fill;
			Item.Layer = static_cast<uint8>(Frame.Layers.size() - 1);
			Item.Ink = Ink;
			Item.Source = {0, 0, Frame.Width, Frame.Height};
		}
		--WhiteSteps;
	}

	void FPlayPicture::Step(const FPlayState& State, const FPlayOutput& Output, const IPlayCover* Cover)
	{
		bHasPrevious = bHasPrevious || !Frames[Newest].Items.empty();
		Newest = 1 - Newest;
		FFrame& Frame = Frames[Newest];
		Images->BeginStep();
		const bool bSeesMore = World.ViewWidth > FPlayWorld::UsualWidth || World.ViewHeight + World.ViewBelow > FPlayWorld::UsualHeight;
		if (bSeesMore && Hidden == nullptr)
		{
			Hidden = std::make_unique<FHiddenTiles>(World);
		}
		FRandomNumbers Luck = State.Random;
		const FViewGrid Views = World.Views();
		Frame.Clear();
		Frame.Width = World.ViewWidth * Views.Across;
		const bool bHasPanel = Panel != nullptr && PanelFit.Rows > 0 && !bIsRecorded;
		const int32 LevelHeight = RowsOfLevel();
		Frame.Height = LevelHeight + (bHasPanel ? PanelFit.Rows : 0);
		const auto ContextOf = [&](int32 Index, const FBox& Window)
		{
			return FViewContext{{World.Bank, *Images, *Colours, Frame, Window, Index * ViewLayer::Count}, World, State, Output, *Shields, bSeesMore ? Hidden.get() : nullptr, bSeesThrough ? FrontWalls.get() : nullptr, Art, Previous(), Index, Luck,
				Cover != nullptr && Cover->BringsDusk(), Cover != nullptr, bHasPanel, bHasPanel ? PanelFit.FaceColumn : 0, SignsFit};
		};
		const auto WindowOf = [&](int32 Index)
		{
			return FBox{Index % Views.Across * World.ViewWidth, Index / Views.Across * World.ViewHeight, World.ViewWidth, World.ViewHeight};
		};
		for (int32 Index = 0; Index < World.PlayerCount; ++Index)
		{
			const FViewContext C = ContextOf(Index, WindowOf(Index));
			Frame.Views.push_back({C.Seen(), {}, {}, {}});
			AddLayers(C);
			if (ShowsLevel(C))
			{
				DrawLevel(C);
			}
		}
		const auto ShowTheWay = [&]
		{
			if (Compass == nullptr)
			{
				return;
			}
			Compass->Look(State);
			for (int32 Index = 0; Index < World.PlayerCount; ++Index)
			{
				if (const FViewContext C = ContextOf(Index, WindowOf(Index)); ShowsLevel(C))
				{
					Compass->AddHidden(C, *FrontWalls);
					Compass->AddArrows(C);
				}
			}
		};
		// The dusk behind a question falls on arrows too, but neither a level's dark nor its water does.
		const bool bIsDusk = Cover != nullptr && Cover->BringsDusk();
		if (bIsDusk)
		{
			ShowTheWay();
		}
		Frame.FrontFrom = Frame.Items.size();
		if (!bIsDusk)
		{
			ShowTheWay();
		}
		for (int32 Index = 0; Index < World.PlayerCount; ++Index)
		{
			const FViewContext C = ContextOf(Index, WindowOf(Index)).OnScreen();
			if (ShowsLevel(C))
			{
				bIsRecorded ? AddNameOfRecorded(C) : AddPanel(C);
			}
			AddEnds(C);
		}
		if (bHasPanel)
		{
			DrawPanel(State, Cover == nullptr, Frame);
		}
		if (World.PlayerCount > 1 || Cover != nullptr)
		{
			const FViewContext Whole = ContextOf(0, {0, 0, Frame.Width, LevelHeight});
			FViewContext C = Whole.OnScreen();
			C.FirstLayer = static_cast<int32>(Frame.Layers.size()) - ViewLayer::Screen;
			Frame.Layers.push_back(Whole.ScreenLayer());
			if (World.PlayerCount > 1)
			{
				AddBars(C);
			}
			if (Cover != nullptr)
			{
				Cover->Draw(C);
			}
		}
		if (WhiteSteps > 0)
		{
			DrawWhite(Frame);
		}
		Frame.Colours = Colours->All();
	}
}
