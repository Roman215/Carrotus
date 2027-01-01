#pragma once

#include "Mods/GamePicture.h"

#include <algorithm>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace Carrotus::Mods
{
	/** A file of a kind that has no other form in the game: a sound, a song, words. */
	struct FContentFile
	{
		/** Within the game's folder, with its ending: "sounds/pickup.wav". */
		std::string Path;
		std::vector<uint8> Bytes;
	};

	/** Some of a game's content as its files show it. */
	struct FContent
	{
		std::vector<FGamePicture> Pictures;
		std::vector<FGamePalette> Palettes;
		std::vector<FContentFile> Others;
		/** What the palettes point into. */
		std::shared_ptr<const void> Behind;
	};

	/** Reads what belongs together, as the game has it. All of a game's are its whole content; they can be read by several threads at once. */
	using FContentPart = std::function<FContent()>;

	/** A part that ends with what it read: its pictures lead nowhere, and only what is in Behind is still there. */
	inline FContentPart OnlyToRead(FContentPart Part)
	{
		return [Part = std::move(Part)] {
			FContent Content = Part();
			std::ranges::for_each(Content.Pictures, [](FGamePicture& Picture) { Picture.Put = nullptr; });
			return Content;
		};
	}
}
