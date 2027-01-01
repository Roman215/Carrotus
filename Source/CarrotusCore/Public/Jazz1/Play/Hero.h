#pragma once

#include "Foundation/Types.h"

#include <array>
#include <string>

namespace Carrotus::Jazz1
{
	/** Who is played: the first game's own hero, or one of the second game's in his place. */
	enum class EHero : uint8
	{
		Jazz,
		Spaz,
		Lori,
		/** Jazz as the second game has him. */
		SecondJazz,
	};

	/** Who plays at one screen, player by player. */
	struct FParty
	{
		static constexpr int32 Most = 4;

		FParty(EHero Alone = EHero::Jazz) : Heroes{Alone} {}

		EHero& Of(int32 Player) { return Heroes[static_cast<std::size_t>(Player)]; }
		EHero Of(int32 Player) const { return Heroes[static_cast<std::size_t>(Player)]; }

		int32 Count = 1;
		std::array<EHero, Most> Heroes;
		/** Those of the player's own characters who play like these heroes, by their folders' names; none where one is empty. */
		std::array<std::string, Most> Own;

		friend bool operator==(const FParty&, const FParty&) = default;
	};
}
