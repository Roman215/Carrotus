#include "Jazz1/Picture/PlayPicture.h"

#include "Jazz1/Picture/GuestSigns.h"

#include <algorithm>
#include <utility>

namespace Carrotus::Jazz1
{
	namespace
	{
		/** Does something for each player, in whose turn state and output are theirs. */
		template <typename TDo>
		void ForEachTurn(FPlayState& State, FPlayOutput& Output, std::size_t Count, TDo Do)
		{
			for (std::size_t Index = 0; Index < Count; ++Index)
			{
				State.GiveTurn(static_cast<int32>(Index));
				Output.GiveTurn(static_cast<int32>(Index));
				Do(Index);
			}
			State.GiveTurn(0);
			Output.GiveTurn(0);
		}

		std::vector<FPanelInk> InksOf(const FPlayArt& Art)
		{
			std::vector<FPanelInk> Inks;
			for (std::size_t Number = 0; Number < Art.Blocks.Colours.size(); ++Number)
			{
				if (std::ranges::find(Art.Panel.Weapons, static_cast<uint8>(Number)) != Art.Panel.Weapons.end())
				{
					Inks.push_back({static_cast<uint8>(Number), Art.Blocks.Colours[Number]});
				}
			}
			return Inks;
		}

		template <typename TDo>
		void InTurn(FPlayState& State, int32 Player, TDo Do)
		{
			State.GiveTurn(Player);
			Do();
			State.GiveTurn(0);
		}
	}

	FPlayPicture::FPlayPicture(const FPlayWorld& InWorld, const FPlayArt& Art, int32 PlayerCount)
		: World(InWorld), LevelColours(Art.Blocks.Colours), Images(MakePlayImages(InWorld, Art)), Passages(InWorld.Level, Art.Blocks, Images.Sheet), Guide(Images.Sheet), PanelInks(InksOf(Art))
	{
		const auto Hidden = std::make_shared<const FHiddenGround>(World.Level, Art.Blocks);
		for (int32 Index = 0; Index < PlayerCount; ++Index)
		{
			Views.push_back(std::make_unique<FViewPicture>(World, Art, Images, Hidden));
		}
	}

	template <typename TPut>
	void FPlayPicture::PutOnSheet(TPut Put)
	{
		constexpr int32 RowsOfStep = 512;
		Images.Sheet.ClearAside();
		Put();
		if (Annex != nullptr)
		{
			Images.Sheet.SetAside(RowsOfStep);
			bMovedRoom = true;
		}
	}

	void FPlayPicture::SetAnnex(FPlayState& State, IAnnex* NewAnnex)
	{
		if (std::exchange(Annex, NewAnnex) != NewAnnex && NewAnnex != nullptr)
		{
			PutOnSheet([&] { NewAnnex->PutOn(Images.Sheet); });
		}
		for (std::size_t Index = 0; Index < Views.size(); ++Index)
		{
			InTurn(State, static_cast<int32>(Index), [&] { Views[Index]->SetAnnex(State, NewAnnex, Images.Sheet); });
		}
	}

	void FPlayPicture::SetGuest(FPlayState& State, IGuest* NewGuest, int32 Player)
	{
		const auto Place = static_cast<std::size_t>(Player);
		Guests[Place] = NewGuest;
		if (NewGuest != nullptr && NewGuest != OnSheet[Place])
		{
			PutOnSheet(
				[&]
				{
					NewGuest->PutOn(Images.Sheet);
					LooksWith[Place] = ShowGuestOnSigns(World, *NewGuest, Images);
					if (Images.Panel.Weapons.size() <= FirstLentWeapon)
					{
						Images.Panel.AddWeapons(Images.Sheet, NewGuest->PaintWindows(PanelInks));
					}
				});
			OnSheet[Place] = NewGuest;
		}
		ShowPlayers(State);
	}

