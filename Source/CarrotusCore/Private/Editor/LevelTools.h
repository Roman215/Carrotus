#pragma once

#include "Editor/LevelCanvas.h"

namespace Carrotus::Editor
{
	/** What the player does to a level with the pointer and the tool in hand. */
	class FLevelTools
	{
	public:
		/** Answers to the pointer over the canvas. */
		void Step(FLevelCanvas& Canvas, FLevelWork& Work);
		/** What the tool is about to do, over the level. */
		void Paint(const FLevelCanvas& Canvas) const;
		/** A button is down that began over the canvas. */
		bool IsBusy() const { return Stroke != EStroke::None; }

	private:
		enum class EStroke : uint8
		{
			None,
			Paint,
			Erase,
			/** A box is being drawn, which is covered or cleared once it is let go. */
			Cover,
			Clear,
			Select,
			/** A thing goes along with the pointer. */
			Carry,
			/** So does the whole level. */
			Pan,
		};

		void Begin(FLevelCanvas& Canvas, FLevelWork& Work);
		void BeginWithTool(FLevelCanvas& Canvas, FLevelWork& Work);
		void Pick(FLevelCanvas& Canvas) const;
		void GoOn(FLevelCanvas& Canvas, FLevelWork& Work);
		void Finish(FLevelCanvas& Canvas, FLevelWork& Work);
		void PaintWith(FLevelCanvas& Canvas, FLevelWork& Work, FCell Cell);
		void Erase(FLevelCanvas& Canvas, FLevelWork& Work, FCell Cell) const;
		/** Blocks are put down beside each other, from the first of a stroke on. */
		FCell Snapped(const FBrush& Brush, FCell Cell) const;

		EStroke Stroke = EStroke::None;
		EPress Button = EPress::Main;
		/** Where the stroke began, where the pointer was in the step before, and where the latest block went. */
		FCell From;
		FCell Last;
		FCell Stamped;
		uint32 Carried = 0;
		/** Of the display's pixel that goes along: where it was, and the view with it. */
		int32 HeldX = 0;
		int32 HeldY = 0;
		int32 ViewX = 0;
		int32 ViewY = 0;
	};
}
