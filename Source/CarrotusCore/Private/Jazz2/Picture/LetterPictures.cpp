#include "Jazz2/Picture/LetterPictures.h"
#include "Jazz2/Picture/ViewContext.h"
#include "Jazz2/Play/StepContext.h"

#include <algorithm>

namespace Carrotus::Jazz2
{
	namespace
	{
		constexpr char ColoursOnce = '#';
		constexpr char NextColour = '|';
		constexpr char NextLine = '@';
		/** Letters hang from a line this far above the place they are given. */
		constexpr int32 LineAbove = 10;
		constexpr int32 SpaceWidth = 7;
		constexpr int32 WideSpaceWidth = 15;
		constexpr int32 WavingSpaceWidth = 16;

		/** How far letters stand apart: a mark and a digit in the text bring them together by as many pixels. */
		class FSpacing
		{
		public:
			int32 Between = 1;

			/** Whether the letter at a place is such a mark; if so the place goes on to its digit. */
			bool Reads(std::string_view Text, std::size_t& Place)
			{
				constexpr char Mark = '\xa7';
				if (Text[Place] != Mark || Place + 1 >= Text.size() || Text[Place + 1] < '0' || Text[Place + 1] > '9')
				{
					return false;
				}
				++Place;
				Between = '0' - Text[Place];
				return true;
			}
		};

		/** Letters are coloured by numbers further on in the level's colours, eight at a time, from the sixth row before to the second after. */
		int32 ColourAfter(int32 Colour)
		{
			constexpr int32 First = -0x30;
			constexpr int32 Last = 0x10;
			const int32 Next = Colour + 8;
			return Next > Last ? First : Next == -8 ? 0 : Next;
		}

		int32 AnimationOf(const FAnimationBank& Bank, EFont Font)
		{
			const bool bOfMenu = Font >= EFont::MenuLarge;
			return Bank.First(bOfMenu ? AnimationSet::MenuFont : AnimationSet::Font) + static_cast<int32>(Font) - (bOfMenu ? static_cast<int32>(EFont::MenuLarge) : 0);
		}
	}

	FLetters::FLetters(const FDrawContext& InC, EFont Font, uint32 InKey)
		: C(InC)
		, bOfMenu(Font >= EFont::MenuLarge)
		, FirstFrame(InC.Bank.Animation(AnimationOf(InC.Bank, Font)).FirstFrame)
		, CirclingSpaceWidth(Font == EFont::Large || Font == EFont::MenuSmall ? SpaceWidth : WideSpaceWidth)
		, Key(InKey)
	{
	}

	int32 FLetters::NextOnItsOwn(int32 Colour) const
	{
		constexpr int32 MenuStep = 0x10;
		constexpr int32 LastOfMenu = 0x60;
		return !bOfMenu ? ColourAfter(Colour) : Colour < LastOfMenu ? Colour + MenuStep : 0;
	}

	const FLoadedFrame* FLetters::PictureOf(uint8 Letter) const
	{
		if (Letter <= ' ')
		{
			return nullptr;
		}
		const FLoadedFrame& Frame = C.Bank.Drawn(NumberOf(Letter));
		return Frame.Width != 0 ? &Frame : nullptr;
	}

	int32 FLetters::WidthOf(std::string_view Text) const
	{
		FSpacing Spacing;
		int32 Width = 0;
		for (std::size_t Place = 0; Place < Text.size(); ++Place)
		{
			if (!Spacing.Reads(Text, Place) && Text[Place] != NextColour)
			{
				const FLoadedFrame* const Frame = PictureOf(static_cast<uint8>(Text[Place]));
				Width += (Frame != nullptr ? Frame->Width : SpaceWidth) + Spacing.Between;
			}
		}
		return Width;
	}

	int32 FLetters::WidthOfWaving(std::string_view Text) const
	{
		int32 Width = 0;
		for (const char Each : Text)
		{
			const FLoadedFrame* const Frame = PictureOf(static_cast<uint8>(Each));
			Width += Frame != nullptr ? Frame->Width : WavingSpaceWidth;
		}
		return Width;
	}