	void FPlayPicture::SetHero(FPlayState& State, const FHeroLook* Look, int32 Player)
	{
		std::optional<FHeroImages>& Hero = Heroes[static_cast<std::size_t>(Player)];
		if (Look == nullptr)
		{
			Hero.reset();
		}
		else if (!Hero || Hero->Look != Look)
		{
			const auto Same = std::ranges::find_if(Heroes, [Look](const std::optional<FHeroImages>& Other) { return Other && Other->Look == Look; });
			PutOnSheet([&] { Hero = Same != Heroes.end() ? **Same : AddHero(World, *Look, LevelColours, Images); });
		}
		ShowPlayers(State);
	}

	void FPlayPicture::ShowPlayers(FPlayState& State)
	{
		FHeroes Seen{};
		std::ranges::transform(Heroes, Seen.begin(), [](const std::optional<FHeroImages>& Hero) { return Hero ? &*Hero : nullptr; });
		for (std::size_t Index = 0; Index < Views.size(); ++Index)
		{
			Views[Index]->SetLooks(Seen[Index] != nullptr ? Seen[Index]->InLevel : Guests[Index] != nullptr ? LooksWith[Index] : Images.Level);
			InTurn(State, static_cast<int32>(Index), [&] { Views[Index]->SetPlayers(State, Guests, Seen); });
		}
	}

	void FPlayPicture::SetHud(FPlayState& State, IPlayHud* NewHud, int32 Player)
	{
		const auto Place = static_cast<std::size_t>(Player);
		if (NewHud != nullptr && NewHud != HudsOnSheet[Place])
		{
			PutOnSheet([&] { NewHud->PutOn(Images.Sheet); });
			HudsOnSheet[Place] = NewHud;
		}
		InTurn(State, Player, [&] { Views[Place]->SetHud(State, NewHud); });
	}

	void FPlayPicture::SetFit(const FPartyFit& NewFit, FPixelScale NewHudScale, FPixelScale NewCoverScale)
	{
		FittedTo = NewFit;
		CoverScale = NewCoverScale;
		for (const std::unique_ptr<FViewPicture>& View : Views)
		{
			View->SetFit(NewFit.View, NewHudScale);
		}
	}

	void FPlayPicture::SeeThroughPassages(bool bSeen)
	{
		for (const std::unique_ptr<FViewPicture>& View : Views)
		{
			View->SetPassages(bSeen ? &Passages : nullptr);
		}
	}

	void FPlayPicture::ShowWhatIsLeft(FPlayState& State, const FGuideWishes& Wishes)
	{
		for (std::size_t Index = 0; Index < Views.size(); ++Index)
		{
			InTurn(State, static_cast<int32>(Index), [&] { Views[Index]->SetGuide(State, Wishes.HasAny() ? &Guide : nullptr, Wishes); });
		}
	}

	bool FPlayPicture::IsOutdated() const
	{
		return bMovedRoom || std::ranges::any_of(Views, [](const std::unique_ptr<FViewPicture>& View) { return View->IsOutdated(); });
	}

	void FPlayPicture::Begin(FPlayState& State, std::optional<FColour> From)
	{
		for (std::size_t Index = 0; Index < Views.size(); ++Index)
		{
			InTurn(State, static_cast<int32>(Index), [&] { Views[Index]->Begin(State, From); });
		}
		bHasPrevious = false;
	}

	void FPlayPicture::Step(FPlayState& State, FPlayOutput& Output)
	{
		BeginDrawing();
		ForEachTurn(State, Output, Views.size(), [&](std::size_t Index) { Views[Index]->Step(State, Output); });
		if (IsShared())
		{
			bHasPrevious = bHasPrevious || !Together[Newest].Items.empty();
			Newest = 1 - Newest;
			Join();
		}
	}

	void FPlayPicture::BeginDrawing()
	{
		bMovedRoom = false;
		if (Annex != nullptr)
		{
			Images.Sheet.ClearAside();
		}
	}

	void FPlayPicture::DrawAgain(FPlayState& State, FPlayOutput& Output)
	{
		BeginDrawing();
		ForEachTurn(State, Output, Views.size(), [&](std::size_t Index) { Views[Index]->DrawAgain(State, Output); });
		if (IsShared())
		{
			Join();
		}
	}

