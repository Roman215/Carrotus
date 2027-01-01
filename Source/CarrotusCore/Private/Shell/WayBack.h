#pragma once

#include "Input/Actions.h"
#include "Shell/GameEntry.h"

#include <optional>

namespace Carrotus
{
	/** Where the player is once a visit is over: in the menus it began in, or in the editor where they try what they make. */
	FGameEntry AfterVisit(const FVisit& Visit);

	/** The player tries a level alone, and not the episode from its beginning on. */
	bool IsOneLevel(const FVisit& Visit);

	/** The way back to the editor, open all the time to the key that brought the player here. */
	class FWayBack
	{
	public:
		/** Nothing where they do not come from the editor. */
		static std::optional<FWayBack> Of(const FGameEntry& Entry);

		/** Where they go now, if anywhere. */
		std::optional<FGameEntry> Step(const FStepInput& Input);

	private:
		explicit FWayBack(FGameEntry InHome) : Home(std::move(InHome)) {}

		FGameEntry Home;
		/** The key that led here is up again. */
		bool bLetGo = false;
	};
}