	int32 FLetters::WidthOfCircling(std::string_view Text) const
	{
		FSpacing Spacing;
		int32 Widest = 0;
		int32 Width = 0;
		for (std::size_t Place = 0; Place < Text.size(); ++Place)
		{
			if (Spacing.Reads(Text, Place) || Text[Place] == ColoursOnce)
			{
				continue;
			}
			if (Text[Place] == NextLine)
			{
				Width = 0;
				continue;
			}
			const FLoadedFrame* const Frame = PictureOf(static_cast<uint8>(Text[Place]));
			Width += (Frame != nullptr ? Frame->Width : CirclingSpaceWidth) + Spacing.Between;
			Widest = std::max(Widest, Width);
		}
		return Widest;
	}

	int32 FLetters::StartOf(FTextPlace Place, int32 Width) const
	{
		switch (Place.From)
		{
		case FTextPlace::EFrom::Middle:
			return C.Window.Width / 2 - Width / 2 + Place.X;
		case FTextPlace::EFrom::Right:
			return C.Window.Width - Width - Place.X;
		default:
			return Place.X;
		}
	}

	void InkLetter(const FDrawContext& C, FFrameItem& Item, int32 Colour, int32 Grey)
	{
		if (Grey != 0 || Colour != 0)
		{
			Item.Ink.Colours = Grey != 0 ? C.Colours.Find(EColours::Lit, Grey) : C.Colours.Find(EColours::Further, Colour);
		}
	}

	void FLetters::Put(const FOrigin& Origin, uint8 Letter, int32 X, int32 Y, int32 Colour, std::size_t Index) const
	{
		const int32 Number = NumberOf(Letter);
		const FLoadedFrame& Frame = C.Bank.Drawn(Number);
		const uint32 LetterKey = Key != 0 ? Key + static_cast<uint32>(Index & 0xff) : 0;
		if (C.Written != nullptr && Origin.Layer == ViewLayer::Screen)
		{
			C.Written->push_back({Number, C.Window.X + Origin.X / Pixel + X + Frame.Hot.X, C.Window.Y + Origin.Y / Pixel + Y + Frame.Hot.Y - LineAbove, Colour, Origin.Grey, LetterKey});
			return;
		}
		FFrameItem& Item = C.Add(Origin.Layer, C.Images.Sprite(Number));
		Item.X = Origin.X;
		Item.Y = Origin.Y;
		Item.OffsetX = X + Frame.Hot.X;
		Item.OffsetY = Y + Frame.Hot.Y - LineAbove;
		Item.bFromCorner = Origin.bFromCorner;
		Item.Key = LetterKey;
		InkLetter(C, Item, Colour, Origin.Grey);
	}

	void FLetters::WriteFrom(const FOrigin& Origin, std::string_view Text) const
	{
		FSpacing Spacing;
		int32 X = 0;
		int32 Colour = Origin.Colour;
		bool bColoured = false;
		// The mark at a text's start says that a menu colours all its letters.
		for (std::size_t Place = Text.starts_with(ColoursOnce) && !Origin.bMarkIsLetter ? 1 : 0; Place < Text.size(); ++Place)
		{
			if (Spacing.Reads(Text, Place))
			{
				continue;
			}
			if (Text[Place] == NextColour)
			{
				Colour = ColourAfter(bColoured ? Colour : 0x10);
				bColoured = true;
				continue;
			}
			const auto Letter = static_cast<uint8>(Text[Place]);
			const FLoadedFrame* const Frame = PictureOf(Letter);
			if (Frame != nullptr)
			{
				Put(Origin, Letter, X, 0, Colour, Place);
			}
			X += (Frame != nullptr ? Frame->Width : SpaceWidth) + Spacing.Between;
		}
	}

	void FLetters::Write(FTextPlace Place, std::string_view Text) const
	{
		WriteFrom({ViewLayer::Screen, StartOf(Place, WidthOf(Text)) * Pixel, Place.Y * Pixel, false}, Text);
	}

	void FLetters::WriteGrey(FTextPlace Place, std::string_view Text) const
	{
		WriteFrom({ViewLayer::Screen, StartOf(Place, WidthOf(Text)) * Pixel, Place.Y * Pixel, false, FWrittenLetter::GreyText}, Text);
	}

	void FLetters::WriteColoured(FTextPlace Place, int32 Colour, std::string_view Text) const
	{
		WriteFrom({ViewLayer::Screen, StartOf(Place, WidthOf(Text)) * Pixel, Place.Y * Pixel, false, 0, Colour, true}, Text);
	}