	void FPlayPicture::StepLastFade(FPlayState& State)
	{
		for (std::size_t Index = 0; Index < Views.size(); ++Index)
		{
			InTurn(State, static_cast<int32>(Index), [&] { Views[Index]->StepLastFade(State); });
		}
		if (IsShared())
		{
			Join();
		}
		Covered.Colours = Shown().Colours;
	}

	const FFrame* FPlayPicture::Previous() const
	{
		if (!IsShared())
		{
			return Views.front()->Previous();
		}
		const bool bAreAlike = Together[0].Width == Together[1].Width && Together[0].Height == Together[1].Height;
		return bHasPrevious && bAreAlike ? &Together[1 - Newest] : nullptr;
	}

	void FPlayPicture::Join()
	{
		FFrame& All = Together[Newest];
		All.Clear();
		All.Colours.clear();
		All.WholeSets.clear();
		All.Width = FittedTo.Canvas.Width;
		All.Height = FittedTo.Canvas.Height;
		for (std::size_t Index = 0; Index < Views.size(); ++Index)
		{
			const FFrame& One = Views[Index]->Latest();
			const FBox Place = FittedTo.WindowOf(static_cast<int32>(Index));
			const auto FirstLayer = static_cast<int32>(All.Layers.size());
			const auto FirstItem = static_cast<int32>(All.Items.size());
			const auto FirstColours = static_cast<int32>(All.Colours.size());
			for (FFrameLayer Layer : One.Layers)
			{
				const FPixelScale Pixel = Layer.HasOwnScale() ? FittedTo.Canvas.Scale : FPixelScale{};
				Layer.Window.X += Place.X * Pixel.X;
				Layer.Window.Y += Place.Y * Pixel.Y;
				Layer.WaterOf += Layer.WaterOf != FFrameLayer::None ? FirstLayer : 0;
				All.Layers.push_back(Layer);
			}
			for (FFrameItem Item : One.Items)
			{
				Item.Layer = static_cast<uint8>(Item.Layer + FirstLayer);
				Item.CutBy += Item.CutBy != FFrameItem::None ? FirstItem : 0;
				Item.Ink.Colours = static_cast<uint8>(Item.Ink.Colours + FirstColours);
				All.Items.push_back(Item);
			}
			All.Colours.insert(All.Colours.end(), One.Colours.begin(), One.Colours.end());
			for (const FWholeSet& Each : One.WholeSets)
			{
				All.WholeSets.push_back({static_cast<uint8>(Each.Dry + FirstColours), static_cast<uint8>(Each.Wet + FirstColours), static_cast<uint8>(Each.InGlass + FirstColours)});
			}
		}
		AddBars(All);
	}

	void FPlayPicture::AddBars(FFrame& All) const
	{
		constexpr int32 Thickness = 2;
		const FViewGrid& Grid = FittedTo.Grid;
		const auto Colours = static_cast<uint8>(All.Colours.size());
		All.Colours.push_back(FColourSet{});
		const auto Fill = [&](const FBox& Box)
		{
			FFrameItem& Item = All.Items.emplace_back();
			Item.Kind = EFrameItem::Fill;
			Item.Layer = static_cast<uint8>(All.Layers.size());
			Item.Ink = FInk::Solid(0);
			Item.Ink.Colours = Colours;
			Item.X = Box.X;
			Item.Y = Box.Y;
			Item.Source = {0, 0, Box.Width, Box.Height};
		};
		for (int32 Across = 1; Across < Grid.Across; ++Across)
		{
			Fill({All.Width / Grid.Across * Across - Thickness / 2, 0, Thickness, All.Height});
		}
		for (int32 Down = 1; Down < Grid.Down; ++Down)
		{
			Fill({0, All.Height / Grid.Down * Down - Thickness / 2, All.Width, Thickness});
		}
		All.Layers.push_back({.Window = {0, 0, All.Width, All.Height}});
	}

