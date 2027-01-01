#pragma once

#include "Jazz2/Picture/ViewContext.h"
#include "Jazz2/Play/WhatIsLeft.h"
#include "Presentation/GuideArrows.h"

#include <array>
#include <vector>

namespace Carrotus::Jazz2
{
	class FFrontWalls;

	/**
	 * Shows players the way to what they wish for in a level: an arrow goes around each of them and points to the nearest enemy, coin or gem,
	 * and where none is left or wished for one to each way out. What walls in front hide shines through them.
	 */
	class FCompass
	{
	public:
		explicit FCompass(const FPlayWorld& InWorld) : World(InWorld), Level(InWorld) {}

		void SetWishes(const FGuideWishes& NewWishes) { Wishes = NewWishes; }
		/** Sees what a step has left. */
		void Look(const FPlayState& State) { Level.Find(State, Wishes, Left); }
		void AddHidden(const FViewContext& C, const FFrontWalls& Walls);
		void AddArrows(const FViewContext& C);
		/** Whether one of these is what an item of a frame shows. */
		static bool HasMade(const FFrameItem& Item);

	private:
		/** What a view was last shown the way to. */
		struct FGuidedTo
		{
			static constexpr int32 Nothing = -0x10000;

			int32 From = Nothing;
			std::vector<float> Angles;
		};

		const FThingLeft& Choose(const FPlayer& P, FGuidedTo& To) const;

		const FPlayWorld& World;
		FWhatIsLeft Level;
		FGuideWishes Wishes;
		/** Room for what is left and the ways there, kept from step to step. */
		std::vector<FThingLeft> Left;
		/** Of each object whether it is left behind a wall. */
		std::vector<uint8> Hidden;
		std::vector<FGuideWay> Ways;
		std::array<FGuidedTo, MostPlayers> Guided;
	};
}
