#pragma once

#include "Editor/KitImages.h"
#include "Editor/LevelView.h"

namespace Carrotus::Editor
{
	/** The part of a page that shows a level. */
	struct FLevelCanvas
	{
		FUi& Ui;
		const FBox& Window;
		const FDrawing& Drawing;
		const FKit& Kit;
		FKitImages& Images;
		FLevelView& View;

		/** The window's size in pixels of the level. */
		int32 Across() const { return Window.Width * Ui.Painter().Scale() / View.Zoom; }
		int32 Down() const { return Window.Height * Ui.Painter().Scale() / View.Zoom; }
		/** The cell under the pointer, which can lie outside the layer. */
		FCell CellAtPointer() const;
		/** Keeps the layer in sight, in the middle where it is smaller than the window. */
		void KeepInSight();
		/** Another zoom, with what is under the pointer staying there. */
		void ZoomBy(int32 Change);

		void Paint() const;
		/** From here to EndOver places are pixels of the level. */
		void BeginOver() const { Ui.Painter().Push(Window, View.Zoom, View.X, View.Y); }
		void EndOver() const { Ui.Painter().Pop(); }
		/** What the brush would put down. */
		void PaintBrush(const FBrush& Brush, FCell At) const;
		/** The edges of some cells. */
		void OutlineCells(const FBox& Cells, uint8 Number) const;
		void PaintThing(uint32 Thing, FCell At, bool bFaint = false) const;

	private:
		void PaintSky() const;
		void PaintLayer(std::size_t Layer, bool bFaint) const;
		void PaintOverlays() const;
		void PaintGrid() const;
		void PaintLabel(const FThingKind* Kind, uint32 Thing, FCell At, bool bFaint) const;
	};
}
