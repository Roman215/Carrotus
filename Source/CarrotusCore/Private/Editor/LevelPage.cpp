#include "Editor/LevelPage.h"

#include "Jazz1/Formats/Level.h"
#include "Jazz2/Formats/LevelFile.h"

#include <algorithm>

namespace Carrotus::Editor
{
	namespace
	{
		constexpr int32 BarHeight = 26;
		constexpr int32 StatusHeight = 24;
		constexpr int32 TabHeight = 20;

		constexpr std::array<std::string_view, 8> LayerHints{"Layer 1: nearest of all", "Layer 2: in front", "Layer 3: in front, with the level", "Layer 4: play goes on here",
			"Layer 5: behind, with the level", "Layer 6: farther away", "Layer 7: farther still", "Layer 8: the sky"};
	}

	FLevelPage::FLevelPage(FFrame& Frame, FUiInput& Input, FOpenLevel& InLevel, FSurroundings InAround, FThingLender Lender)
		: FEditorPage(Frame, Input), Level(InLevel), Around(std::move(InAround)), Kit(Pictures, *InLevel.Kit), Things(Lender)
	{
		if (Level.View.Zoom == 0)
		{
			const FKit& Has = *Level.Kit;
			Level.View.Layer = Level.Work.Drawing().Play;
			const auto First = std::ranges::find_if(Has.Tiles, [](const FKitTile& Tile) { return !Tile.bIsBlank && Tile.Picture.IsThere(); });
			Level.View.Brush.Tiles = {First != Has.Tiles.end() ? static_cast<uint32>(First - Has.Tiles.begin()) : Has.Air};
			Level.View.Thing = Has.Things.empty() ? 0 : Has.Things.front().Number;
		}
	}

	FLevelPage::FPlan FLevelPage::Plan() const
	{
		// Tiles as large as the page's own pixels where that leaves most of it to the level.
		constexpr int32 WideEnough = 900;
		constexpr int32 LeastInside = 172;
		const FBox& Whole = Painter.Whole();
		FPlan Plan;
		Plan.TileZoom = Whole.Width >= WideEnough ? Painter.Scale() : std::max(Painter.Scale() - 1, 1);
		const int32 TilesWide = (FTilePalette::Across * FKitTile::Size * Plan.TileZoom + Painter.Scale() - 1) / Painter.Scale();
		const int32 SideWidth = std::max(TilesWide + FUi::BarWidth + 4, LeastInside) + 2 * Edge;
		Plan.Bar = {0, 0, Whole.Width, BarHeight};
		Plan.Side = {Whole.Width - SideWidth, BarHeight, SideWidth, Whole.Height - BarHeight};
		Plan.Status = {0, Whole.Height - StatusHeight, Whole.Width - SideWidth, StatusHeight};
		Plan.Canvas = {0, BarHeight, Whole.Width - SideWidth, Whole.Height - BarHeight - StatusHeight};
		return Plan;
	}

	void FLevelPage::ShowStart(FLevelCanvas& Canvas)
	{
		constexpr uint32 FirstStart = 29;
		const FDrawing& Drawing = Level.Work.Drawing();
		FCell At = Drawing.Settings.Start.value_or(FCell{});
		if (!Drawing.Settings.Start)
		{
			const auto Is = std::ranges::find_if(Drawing.Things, [](uint32 Thing) { return (Thing & Jazz2::EventWord::NumberMask) == FirstStart; });
			const auto Place = static_cast<int32>(Is != Drawing.Things.end() ? Is - Drawing.Things.begin() : 0);
			At = {Place % Drawing.PlayLayer().Width, Place / Drawing.PlayLayer().Width};
		}
		Level.View.Zoom = std::max(Painter.Scale() - 1, 1);
		Level.View.X = At.X * FKitTile::Size - Canvas.Across() / 3;
		Level.View.Y = At.Y * FKitTile::Size - Canvas.Down() * 2 / 3;
	}

	void FLevelPage::ShowThings(bool bIs)
	{
		FLevelView& View = Level.View;
		View.bPaintsThings = bIs;
		View.Chosen.reset();
		if (bIs)
		{
			View.Layer = Level.Work.Drawing().Play;
			View.bShowsThings = true;
			View.Tool = View.Tool == ETool::Fill ? ETool::Brush : View.Tool;
		}
	}

