#pragma once

namespace Carrotus
{
	/** What a player wants to be shown the way to in a level. */
	struct FGuideWishes
	{
		bool bEnemies = false;
		bool bItems = false;
		bool bWaysOut = false;

		static constexpr FGuideWishes Everything() { return {true, true, true}; }

		bool HasAny() const { return bEnemies || bItems || bWaysOut; }
		bool operator==(const FGuideWishes&) const = default;
	};
}
