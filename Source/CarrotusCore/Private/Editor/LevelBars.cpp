#include "Editor/LevelPage.h"

#include <algorithm>
#include <format>
#include <iterator>

namespace Carrotus::Editor
{
	namespace
	{
		struct FToolLook
		{
			ETool Tool;
			EIcon Icon;
			std::string_view Key;
			std::string_view Hint;
		};
		constexpr std::array ToolLooks{
			FToolLook{ETool::Brush, EIcon::Brush, "B", "Brush (B): paint, or take a thing along; the right button takes away"},
			FToolLook{ETool::Eraser, EIcon::Eraser, "E", "Eraser (E)"},
			FToolLook{ETool::Fill, EIcon::Fill, "F", "Fill (F): all tiles alike that hang together"},
			FToolLook{ETool::Box, EIcon::Box, "R", "Box (R): the right button clears one"},
			FToolLook{ETool::Pick, EIcon::Pick, "I", "Pick up (I), or hold Ctrl: paint with what is there"},
			FToolLook{ETool::Select, EIcon::Select, "S", "Select (S): then copy, cut or clear"},
		};
	}

	void FLevelPage::StepKeys(FLevelCanvas& Canvas)
	{
		const FUiInput& Hand = Ui.Hand();
		if (Ui.IsBlocked() || Ui.IsWriting() || Tools.IsBusy())
		{
			return;
		}
		FLevelView& View = Level.View;
		const auto Is = [&Hand](std::string_view Key) { return Hand.IsKeyPressed(Key); };
		if (Hand.HasControl())
		{
			if (Is("Z") && !Hand.HasShift())
			{
				Do(&FLevelWork::Undo);
			}
			else if (Is("Y") || Is("Z"))
			{
				Do(&FLevelWork::Redo);
			}
			else if (Is("C") || Is("X"))
			{
				Copy(Is("X"));
			}
			return;
		}
		for (const FToolLook& Look : ToolLooks)
		{
			if (Is(Look.Key) && !(Look.Tool == ETool::Fill && View.bPaintsThings))
			{
				View.Tool = Look.Tool;
			}
		}
		if (Is("Gamepad_LeftShoulder"))
		{
			Do(&FLevelWork::Undo);
		}
		if (Is("Gamepad_RightShoulder"))
		{
			Do(&FLevelWork::Redo);
		}
		if (Is("Gamepad_FaceButton_Top"))
		{
			View.Tool = View.Tool == ETool::Pick ? ETool::Brush : ETool::Pick;
		}
		if (Is("Tab"))
		{
			ShowThings(!View.bPaintsThings);
		}
		if (Is("Delete"))
		{
			ClearSelected();
			if (View.Chosen)
			{
				PutThing(Level.Work, *View.Chosen, 0);
				View.Chosen.reset();
			}
		}
		View.bShowsGrid ^= Is("G");
		View.bShowsSolid ^= Is("M");
		if (Is("H"))
		{
			View.Brush = View.Brush.Flipped(*Level.Kit);
		}
		if (Is("Equals") || Is("Add") || Is("Gamepad_RightTrigger"))
		{
			Canvas.ZoomBy(1);
		}
		if (Is("Hyphen") || Is("Subtract") || Is("Gamepad_LeftTrigger"))
		{
			Canvas.ZoomBy(-1);
		}
		if (Is("F5") || Is("Gamepad_Special_Right"))
		{
			Wish = EWish::Try;
		}
		if (Is("Escape") || Is("Gamepad_FaceButton_Right"))
		{
			if (View.Selected || View.Chosen)
			{
				View.Selected.reset();
				View.Chosen.reset();
			}
			else
			{
				Wish = EWish::Leave;
			}
		}
	}

