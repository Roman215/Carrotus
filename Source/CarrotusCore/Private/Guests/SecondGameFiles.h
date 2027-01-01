#pragma once

#include "Foundation/Colour.h"
#include "Foundation/Result.h"
#include "Guests/GuestGames.h"
#include "Jazz1/Play/Hero.h"
#include "Jazz2/Formats/AnimationLibrary.h"
#include "Jazz2/Formats/LanguageFile.h"
#include "Jazz2/Formats/ProgramTables.h"
#include "Library/GameFolder.h"
#include "Library/GameLibrary.h"

#include <string_view>

namespace Carrotus::Guests
{
	/** What anything of the second game's needs to be shown in the first. */
	struct FSecondGameFiles
	{
		Jazz2::FProgramTables Tables;
		Jazz2::FAnimationLibrary Library;
		/** Those that figures are painted in, in the 64 shades of the first game's screen. */
		FColourSet Colours{};

		/** A set of its animations as it is with who wears a look, if anybody does. */
		TRead<Jazz2::FAnimationSet> SetWith(const Jazz2::FLook* Look, int32 Number) const;
		FColourSet ColoursWith(const Jazz2::FLook* Look) const;
	};

	/** The colours of its menus. */
	TResult<FColourSet> ReadMenuColours(const FGameFolder& SecondGame);
	/** As many shades as the first game's screen knows. */
	FColourSet InSixtyFourShades(FColourSet Colours);
	TResult<FSecondGameFiles> ReadSecondGame(const FInstalledEdition& SecondGame);
	/** All that it says in a language, by the name of its file; in English where that is empty or not there. */
	TResult<Jazz2::FLanguageFile> ReadWords(const FInstalledEdition& SecondGame, std::string_view Language);

	/** The second game's number for a hero. */
	int32 CharacterOf(Jazz1::EHero Hero);
}
