#pragma once

#include "Mods/GamePicture.h"

#include <optional>
#include <span>
#include <string>

namespace Carrotus::Mods
{
	/** How pictures of a size that lie one after another in a game stand on their file. */
	struct FSheetShape
	{
		int32 CellWidth = 0;
		int32 CellHeight = 0;
		int32 Count = 1;
		int32 Across = 1;
	};

	/**
	 * All of them as one picture, whose changes go back to Pixels: those have to outlive it. The number ClearNumber shows what is behind; where there is
	 * none, nothing on the picture is clear.
	 */
	CARROTUSCORE_API FGamePicture SheetOf(std::string Name, const FSheetShape& Shape, std::span<uint8> Pixels, std::optional<uint8> ClearNumber = {});
	/** The same of pixels that are clear by themselves. */
	CARROTUSCORE_API FGamePicture SheetOf(std::string Name, const FSheetShape& Shape, std::span<int16> Pixels);
}