	void FLevelPage::SetLayer(std::size_t Layer)
	{
		FLevelView& View = Level.View;
		if (Layer != View.Layer)
		{
			View.Layer = Layer;
			View.Selected.reset();
			View.Chosen.reset();
			View.bPaintsThings = View.bPaintsThings && Layer == Level.Work.Drawing().Play;
		}
	}

	void FLevelPage::Do(void (FLevelWork::*What)())
	{
		(Level.Work.*What)();
		Level.View.Chosen.reset();
		Level.View.Selected.reset();
	}

	void FLevelPage::Copy(bool bCuts)
	{
		FLevelView& View = Level.View;
		if (!View.Selected)
		{
			return;
		}
		View.Brush = FBrush::Cut(Level.Work.Drawing(), View.Layer, *View.Selected);
		if (bCuts)
		{
			ClearSelected();
		}
		// Things among them come along with the tiles.
		View.bPaintsThings = false;
		View.Tool = ETool::Brush;
		View.Selected.reset();
	}

	void FLevelPage::ClearSelected()
	{
		if (Level.View.Selected)
		{
			Clear(Level.Work, Level.View.Layer, *Level.View.Selected, Level.Kit->Air, true, true);
			Level.View.Selected.reset();
		}
	}

	void FLevelPage::StepView(FLevelCanvas& Canvas)
	{
		FUiInput& Hand = Ui.Hand();
		FLevelView& View = Level.View;
		if (Ui.IsBlocked())
		{
			return;
		}
		if ((Ui.IsOver(Canvas.Window) || Tools.IsBusy()) && Hand.Wheel() != 0)
		{
			const int32 Way = Hand.Wheel() * FKitTile::Size * 3 / std::max(View.Zoom / 2, 1);
			if (Hand.HasControl())
			{
				Canvas.ZoomBy(-Hand.Wheel());
			}
			else
			{
				(Hand.HasShift() ? View.X : View.Y) += Way;
			}
			Hand.ForgetWheel();
		}
		if (!Ui.IsWriting() && !Hand.HasControl())
		{
			const int32 Way = std::max((Hand.HasShift() ? 24 : 9) / View.Zoom, 1);
			const auto Held = [&Hand](std::string_view Key, std::string_view Other) { return Hand.IsKeyHeld(Key) || Hand.IsKeyHeld(Other) ? 1 : 0; };
			View.X += Way * (Held("Right", "Gamepad_DPad_Right") - Held("Left", "Gamepad_DPad_Left"));
			View.Y += Way * (Held("Down", "Gamepad_DPad_Down") - Held("Up", "Gamepad_DPad_Up"));
		}
		Canvas.KeepInSight();
	}

	void FLevelPage::StepLayers(const FBox& Box)
	{
		const FDrawing& Drawing = Level.Work.Drawing();
		const auto Count = static_cast<int32>(Drawing.Layers.size());
		const int32 Width = Box.Width / Count;
		for (int32 Index = 0; Index < Count; ++Index)
		{
			const auto Layer = static_cast<std::size_t>(Index);
			const std::string Name = std::to_string(Index + 1);
			if (Ui.Button({Box.X + Index * Width, Box.Y, Width - 1, Box.Height},
					{.Text = Name, .Hint = LayerHints[std::min(Layer, LayerHints.size() - 1)], .bOn = Level.View.Layer == Layer, .Tone = Drawing.Layers[Layer].IsThere() ? ETone::Plain : ETone::Flat}))
			{
				SetLayer(Layer);
			}
		}
	}

