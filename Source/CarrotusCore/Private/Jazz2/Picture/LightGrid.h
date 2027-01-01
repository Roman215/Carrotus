#pragma once

#include "Jazz2/Picture/LightCells.h"
#include "Jazz2/Picture/ViewContext.h"

namespace Carrotus::Jazz2
{
	/**
	 * The light in one view: a grid that stays with the view, not with the level. In every step it goes towards the player's
	 * light, is lit by what shines and then blurred, so that lights glow after. It begins in the dark.
	 */
	class FLightGrid : FLightCells
	{
	public:
		/** Begins anew, equally bright everywhere. */
		void BeginWith(int32 Light);
		/** After a step; gives the view its light. */
		void Step(const FViewContext& C);

	private:
		void GoTowards(int32 Light);
		void AddObjects(const FViewContext& C);
		void AddObject(const FViewContext& C, const FObject& O);
		void AddBeams(const FViewContext& C);
		void AddPlayer(const FViewContext& C, const FPlayer& P);
		void AddTrail(const FViewContext& C, const FPlayer& P);
		void AddClosing(const FPlayer& P, int32 Width, int32 Height);
		void AddPlasma(const FViewContext& C, int32 X, int32 Y, int32 Time);

		/** Adds to the four cells around a place, by how near they are. */
		void AddPoint(const FViewContext& C, int32 X, int32 Y, int32 Light);

		uint8 First = 0;
	};
}
