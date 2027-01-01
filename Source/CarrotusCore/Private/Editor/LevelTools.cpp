#include "Editor/LevelTools.h"

#include "Jazz1/Formats/Level.h"

namespace Carrotus::Editor
{
	namespace
	{
		constexpr std::string_view Holder = "canvas";

		/** By whole blocks, also to the left and above. */
		int32 Blocks(int32 Cells, int32 Length) { return Cells >= 0 ? Cells / Length : -((Length - 1 - Cells) / Length); }

		/** The part of some cells that a layer has. */
		std::optional<FBox> InLayer(const FTileLayer& Layer, const FBox& Cells)
		{
			const FBox Common = Carrotus::Common(Cells, {0, 0, Layer.Width, Layer.Height});
			return Common.IsEmpty() ? std::nullopt : std::optional(Common);
		}
	}

	FCell FLevelTools::Snapped(const FBrush& Brush, FCell Cell) const
	{
		return {From.X + Blocks(Cell.X - From.X, Brush.Width) * Brush.Width, From.Y + Blocks(Cell.Y - From.Y, Brush.Height) * Brush.Height};
	}

	void FLevelTools::Pick(FLevelCanvas& Canvas) const
	{
		FLevelView& View = Canvas.View;
		const FTileLayer& Layer = Canvas.Drawing.Layers[View.Layer];
		if (!Layer.Has(Last))
		{
			return;
		}
		View.Tool = View.Tool == ETool::Pick || View.Tool == ETool::Eraser ? ETool::Brush : View.Tool;
		if (!View.bPaintsThings)
		{
			View.Brush = {};
			View.Brush.Tiles = {Layer.At(Last)};
			View.bDarkSky = Canvas.Kit.DarkSky.has_value() && (Layer.At(Last) & Jazz1::Tile::DarkSky) != 0;
		}
		else if (const uint32 Thing = ThingIn(Canvas.Drawing, Last); Thing != 0)
		{
			View.Thing = Thing;
			View.Chosen.reset();
			if (const FThingKind* const Kind = Canvas.Kit.KindOf(Thing))
			{
				View.Group = Kind->Group;
				View.Shelf.reset();
			}
		}
	}

	void FLevelTools::PaintWith(FLevelCanvas& Canvas, FLevelWork& Work, FCell Cell)
	{
		const FLevelView& View = Canvas.View;
		if (View.bPaintsThings)
		{
			// What is there already stays: it can be taken by the pointer or away, but not lost by the way.
			if (ThingIn(Work.Drawing(), Cell) == 0)
			{
				PutThing(Work, Cell, View.Thing);
			}
			return;
		}
		if (const FCell Place = Snapped(View.Brush, Cell); Place != Stamped)
		{
			Stamp(Work, View.Layer, View.Brush, Place);
			Stamped = Place;
		}
	}

	void FLevelTools::Erase(FLevelCanvas& Canvas, FLevelWork& Work, FCell Cell) const
	{
		const FLevelView& View = Canvas.View;
		Clear(Work, View.Layer, {Cell.X, Cell.Y, 1, 1}, Canvas.Kit.Air, !View.bPaintsThings, View.bPaintsThings);
	}

	void FLevelTools::BeginWithTool(FLevelCanvas& Canvas, FLevelWork& Work)
	{
		FLevelView& View = Canvas.View;
		View.Chosen.reset();
		switch (View.Tool)
		{
		case ETool::Brush:
			if (const uint32 Thing = View.bPaintsThings ? ThingIn(Canvas.Drawing, From) : 0; Thing != 0)
			{
				Stroke = EStroke::Carry;
				Carried = Thing;
				View.Chosen = From;
				return;
			}
			Stroke = EStroke::Paint;
			Stamped = {From.X - 1, From.Y - 1};
			PaintWith(Canvas, Work, From);
			return;
		case ETool::Eraser:
			Stroke = EStroke::Erase;
			Erase(Canvas, Work, From);
			return;
		case ETool::Fill:
			if (!View.bPaintsThings)
			{
				Pour(Work, View.Layer, View.Brush, From);
			}
			return;
		case ETool::Box:
			Stroke = EStroke::Cover;
			return;
		case ETool::Pick:
			Pick(Canvas);
			return;
		case ETool::Select:
			Stroke = EStroke::Select;
			View.Selected = InLayer(Canvas.Drawing.Layers[View.Layer], {From.X, From.Y, 1, 1});
			return;
		}
	}

	void FLevelTools::Begin(FLevelCanvas& Canvas, FLevelWork& Work)
	{
		const FUiInput& Hand = Canvas.Ui.Hand();
		FLevelView& View = Canvas.View;
		From = Last = Canvas.CellAtPointer();
		if (Hand.IsPressed(EPress::Middle) || (Hand.IsPressed(EPress::Main) && Hand.IsKeyHeld("SpaceBar")))
		{
			Button = Hand.IsPressed(EPress::Middle) ? EPress::Middle : EPress::Main;
			Stroke = EStroke::Pan;
			HeldX = Hand.DisplayX();
			HeldY = Hand.DisplayY();
			ViewX = View.X;
			ViewY = View.Y;
		}
		else if (Hand.IsPressed(EPress::Main))
		{
			Button = EPress::Main;
			Work.Open();
			Hand.HasControl() ? Pick(Canvas) : BeginWithTool(Canvas, Work);
			if (Stroke == EStroke::None)
			{
				Work.Close();
			}
		}
		else if (Hand.IsPressed(EPress::Other))
		{
			Button = EPress::Other;
			if (View.Tool == ETool::Select)
			{
				View.Selected.reset();
				return;
			}
			View.Chosen.reset();
			Work.Open();
			Stroke = View.Tool == ETool::Box ? EStroke::Clear : EStroke::Erase;
			if (Stroke == EStroke::Erase)
			{
				Erase(Canvas, Work, From);
			}
		}
	}

