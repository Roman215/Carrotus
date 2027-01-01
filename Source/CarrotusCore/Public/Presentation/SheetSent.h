#pragma once

#include "Presentation/ImageSheet.h"

#include <optional>
#include <vector>

namespace Carrotus
{
	/** How much of a game's sheet a graphics card has, and so what of it still has to go there. */
	class FSheetSent
	{
	public:
		struct FNews
		{
			/** The card has nothing of this sheet: all of it goes there. */
			bool bIsAnother = false;
			/** Else the parts that have other pixels now. */
			std::vector<FImageSheet::FPlace> Places;
		};

		/** What the card lacks, which it has from here on. Another number stands for another sheet. */
		CARROTUSCORE_API FNews Take(const FImageSheet& Sheet, uint32 Number);

	private:
		std::optional<uint32> Latest;
		int32 Rows = 0;
		int32 Images = 0;
		uint32 Replaced = 0;
		uint32 Asides = 0;
	};
}
