#pragma once

#include "Jazz1/Play/Play.h"
#include "Presentation/Box.h"
#include "Presentation/GuideWishes.h"

#include <vector>

namespace Carrotus::Jazz1
{
	/** Something of a level that counts for the sums at its end and that nobody has had yet, or where the level is left. */
	struct FThingLeft
	{
		enum class EKind : uint8
		{
			Item,
			Enemy,
			/** With its end the level ends. */
			Boss,
			/** The sign at its end, or the way to a secret level. */
			Exit,
		};

		EKind Kind = EKind::Item;
		/** The tile it comes from, wherever it is now. */
		uint16 Tile = 0;
		/** What sleeps is not there until the view comes to its tile. */
		bool bIsAwake = false;
		/** Where its picture is, in pixels of the level. */
		FBox Box;
	};

	/** Whether what stands on a tile is an enemy or an item of the sums at the level's end, by the level's own table. */
	CARROTUSCORE_API bool IsCounted(const FEvent& Event);
	/** The level is over when it is beaten. */
	CARROTUSCORE_API bool IsBoss(const FEvent& Event);

	/** All enemies and items that are left and wished for, but nothing more of a kind of which the level already has its full count, and a boss, an enemy too, only when it is the last. */
	CARROTUSCORE_API void FindThingsLeft(const FPlayWorld& World, const FPlayState& State, const FGuideWishes& Wishes, std::vector<FThingLeft>& Found);

	/** Everything the level can be left by. Where it has no sign, that is its boss. */
	CARROTUSCORE_API void FindWaysOut(const FPlayWorld& World, const FPlayState& State, std::vector<FThingLeft>& Found);
}