	void FLevelTools::GoOn(FLevelCanvas& Canvas, FLevelWork& Work)
	{
		const FUiInput& Hand = Canvas.Ui.Hand();
		FLevelView& View = Canvas.View;
		const FCell Now = Canvas.CellAtPointer();
		switch (Stroke)
		{
		case EStroke::Paint:
		case EStroke::Erase:
			for (const FCell& Cell : Now != Last ? CellsBetween(Last, Now) : std::vector<FCell>())
			{
				Stroke == EStroke::Paint ? PaintWith(Canvas, Work, Cell) : Erase(Canvas, Work, Cell);
			}
			break;
		case EStroke::Select:
			View.Selected = InLayer(Canvas.Drawing.Layers[View.Layer], CellsFromTo(From, Now));
			break;
		case EStroke::Pan:
			View.X = ViewX - (Hand.DisplayX() - HeldX) / View.Zoom;
			View.Y = ViewY - (Hand.DisplayY() - HeldY) / View.Zoom;
			Canvas.KeepInSight();
			break;
		default:
			break;
		}
		Last = Now;
	}

	void FLevelTools::Finish(FLevelCanvas& Canvas, FLevelWork& Work)
	{
		FLevelView& View = Canvas.View;
		const std::optional<FBox> Cells = InLayer(Canvas.Drawing.Layers[View.Layer], CellsFromTo(From, Last));
		if (Stroke == EStroke::Cover && Cells)
		{
			for (int32 Y = Cells->Y; View.bPaintsThings && Y < Cells->Y + Cells->Height; ++Y)
			{
				for (int32 X = Cells->X; X < Cells->X + Cells->Width; ++X)
				{
					PutThing(Work, {X, Y}, View.Thing);
				}
			}
			if (!View.bPaintsThings)
			{
				Cover(Work, View.Layer, View.Brush, *Cells);
			}
		}
		else if (Stroke == EStroke::Clear && Cells)
		{
			Clear(Work, View.Layer, *Cells, Canvas.Kit.Air, !View.bPaintsThings, View.bPaintsThings);
		}
		else if (Stroke == EStroke::Carry && Last != From && Canvas.Drawing.PlayLayer().Has(Last))
		{
			if (Carried != StartThing)
			{
				PutThing(Work, From, 0);
			}
			PutThing(Work, Last, Carried);
			View.Chosen = Last;
		}
		if (Stroke != EStroke::Pan)
		{
			Work.Close();
		}
		Stroke = EStroke::None;
	}

	void FLevelTools::Step(FLevelCanvas& Canvas, FLevelWork& Work)
	{
		if (Stroke == EStroke::None && Canvas.Ui.IsOver(Canvas.Window))
		{
			Begin(Canvas, Work);
			if (Stroke != EStroke::None)
			{
				Canvas.Ui.Hold(Holder);
			}
			return;
		}
		if (Stroke == EStroke::None)
		{
			return;
		}
		GoOn(Canvas, Work);
		if (!Canvas.Ui.Hand().IsHeld(Button))
		{
			Finish(Canvas, Work);
		}
	}

	void FLevelTools::Paint(const FLevelCanvas& Canvas) const
	{
		const FLevelView& View = Canvas.View;
		const FTileLayer& Layer = Canvas.Drawing.Layers[View.Layer];
		Canvas.BeginOver();
		if (View.Selected)
		{
			Canvas.OutlineCells(*View.Selected, Shade::OrangeLight);
		}
		if (View.Chosen)
		{
			Canvas.OutlineCells({View.Chosen->X, View.Chosen->Y, 1, 1}, Shade::OrangeLight);
		}
		const bool bIsOver = Canvas.Ui.IsOver(Canvas.Window);
		const FCell At = Canvas.CellAtPointer();
		const FBox Here{At.X, At.Y, 1, 1};
		if (Stroke == EStroke::Cover || Stroke == EStroke::Clear)
		{
			Canvas.OutlineCells(CellsFromTo(From, Last), Stroke == EStroke::Clear ? Shade::RedLight : Shade::White);
		}
		else if (Stroke == EStroke::Carry)
		{
			Canvas.PaintThing(Carried, At, true);
			Canvas.OutlineCells(Here, Shade::OrangeLight);
		}
		else if (Stroke == EStroke::Erase)
		{
			Canvas.OutlineCells(Here, Shade::RedLight);
		}
		else if (Layer.Has(At) && (Stroke == EStroke::Paint || (Stroke == EStroke::None && bIsOver)))
		{
			const bool bWithBrush = View.Tool == ETool::Brush && !Canvas.Ui.Hand().HasControl();
			if (bWithBrush && !View.bPaintsThings)
			{
				Canvas.PaintBrush(View.Brush, Stroke == EStroke::Paint ? Snapped(View.Brush, At) : At);
			}
			else if (bWithBrush && ThingIn(Canvas.Drawing, At) == 0)
			{
				Canvas.PaintThing(View.Thing, At, true);
				Canvas.OutlineCells(Here, Shade::White);
			}
			else
			{
				Canvas.OutlineCells(Here, bWithBrush ? Shade::OrangeLight : View.Tool == ETool::Eraser ? Shade::RedLight : Shade::White);
			}
		}
		Canvas.EndOver();
	}
}