	void FLevelPage::StepBar(FLevelCanvas& Canvas, const FBox& Box)
	{
		constexpr int32 Between = 8;
		constexpr int32 TryWidth = 74;
		constexpr int32 Y = 3;
		FLevelView& View = Level.View;
		Ui.Panel(Box);
		int32 X = Edge;
		if (Ui.ButtonAt(X, Y, {.Icon = EIcon::Back, .Hint = "To the episode (Esc)"}))
		{
			Wish = EWish::Leave;
		}
		const int32 NameWidth = std::clamp(Box.Width / 5, 70, 260);
		const std::string& Name = Level.Work.Drawing().Settings.Head.Name;
		Ui.Text(Painter.Fitting(Name.empty() ? Level.Key : Name, NameWidth), X + 4, Y + 2, Shade::White);
		Ui.Text(Painter.Fitting(Around.Episode, NameWidth), X + 4, Y + 11, Shade::Middle);
		X += NameWidth + Between;
		for (const FToolLook& Look : ToolLooks)
		{
			if (Ui.ButtonAt(X, Y, {.Icon = Look.Icon, .Hint = Look.Hint, .bOn = View.Tool == Look.Tool, .bEnabled = Look.Tool != ETool::Fill || !View.bPaintsThings}))
			{
				View.Tool = Look.Tool;
			}
		}
		X += Between;
		if (Ui.ButtonAt(X, Y, {.Icon = EIcon::Undo, .Hint = "Undo (Ctrl+Z)", .bEnabled = Level.Work.CanUndo()}))
		{
			Do(&FLevelWork::Undo);
		}
		if (Ui.ButtonAt(X, Y, {.Icon = EIcon::Redo, .Hint = "Do it again (Ctrl+Y)", .bEnabled = Level.Work.CanRedo()}))
		{
			Do(&FLevelWork::Redo);
		}
		X += Between;
		const auto Switch = [&](EIcon Icon, std::string_view Hint, bool& bIs) { bIs ^= Ui.ButtonAt(X, Y, {.Icon = Icon, .Hint = Hint, .bOn = bIs}); };
		Switch(EIcon::Grid, "Grid (G)", View.bShowsGrid);
		Switch(EIcon::Solid, "What is solid (M)", View.bShowsSolid);
		Switch(EIcon::Things, "Things in the level", View.bShowsThings);
		if (Level.Work.Drawing().Layers.size() > 1)
		{
			Switch(EIcon::Layers, "The other layers", View.bShowsOthers);
		}
		X += Between;
		if (Ui.ButtonAt(X, Y, {.Icon = EIcon::Minus, .Hint = "Smaller (Ctrl and the wheel)", .bEnabled = View.Zoom > 1}))
		{
			Canvas.ZoomBy(-1);
		}
		if (Ui.ButtonAt(X, Y, {.Icon = EIcon::Plus, .Hint = "Larger (Ctrl and the wheel)"}))
		{
			Canvas.ZoomBy(1);
		}
		X += Between;
		if (Ui.ButtonAt(X, Y, {.Icon = EIcon::Settings, .Hint = "This level: its name, music, where it leads and more"}))
		{
			Settings.Open(Level);
		}
		if (Ui.Button({Box.Width - TryWidth - Edge, Y, TryWidth, FUi::ButtonHeight}, {.Icon = EIcon::Play, .Text = "Try It", .Hint = "Play this level now (F5)", .Tone = ETone::Go}))
		{
			Wish = EWish::Try;
		}
	}

	void FLevelPage::StepStatus(const FLevelCanvas& Canvas, const FBox& Box)
	{
		FLevelView& View = Level.View;
		Ui.Panel(Box);
		int32 X = Box.X + 6;
		if (View.Selected)
		{
			const std::string Size = std::format("{} x {}", View.Selected->Width, View.Selected->Height);
			Ui.Text(Size, X, Box.Y + 9, Shade::OrangeLight);
			X += Painter.WidthOf(Size) + 10;
			if (Ui.ButtonAt(X, Box.Y + 2, {.Icon = EIcon::Copy, .Text = "Copy", .Hint = "Paint with it (Ctrl+C)"}))
			{
				Copy(false);
			}
			if (Ui.ButtonAt(X, Box.Y + 2, {.Icon = EIcon::Box, .Text = "Cut", .Hint = "Take it out and paint with it (Ctrl+X)"}))
			{
				Copy(true);
			}
			if (Ui.ButtonAt(X, Box.Y + 2, {.Icon = EIcon::Trash, .Text = "Clear", .Hint = "Take it out (Delete)"}))
			{
				ClearSelected();
			}
			return;
		}
		const FCell At = Canvas.CellAtPointer();
		const FTileLayer& Layer = Canvas.Drawing.Layers[View.Layer];
		if ((Ui.IsOver(Canvas.Window) || Tools.IsBusy()) && Layer.Has(At))
		{
			const uint32 Tile = Layer.At(At);
			std::string Told = std::format("{}, {}    Tile {}{}", At.X, At.Y, Level.Kit->NumberOf(Tile), Level.Kit->IsFlipped(Tile) ? ", flipped" : "");
			const uint32 Thing = View.Layer == Canvas.Drawing.Play ? ThingIn(Canvas.Drawing, At) : 0;
			if (Thing != 0)
			{
				const FThingKind* const Kind = Level.Kit->KindOf(Thing);
				Told += "    " + (Kind != nullptr ? Kind->Name + (Kind->Note.empty() ? "" : ", " + Kind->Note) : "Event " + std::to_string(Thing));
			}
			Ui.Text(Told, X, Box.Y + 9, Shade::Light);
			return;
		}
		Ui.Text(Painter.Fitting("Left paints   Right erases   Middle or Space moves   Wheel scrolls, with Ctrl it zooms", Box.Width - 12), X, Box.Y + 9, Shade::Middle);
	}
}
