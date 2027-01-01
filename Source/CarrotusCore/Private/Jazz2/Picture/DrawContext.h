#pragma once

#include "Jazz2/Picture/PictureColours.h"
#include "Jazz2/Picture/PlayImages.h"
#include "Jazz2/Play/PlayWorld.h"
#include "Presentation/Frame.h"

#include <vector>

namespace Carrotus::Jazz2
{
	/** A letter that was written, but is still to be drawn: menus let theirs fly in. */
	struct FWrittenLetter
	{
		/** Its picture among all that are loaded. */
		int32 Number = 0;
		/** Where its picture's corner is to be, in pixels of the frame. */
		int32 X = 0;
		int32 Y = 0;
		/** How many numbers further on its colours are. */
		int32 Colour = 0;
		/** What is grey is this many 32nds as bright, and 0 stands for what is not. */
		int32 Grey = 0;
		uint32 Key = 0;

		/** As bright as a text that cannot be chosen. */
		static constexpr int32 GreyText = 20;
	};

	/** A part of a frame, and what pictures are put into it with. */
	struct FDrawContext
	{
		const FAnimationBank& Bank;
		FPlayImages& Images;
		FPictureColours& Colours;
		FFrame& Frame;
		FBox Window;
		/** The number of its first layer; what is drawn names a layer from there on. */
		int32 FirstLayer = 0;
		/** Takes the letters that are written on the screen in place of the frame. */
		std::vector<FWrittenLetter>* Written = nullptr;

		FFrameView& View() const { return Frame.Views.back(); }
		uint8 LayerOf(int32 InView) const { return static_cast<uint8>(FirstLayer + InView); }

		FFrameItem& Add(int32 InView, const FSheetPicture& Picture) const
		{
			FFrameItem& Item = Frame.Items.emplace_back();
			Item.Layer = LayerOf(InView);
			Item.Image = Picture.Image;
			Item.Ink = Picture.Ink;
			return Item;
		}

		/** A box of one colour. */
		FFrameItem& AddFill(int32 InView, FInk Ink, int32 Width, int32 Height) const
		{
			FFrameItem& Item = Frame.Items.emplace_back();
			Item.Kind = EFrameItem::Fill;
			Item.Layer = LayerOf(InView);
			Item.Ink = Ink;
			Item.Source = {0, 0, Width, Height};
			return Item;
		}
	};
}
