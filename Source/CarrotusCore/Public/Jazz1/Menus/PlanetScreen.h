#pragma once

#include "Jazz1/Formats/Planet.h"
#include "Jazz1/Menus/Menus.h"

#include <string>
#include <string_view>

namespace Carrotus::Jazz1
{
	/** The level that is about to be played, and how the player came to it. */
	struct FComingLevel
	{
		enum class EKind : uint8
		{
			Next,
			Secret,
			Bonus,
			/** The one after a level that is left out. */
			AfterSkipped,
		};

		EKind Kind = EKind::Next;
		int32 World = 0;
		int32 Level = 0;
		int32 BonusStage = 0;
	};

	/** What the screen says while a level is loaded. The planet's name is of use for the next level only. */
	CARROTUSCORE_API std::string LoadingText(const FMenuWords& Words, std::string_view PlanetName, const FComingLevel& Coming);
	/** Which of its world's levels one is, in the same words. */
	std::string LevelTitle(const FMenuWords& Words, std::string_view PlanetName, const FComingLevel& Coming);
	/** Shows it on a black screen, where it stays until the level begins. */
	CARROTUSCORE_API TScript<> ShowLoading(FMenus& Menus, std::string_view PlanetName, const FComingLevel& Coming);
	/** The same for a level that has a name of its own. */
	TScript<> ShowLoadingOf(FMenus& Menus, std::string_view LevelName);
	/** What is heard on the way to another planet, by its number among a level's sounds: as it comes in sight, and at the landing. */
	namespace TravelSound
	{
		inline constexpr uint8 Planet = 9;
		inline constexpr uint8 Landing = 1;
	}
	/** The way through the stars to another planet, which Escape cuts short. Leaves the screen white. */
	CARROTUSCORE_API TScript<> ApproachPlanet(FMenus& Menus, const FPlanet& Planet);
}
