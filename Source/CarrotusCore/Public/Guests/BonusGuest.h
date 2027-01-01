#pragma once

#include "Jazz1/Bonus/Bonus.h"
#include "Jazz1/Mods/HeroLook.h"
#include "Jazz1/Play/Hero.h"

#include <optional>

namespace Carrotus::Mods
{
	struct FCharacter;
	struct FGamePicture;
	enum class EPlaysLike : uint8;
}

namespace Carrotus
{
	/**
	 * Lets one of the second game's heroes run through a bonus stage in Jazz's place, with every step, turn and tumble he has there.
	 * For either game's Jazz the stage stays as it is.
	 */
	CARROTUSCORE_API void ShowInBonusStage(Jazz1::EHero Hero, Jazz1::FBonusWorld& World);
	/** The same for one of the player's own characters who plays like one of those: seen there where it brings a sheet of its own, and the hero where not. Folder is the first game's. */
	CARROTUSCORE_API void ShowInBonusStage(const Mods::FCharacter& Own, const FGameFolder& Folder, Jazz1::FBonusWorld& World);
	/** And for one who plays like the first game's Jazz: where it has no picture, his stays. */
	CARROTUSCORE_API void ShowInBonusStage(const Jazz1::FHeroLook& Look, Jazz1::FBonusWorld& World);

	/**
	 * What the sheet of a character who plays like a rabbit of the second game is painted over, "pictures/bonus": that one's pictures in the
	 * stages, each in the cell of its number. For Jazz they come from the first game: nothing where it is not there.
	 */
	CARROTUSCORE_API std::optional<Mods::FGamePicture> BonusSheetOf(Mods::EPlaysLike Base, const FGameFolder* FirstGame);
}
