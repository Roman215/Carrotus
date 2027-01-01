#pragma once

#include "Jazz1/Picture/PlayImages.h"

#include <string_view>
#include <vector>

namespace Carrotus::Guests
{
	/** What the first game says as a level begins, in its own letters and at its own pace, for a level of the second. */
	class FFirstGreeting
	{
	public:
		FFirstGreeting(const Jazz1::FSpriteSet& Sprites, std::string_view Text);

		void PutOn(FImageSheet& Sheet);
		void Begin() { Message = Jazz1::FMessage::New(Jazz1::EMessage::GetReady); }
		void Leave() { Message.Y = Jazz1::FMessage::Gone; }
		void Step(bool bOddStep);
		/** From the upper left corner of the first game's screen, in a set of its colours. */
		void Show(uint8 Colours, std::vector<FFrameItem>& Items) const;

	private:
		struct FLetter
		{
			Jazz1::FSprite Sprite;
			int32 X = 0;
			Jazz1::FSpriteImage Image;
		};

		std::vector<FLetter> Letters;
		Jazz1::FMessage Message{Jazz1::EMessage::None, Jazz1::FMessage::Gone, 0};
	};
}