	void FLevelPage::StepOptions(const FBox& Box)
	{
		FLevelView& View = Level.View;
		if (Level.Kit->Game == EGame::Jazz2)
		{
			if (Ui.Button({Box.X, Box.Y, 80, Box.Height}, {.Icon = EIcon::Flip, .Text = "Flip", .Hint = "Left and right swapped (H)"}))
			{
				View.Brush = View.Brush.Flipped(*Level.Kit);
			}
		}
		else if (Level.Kit->DarkSky && Ui.Button({Box.X, Box.Y, 110, Box.Height}, {.Text = "Dark Sky", .Hint = "Dark behind the tile, as in caves", .bOn = View.bDarkSky}))
		{
			View.bDarkSky = !View.bDarkSky;
			std::ranges::for_each(View.Brush.Tiles, [&View](uint32& Tile) { Tile = View.bDarkSky ? Tile | Jazz1::Tile::DarkSky : Tile & ~uint32{Jazz1::Tile::DarkSky}; });
		}
	}

	void FLevelPage::StepMap(const FLevelCanvas& Canvas, const FBox& Box)
	{
		constexpr std::string_view Holder = "map";
		constexpr int32 StepsBetween = 16;
		const FDrawing& Drawing = Level.Work.Drawing();
		const FTileLayer& Layer = Drawing.PlayLayer();
		if (MapVersion != Level.Work.Version() && (MapVersion == 0 || Ui.Clock() % StepsBetween == 0))
		{
			Kit.DrawMap(*Level.Kit, Drawing);
			MapVersion = Level.Work.Version();
		}
		Ui.Field(Box);
		const int32 Every = FKitImages::TilesPerPixel(Layer);
		const int32 Scale = Painter.Scale();
		const FBox Inner{Box.X + 1, Box.Y + 1, Box.Width - 2, Box.Height - 2};
		const int32 Width = Layer.Width / Every;
		const int32 Height = Layer.Height / Every;
		const int32 Zoom = std::max(std::min(Inner.Width * Scale / std::max(Width, 1), Inner.Height * Scale / std::max(Height, 1)), 1);
		const int32 Left = (Width - Inner.Width * Scale / Zoom) / 2;
		const int32 Top = (Height - Inner.Height * Scale / Zoom) / 2;
		Painter.Push(Inner, Zoom, Left, Top);
		FInk Ink;
		Ink.Colours = UiColours::Kit;
		Painter.Image(Kit.Map(), 0, 0, Ink, {0, 0, Width, Height});
		const int32 PerPixel = Every * FKitTile::Size;
		if (Level.View.Layer == Drawing.Play)
		{
			Painter.Outline({Level.View.X / PerPixel, Level.View.Y / PerPixel, std::max(Canvas.Across() / PerPixel, 3), std::max(Canvas.Down() / PerPixel, 3)}, Shade::White);
		}
		Painter.Pop();
		if (Ui.IsClicked(Inner))
		{
			Ui.Hold(Holder);
			SetLayer(Drawing.Play);
		}
		if (Ui.Holds(Holder))
		{
			const int32 X = (Ui.Hand().DisplayX() - Inner.X * Scale) / Zoom + Left;
			const int32 Y = (Ui.Hand().DisplayY() - Inner.Y * Scale) / Zoom + Top;
			Level.View.X = X * PerPixel - Canvas.Across() / 2;
			Level.View.Y = Y * PerPixel - Canvas.Down() / 2;
		}
	}

