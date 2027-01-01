#pragma once

#include "Foundation/Result.h"
#include "Jazz1/Play/Hero.h"
#include "Library/GameLibrary.h"

#include <map>
#include <memory>
#include <optional>
#include <string>

namespace Carrotus::Jazz2
{
	class FSetsColours;
	struct FCard;
	struct FFirstJazz;
	struct FLook;
}

namespace Carrotus::Mods
{
	struct FCharacter;
}

namespace Carrotus::Guests
{
	struct FSecondGameFiles;

	template <typename T>
	using TRead = TResult<std::shared_ptr<const T>>;

	/** Whose way one of the player's own characters goes in the first game's levels. */
	CARROTUSCORE_API Jazz1::EHero HeroOf(const Mods::FCharacter& Who);

	/** Both games as far as the first needs them for the second's heroes and its HUD. What several of those need is read once, for the first that asks. */
	class FGuestGames
	{
	public:
		/** The first game's own Jazz is a guest too where there is a copy of that game. */
		CARROTUSCORE_API explicit FGuestGames(FInstalledEdition InSecondGame, std::optional<FInstalledEdition> InFirstGame = std::nullopt);

		TRead<FSecondGameFiles> SecondGame();
		/** The first game's Jazz as the second has him, but painted in the numbers he has at home; or one of the player's own characters who plays like him. */
		TRead<Jazz2::FFirstJazz> FirstJazz(const Mods::FCharacter* Who = nullptr);
		/** How one of the player's own characters who plays like a hero of the second game looks and sounds, and what that game's menus show of it. */
		TRead<Jazz2::FLook> LookOf(const Mods::FCharacter& Who);
		TRead<Jazz2::FCard> CardOf(const Mods::FCharacter& Who);

		bool HasFirstGame() const { return FirstEdition.has_value(); }
		const FInstalledEdition& SecondInstalled() const { return SecondEdition; }

	private:
		TRead<Jazz2::FSetsColours> ColoursOfSets();

		FInstalledEdition SecondEdition;
		std::optional<FInstalledEdition> FirstEdition;
		std::shared_ptr<const FSecondGameFiles> Files;
		std::shared_ptr<const Jazz2::FSetsColours> SetsColours;
		/** By their folders' names; the game's own Jazz by none. */
		std::map<std::string, std::shared_ptr<const Jazz2::FFirstJazz>> Jazzes;
		std::map<std::string, std::shared_ptr<const Jazz2::FLook>> Looks;
	};
}
