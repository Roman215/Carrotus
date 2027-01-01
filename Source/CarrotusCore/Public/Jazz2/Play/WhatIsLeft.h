#pragma once

#include "Foundation/Bits.h"
#include "Jazz2/Play/PlayState.h"
#include "Jazz2/Play/PlayWorld.h"
#include "Presentation/Box.h"
#include "Presentation/GuideWishes.h"

#include <vector>

namespace Carrotus::Jazz2
{
	/** An enemy, a coin or a gem that nobody has had yet, or where the level is left. */
	struct FThingLeft
	{
		enum class EKind : uint8
		{
			/** A coin or a gem, or what holds some. */
			Item,
			Enemy,
			/** With its end the level ends. */
			Boss,
			/** A sign or a place at a level's end, or the way to another level. */
			Exit,
		};

		EKind Kind = EKind::Item;
		/** The cell of the level it comes from, wherever it is now; for what came out of another thing its object, less than 0. */
		int32 From = 0;
		/** The object it is; 0 for what sleeps. */
		int32 Object = 0;
		/** It went to sleep far from its place and is not there again before a player has been away. */
		bool bIsAway = false;
		/** In pixels: a single spot for most, and all that lies between the outer ones for a way out of several tiles. */
		FBox Place;
	};

	/** What a level has for those who want everything in it. The game itself keeps no count of that. */
	class FWhatIsLeft
	{
	public:
		CARROTUSCORE_API explicit FWhatIsLeft(const FPlayWorld& InWorld);

		/** All that is left after a step of what is wished for, a boss, an enemy too, only when it is the last. Once nothing is, all the ways out, if these are; where there are none, that is the boss. */
		CARROTUSCORE_API void Find(const FPlayState& State, const FGuideWishes& Wishes, std::vector<FThingLeft>& Found);

	private:
		void FindExits();

		const FPlayWorld& World;
		/** The cells that something stands in as the level begins; nothing is ever put into others. */
		std::vector<int32> Cells;
		/** Those whose thing somebody had: some are there again once everybody has been away, and are not looked for anew. */
		FBits Had;
		std::vector<FThingLeft> Exits;
	};
}