	void FLetters::WriteAt(int32 X, int32 Y, std::string_view Text) const
	{
		WriteFrom({ViewLayer::Things, X, Y, true}, Text);
	}

	void FLetters::WriteBefore(int32 Right, int32 Y, std::string_view Text) const
	{
		int32 X = 0;
		for (std::size_t Place = Text.size(); Place > 0; --Place)
		{
			const auto Letter = static_cast<uint8>(Text[Place - 1]);
			const FLoadedFrame* const Frame = PictureOf(Letter);
			X -= (Frame != nullptr ? Frame->Width : SpaceWidth) + 1;
			if (Frame != nullptr)
			{
				Put({ViewLayer::Screen, Right * Pixel, Y * Pixel, false}, Letter, X, 0, 0, Place);
			}
		}
	}

	void FLetters::WriteWaving(FTextPlace Place, int32 Angle, int32 Calm, std::string_view Text) const
	{
		int32 X = StartOf(Place, WidthOfWaving(Text));
		for (std::size_t Index = 0; Index < Text.size(); ++Index)
		{
			const auto Letter = static_cast<uint8>(Text[Index]);
			const FLoadedFrame* const Frame = PictureOf(Letter);
			if (Frame != nullptr)
			{
				Put({ViewLayer::Screen, X * Pixel, (Place.Y + Sine(Angle) / Calm) * Pixel, false}, Letter, 0, 0, 0, Index);
			}
			X += Frame != nullptr ? Frame->Width : WavingSpaceWidth;
			Angle += (Letter - ' ') * 8;
		}
	}

	void FLetters::WriteCircling(FTextPlace Place, int32 Angle, int32 Calm, std::string_view Text) const
	{
		constexpr int32 LineHeight = 20;
		constexpr int32 RightMargin = 8;
		const int32 Start = StartOf(Place, WidthOfCircling(Text)) - (Place.From == FTextPlace::EFrom::Right ? RightMargin : 0);
		FSpacing Spacing;
		int32 AngleX = Angle;
		int32 AngleY = Angle;
		int32 X = Start;
		int32 Y = Place.Y;
		int32 Colour = 0;
		bool bColoured = false;
		for (std::size_t Index = 0; Index < Text.size(); ++Index)
		{
			const auto Letter = static_cast<uint8>(Text[Index]);
			if (Spacing.Reads(Text, Index))
			{
			}
			else if (Text[Index] == NextLine)
			{
				X = Start;
				Y += LineHeight;
			}
			else if (Text[Index] == ColoursOnce)
			{
				bColoured = true;
			}
			else
			{
				const FLoadedFrame* const Frame = PictureOf(Letter);
				Colour = bColoured && Letter > ' ' ? NextOnItsOwn(Colour) : Colour;
				if (Frame != nullptr)
				{
					Put({ViewLayer::Screen, (X + Cosine(AngleX) / Calm) * Pixel, (Y + Sine(AngleY) / Calm) * Pixel, false}, Letter, 0, 0, Colour, Index);
				}
				X += (Frame != nullptr ? Frame->Width : CirclingSpaceWidth) + Spacing.Between;
			}
			AngleX += (Letter - ' ') * 0x10;
			AngleY += (Letter - ' ') * 8;
		}
	}

	std::string Filled(std::string_view Text, std::initializer_list<int32> Numbers)
	{
		const auto IsDigit = [&Text](std::size_t Place) { return Place < Text.size() && Text[Place] >= '0' && Text[Place] <= '9'; };
		std::string Made;
		const int32* Next = Numbers.begin();
		for (std::size_t Place = 0; Place < Text.size(); ++Place)
		{
			if (Text[Place] != '%')
			{
				Made += Text[Place];
				continue;
			}
			++Place;
			const char Before = IsDigit(Place) && Text[Place] == '0' ? '0' : ' ';
			std::size_t Width = 0;
			for (; IsDigit(Place); ++Place)
			{
				Width = Width * 10 + static_cast<std::size_t>(Text[Place] - '0');
			}
			if (Next != Numbers.end())
			{
				const std::string Number = std::to_string(*Next++);
				Made.append(std::max(Width, Number.size()) - Number.size(), Before);
				Made += Number;
			}
		}
		return Made;
	}
}
