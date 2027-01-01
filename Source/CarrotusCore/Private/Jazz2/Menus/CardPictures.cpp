#include "CardPictures.h"

#include "ScaledPictures.h"

#include <algorithm>

namespace Carrotus::Jazz2
{
	namespace
	{
		FColourSet InLight(FColourSet Colours, int32 Light)
		{
			for (FColour& Colour : Colours)
			{
				std::ranges::transform(Colour, Colour.begin(), [Light](uint8 Part) { return static_cast<uint8>(Part * Light / FullLightOfCard); });
			}
			return Colours;
		}
	}

	FFrameItem* ShowCard(const FDrawContext& C, const FCard& Card, const FCard::FShown& Shown, int32 Number, int32 X, int32 Y, int32 Zoom, int32 Light)
	{
		FFrameItem* const Item = ShowScaled(C, Shown.Pictures[static_cast<std::size_t>(Number)], X, Y, Zoom);
		if (Item != nullptr)
		{
			Item->Ink.Colours = C.Colours.FindOther(InLight(Card.ColoursOf(Shown), Light));
		}
		return Item;
	}

	void ShowFigure(const FDrawContext& C, const FCard& Card, uint32 Worn, int32 X, int32 Y, int32 Zoom)
	{
		if (FFrameItem* const Item = ShowScaled(C, Card.Figure, X, Y, Zoom))
		{
			Item->Ink.Colours = C.Colours.FindOther(Card.AsWorn(Worn));
		}
	}

	void ShowCardName(FMenuStage& Stage, const FCard& Card, int32 X, int32 Y, int32 Zoom, int32 Dark, int32 Room)
	{
		if (const std::size_t Count = Card.NamePictures.Pictures.size(); Count > 0)
		{
			ShowCard(Stage.OnPage(), Card, Card.NamePictures, std::min(Dark, static_cast<int32>(Count) - 1), X, Y, Zoom);
			return;
		}
		const auto WidthIn = [&](EFont Font, const std::string& Text) { return FLetters(Stage.OnPage(), Font).WidthOf(Text); };
		std::string Name = Card.Name;
		const EFont Font = WidthIn(EFont::MenuLarge, Name) <= Room ? EFont::MenuLarge : EFont::MenuSmall;
		while (Name.size() > 1 && WidthIn(Font, Name) > Room)
		{
			Name.pop_back();
		}
		const FTextPlace Place = FTextPlace::Middle(X - Stage.Width() / 2, Y);
		if (Dark == 0)
		{
			Stage.Write(Place, "#" + Name, Font);
		}
		else
		{
			Stage.WriteGrey(Place, Name, Font);
		}
	}
}
