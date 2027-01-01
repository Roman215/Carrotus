#pragma once

#include "Jazz1/Picture/PlayColours.h"
#include "Jazz1/Play/Annex.h"
#include "Presentation/Frame.h"

#include <vector>

namespace Carrotus
{
	class FImageSheet;
}

namespace Carrotus::Jazz1
{
	class FPlayerColours;
	struct FPictureContext;

	/** Puts what a view shows of the second game's things into its frame, with as many sets of colours as they have there. */
	class FAnnexPicture
	{
	public:
		/** Their pictures are on the sheet already, which has room set aside for those of a step. Players has what glass shows of colours like theirs. */
		void Set(const FLevel& Level, const FPlayState& State, IAnnex* NewAnnex, FImageSheet* NewSheet, const FPlayerColours& Players);

		template <typename TDo>
		void ForEach(TDo Do)
		{
			if (Annex != nullptr)
			{
				Do(Dry);
				Do(Wet);
			}
		}

		/** A new frame has none of them yet. */
		void Clear() { Sets.clear(); }
		/** The colours of the frame that was drawn last have changed: puts in again what it had. */
		void ShowIn(FFrame& Frame) const;
		void Show(const FPictureContext& C);

	private:
		/** The frame's number for one of the annex's sets. */
		uint8 Find(FFrame& Frame, uint8 Set);
		/** With the first comes what glass shows of them all. */
		void Add(FFrame& Frame, uint8 Set, bool bIsFirst) const;
		std::size_t SetsOfOne() const { return bHasWater ? 2 : 1; }

		IAnnex* Annex = nullptr;
		FImageSheet* Sheet = nullptr;
		const FPlayerColours* OfPlayers = nullptr;
		bool bHasWater = false;
		FPlayColours Dry;
		FPlayColours Wet;
		struct FInFrame
		{
			uint8 Set = 0;
			uint8 Number = 0;
		};
		std::vector<FInFrame> Sets;
	};
}
