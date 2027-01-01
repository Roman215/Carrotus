#pragma once

#include "Jazz2/Mods/GameArt.h"

#include <string_view>
#include <vector>

namespace Carrotus::Jazz2
{
	/** What a game shows of its file of odds and ends: whole screens, the pattern behind the menus, and colours. */
	struct FScreenArt
	{
		struct FScreen
		{
			/** On files. */
			std::string_view Name;
			/** In the library. */
			std::string_view Entry;
			FScreenPicture Picture;
			FColourSet Own{};
		};

		struct FPattern
		{
			std::string_view Name;
			std::string_view Entry;
			/** Numbers below this show the smaller pattern behind it. */
			uint8 FirstOwn = 0;
			std::vector<uint8> Pixels;
		};

		struct FPalette
		{
			std::string_view Name;
			std::string_view Entry;
			FColourSet Colours{};
			FColourSet Own{};
		};

		std::vector<FScreen> Screens;
		std::vector<FPattern> Patterns;
		std::vector<FPalette> Palettes;

		/** All that can be read of it. */
		CARROTUSCORE_API static FScreenArt Read(const FDataLibrary& Data);
		/** Puts it in the place of what the library has. */
		CARROTUSCORE_API void PutInto(FDataLibrary& Data) const;
	};

	CARROTUSCORE_API FPictureList PicturesOf(FScreenArt& Art);
	CARROTUSCORE_API std::vector<Mods::FGamePalette> PalettesOf(FScreenArt& Art);
}
