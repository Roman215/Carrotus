#pragma once

#include "GuestGround.h"
#include "Jazz2/Picture/MadePictures.h"
#include "Jazz2/Picture/PlayImages.h"
#include "Jazz2/Play/Explosives.h"
#include "Presentation/Frame.h"

#include <vector>

namespace Carrotus::Guests
{
	/** Draws what the second game shows of a guest among the first one's pictures. */
	class FGuestPictures
	{
	public:
		/** Their white among the first game's pictures: its glass looks at the lower half of a number alone, which the second game's white shares with the darkest shades. */
		static constexpr uint8 White = 0x60;

		void PutOn(FImageSheet& Sheet, const Jazz2::FAnimationBank& Bank, bool bWithArms);
		void Show(const FGuestGround& Ground, std::vector<FFrameItem>& Items) const;

	private:
		bool ShowScaled(const Jazz2::FPicture& Picture, FFrameItem& Item) const;

		std::vector<Jazz2::FSheetPicture> Sprites;
		/** TNT in all the sizes it has while it hisses, of which 32 is as it is. */
		struct FSized
		{
			uint8 Size = 0;
			int32 Width = 0;
			int32 Height = 0;
			Jazz2::FMadePicture Made;
		};
		std::array<FSized, Jazz2::Blast::HissSteps> Hisses{};
	};
}