	FHudPlace FPlayPicture::PlaceOfCover() const
	{
		if (!IsShared())
		{
			return PlaceHud(FittedTo.View, World, Views.front()->HasPanel());
		}
		const FScreenFit& Canvas = FittedTo.Canvas;
		const FBox Whole{0, 0, Canvas.Width * Canvas.Scale.X, Canvas.Height * Canvas.Scale.Y};
		const int32 Width = PictureWidth * CoverScale.X;
		return {CoverScale, Whole, {(Whole.Width - Width) / 2, 0, Width, Whole.Height}, {}};
	}

	void FPlayPicture::Cover(const FPlayCover& Cover)
	{
		Images.Sheet.Replace(Images.Cover, Cover.Pixels);
		Covered = Shown();
		bCovered = true;
		if (Cover.Part.IsEmpty())
		{
			return;
		}
		const FHudPlace Hud = PlaceOfCover();
		if (!Cover.bAllOver)
		{
			const int32 Height = PictureHeight * Hud.Pixel().Y;
			AddCover(Cover, {Hud.Screen.X, Hud.Whole.Y + (Hud.Whole.Height - Height) / 2, Hud.Screen.Width, Height}, Hud);
			if (Cover.Moment != nullptr)
			{
				Images.Sheet.Replace(Images.Moment, Cover.Moment->Pixels);
				FFrameItem& Item = Covered.Items.emplace_back();
				Item.Layer = static_cast<uint8>(Covered.Layers.size() - 1);
				Item.Ink.Colours = static_cast<uint8>(Covered.Colours.size());
				Item.X = Cover.MomentX;
				Item.Y = Cover.MomentY;
				Item.Image = Images.Moment;
				Covered.Colours.push_back(Cover.Moment->Colours);
			}
			return;
		}
		AddCover(Cover, {Hud.Whole.X, Hud.Whole.Y, Hud.Whole.Width, Hud.Screen.Height}, Hud);
		if (Hud.Panel.Height > 0 && World.ViewBelow > 0)
		{
			const int32 Right = Hud.Panel.X + Hud.Panel.Width;
			AddCover(Cover, {Hud.Whole.X, Hud.Panel.Y, Hud.Panel.X - Hud.Whole.X, Hud.Panel.Height}, Hud);
			AddCover(Cover, {Right, Hud.Panel.Y, Hud.Whole.X + Hud.Whole.Width - Right, Hud.Panel.Height}, Hud);
		}
	}

	void FPlayPicture::AddCover(const FPlayCover& Cover, const FBox& Window, const FHudPlace& Hud)
	{
		const FPixelScale Pixel = Hud.Pixel();
		FFrameLayer Layer{.Window = Window, .Scale = Hud.Scale};
		int32 First = 0;
		int32 Last = 0;
		int32 Top = 0;
		int32 Bottom = 0;
		if (Cover.bAllOver)
		{
			Layer.X = (Window.X - Hud.Screen.X) / Pixel.X;
			Layer.Y = (Window.Y - Hud.Screen.Y) / Pixel.Y;
			First = (Layer.X - PictureWidth + 1) / PictureWidth;
			Last = (Layer.X + Window.Width / Pixel.X) / PictureWidth;
			Top = Layer.Y / Cover.Part.Height;
			Bottom = (Layer.Y + Window.Height / Pixel.Y) / Cover.Part.Height;
		}
		for (int32 Down = Top; Down <= Bottom; ++Down)
		{
			for (int32 Across = First; Across <= Last; ++Across)
			{
				FFrameItem& Item = Covered.Items.emplace_back();
				Item.Layer = static_cast<uint8>(Covered.Layers.size());
				Item.Ink = Cover.Ink;
				Item.X = Across * PictureWidth + Cover.Part.X;
				Item.Y = Down * Cover.Part.Height + Cover.Part.Y;
				Item.Image = Images.Cover;
				Item.Source = Cover.Part;
			}
		}
		Covered.Layers.push_back(Layer);
	}
}