	void FLevelPage::StepSide(const FPlan& Plan)
	{
		FLevelView& View = Level.View;
		const FDrawing& Drawing = Level.Work.Drawing();
		Ui.Panel(Plan.Side);
		FBox Box{Plan.Side.X + Edge, Plan.Side.Y + Edge, Plan.Side.Width - 2 * Edge, Plan.Side.Height - 2 * Edge};
		const auto Take = [&Box](int32 Height)
		{
			const FBox Taken{Box.X, Box.Y, Box.Width, Height};
			Box = {Box.X, Box.Y + Height + 3, Box.Width, Box.Height - Height - 3};
			return Taken;
		};
		const auto TakeBelow = [&Box](int32 Height)
		{
			Box.Height -= Height + 3;
			return FBox{Box.X, Box.Y + Box.Height + 3, Box.Width, Height};
		};
		const FBox Tabs = Take(TabHeight);
		if (Ui.Button({Tabs.X, Tabs.Y, Tabs.Width / 2 - 1, TabHeight}, {.Icon = EIcon::Tiles, .Text = "Tiles", .Hint = "Paint with tiles (Tab)", .bOn = !View.bPaintsThings}))
		{
			ShowThings(false);
		}
		if (Ui.Button({Tabs.X + Tabs.Width / 2 + 1, Tabs.Y, Tabs.Width - Tabs.Width / 2 - 1, TabHeight}, {.Icon = EIcon::Things, .Text = "Things", .Hint = "Put down enemies, goodies and more (Tab)", .bOn = View.bPaintsThings}))
		{
			ShowThings(true);
		}
		const int32 MapHeight = std::clamp(Box.Width * Drawing.PlayLayer().Height / std::max(Drawing.PlayLayer().Width, 1), 24, std::min(FKitImages::MapHeight, Box.Height / 4)) + 2;
		const FLevelCanvas Canvas{Ui, Plan.Canvas, Drawing, *Level.Kit, Kit, View};
		StepMap(Canvas, TakeBelow(MapHeight));
		const FPaletteContext C{Ui, *Level.Kit, Kit, View};
		if (View.bPaintsThings)
		{
			const FBox Thing = TakeBelow(HeightOfThing(C, Drawing));
			if (!Things.Step(C, Level, Box))
			{
				Tell("This level has no room left for that one", true);
			}
			StepThing(C, Level.Work, Thing);
			return;
		}
		if (Drawing.Layers.size() > 1)
		{
			StepLayers(Take(16));
		}
		if (Level.Kit->Game == EGame::Jazz2 || Level.Kit->DarkSky)
		{
			StepOptions(TakeBelow(18));
		}
		Tiles.Step(C, Box, Plan.TileZoom);
	}

	void FLevelPage::OfferLayer(const FBox& Canvas)
	{
		const FTileLayer& Layer = Level.Work.Drawing().Layers[Level.View.Layer];
		if (Layer.IsThere())
		{
			return;
		}
		constexpr int32 Width = 200;
		const FBox Box{Canvas.X + (Canvas.Width - Width) / 2, Canvas.Y + Canvas.Height / 2 - 30, Width, 60};
		Ui.Panel(Box);
		Ui.TextInMiddle("This layer is not used", {Box.X, Box.Y + 8, Box.Width, 12});
		if (Ui.Button({Box.X + 40, Box.Y + 30, Width - 80, FUi::ButtonHeight}, {.Icon = EIcon::Plus, .Text = "Use It"}))
		{
			const FTileLayer& Play = Level.Work.Drawing().PlayLayer();
			Level.Work.Resize(Level.View.Layer, Layer.Width > 1 ? Layer.Width : Play.Width, Layer.Height > 1 ? Layer.Height : Play.Height);
		}
	}

	FLevelPage::EWish FLevelPage::Step(FDisplaySize Area, const FStepInput& Input)
	{
		Wish = EWish::None;
		BeginStep(Area, Input);
		Painter.UseColours(UiColours::Kit, Level.Kit->Colours);
		Painter.UseColours(UiColours::Sky, Level.Kit->Sky);
		Ui.SetBlocked(Settings.IsOpen() || Things.IsOpen());
		const FPlan Plan = this->Plan();
		FLevelCanvas Canvas{Ui, Plan.Canvas, Level.Work.Drawing(), *Level.Kit, Kit, Level.View};
		if (Level.View.Zoom == 0)
		{
			ShowStart(Canvas);
		}
		StepKeys(Canvas);
		StepView(Canvas);
		const bool bHasLayer = Canvas.Drawing.Layers[Level.View.Layer].IsThere();
		if (bHasLayer && !Ui.IsBlocked())
		{
			Tools.Step(Canvas, Level.Work);
		}
		Canvas.Paint();
		if (bHasLayer)
		{
			Tools.Paint(Canvas);
		}
		else
		{
			OfferLayer(Plan.Canvas);
		}
		StepSide(Plan);
		StepStatus(Canvas, Plan.Status);
		StepBar(Canvas, Plan.Bar);
		if (Settings.IsOpen())
		{
			Ui.SetBlocked(false);
			Settings.Step(Ui, Level, Around);
		}
		else if (Things.IsOpen())
		{
			Ui.SetBlocked(false);
			Things.StepWorlds(Ui, Level);
		}
		Kit.ShowColours(Painter);
		EndStep();
		return Wish;
	}
}
