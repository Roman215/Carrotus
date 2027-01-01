#pragma once

#include "Foundation/Types.h"

#include <span>

namespace Carrotus::Editor
{
	/** The editor's own pictures. */
	struct FEditorArt
	{
		/** Red, green and blue of its first numbers. */
		std::span<const uint8> Colours;
		/** Rows of colour numbers in a zlib stream each: ASCII from the blank on, 16 to a row in cells of 8 by 10; and icons, 8 to a row. */
		std::span<const uint8> Letters;
		std::span<const uint8> Icons;
	};

	extern const FEditorArt EditorArt;
}
