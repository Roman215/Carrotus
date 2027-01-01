#include "FirstGreeting.h"

#include "Jazz1/Picture/WordLayout.h"
#include "Jazz1/Play/Panel.h"

namespace Carrotus::Guests
{
	FFirstGreeting::FFirstGreeting(const Jazz1::FSpriteSet& Sprites, std::string_view Text)
	{
		int32 X = Jazz1::StartOfCentred(Sprites, Text);
		for (const char Character : Text)
		{
			const int32 Letter = Jazz1::LetterOf(Character);
			if (Letter != Jazz1::NoLetter)
			{
				Letters.push_back({Sprites.Sprites[static_cast<std::size_t>(Letter)], X, {}});
			}
			X += Jazz1::LetterWidth(Sprites, Letter);
		}
	}

	void FFirstGreeting::PutOn(FImageSheet& Sheet)
	{
		for (FLetter& Letter : Letters)
		{
			Letter.Image = Jazz1::AddSprite(Sheet, Letter.Sprite);
		}
	}

	void FFirstGreeting::Step(bool bOddStep)
	{
		Jazz1::Pass(Message, bOddStep);
	}

	void FFirstGreeting::Show(uint8 Colours, std::vector<FFrameItem>& Items) const
	{
		// The first game can draw no part of a letter: a word is gone as soon as it reaches the picture's top.
		if (Message.Y < 0)
		{
			return;
		}
		constexpr uint32 FirstKey = 0x10000;
		for (std::size_t Index = 0; Index < Letters.size(); ++Index)
		{
			const FLetter& Letter = Letters[Index];
			FFrameItem& Item = Items.emplace_back();
			Item.Key = FirstKey + static_cast<uint32>(Index);
			Item.Image = Letter.Image.Image;
			Item.Ink = FInk::Clearing(Letter.Image.Clear);
			Item.Ink.Colours = Colours;
			Item.X = Letter.X;
			Item.Y = Message.Y;
			Item.OffsetX = Letter.Image.Box.X;
			Item.OffsetY = Letter.Image.Box.Y;
		}
	}
}
