#pragma once

#include "GuestGround.h"
#include "Jazz1/Play/Annex.h"
#include "Jazz2/Picture/PictureColours.h"
#include "Jazz2/Picture/PlayImages.h"
#include "Jazz2/Picture/PlayPicture.h"
#include "Jazz2/Picture/ShieldPictures.h"

#include <vector>

namespace Carrotus::Guests
{
	/** Draws the second game's things as that game does, and makes them pictures of the first one's level. */
	class FAnnexPictures
	{
	public:
		/** Bank has the sets of the annex's own, in the same order, but may leave out pictures that are never drawn. Gems outlive this. */
		FAnnexPictures(Jazz2::FAnimationBank InBank, const FColourSet& Colours, std::span<const Jazz2::FGemColours> Gems);

		const FColourSet& Colours() const { return OwnColours; }
		FColourSet Painted(uint8 Set, const FColourSet& Seen) const { return Sets.With(Set, Seen); }

		void PutOn(FImageSheet& Sheet);
		void Show(FImageSheet& Sheet, const FGuestGround& Ground, const Jazz1::FAnnexView& View, std::vector<FFrameItem>& Items);

	private:
		/** False for what is not in sight, or has no room on the sheet. */
		bool MoveOver(FFrameItem& Item, FImageSheet& Sheet, const Jazz1::FAnnexView& View) const;

		Jazz2::FAnimationBank Bank;
		FColourSet OwnColours;
		Jazz2::FPlayImages Images;
		Jazz2::FPictureColours Sets;
		Jazz2::FShieldPictures Shields;
		Jazz2::FPlayArt Art;
		FFrame Frame;
		/** The level's sheet has the pictures in the same order, from here on. */
		int32 FirstOnSheet = 0;
	};
}
