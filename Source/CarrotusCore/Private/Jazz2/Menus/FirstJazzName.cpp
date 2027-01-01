#include "FirstJazzName.h"

#include "Jazz2/Play/StepContext.h"
#include "ScaledPictures.h"
#include "ZoomedLetters.h"

namespace Carrotus::Jazz2
{
	void ShowFirstJazzName(FMenuStage& Stage, int32 X, int32 Y, int32 Zoom, int32 Dark)
	{
		constexpr int32 PaintedJazz = 8;
		constexpr int32 LetterOne = '1' - ' ';
		constexpr int32 AsItIs = 0x100;
		/** The painted name is flat and green, from this number on into the dark, and stands on a darker side of this part of its height. */
		constexpr uint8 Brightest = 0x60;
		constexpr int32 DarkerEach = 3;
		constexpr uint8 OfSide = 0x6e;
		constexpr int32 SidePart = 7;
		const FDrawContext& C = Stage.OnScreen();
		const int32 Name = Stage.FrameOf(PaintedJazz, Dark);
		const FLoadedFrame& One = C.Bank.Drawn(Stage.FirstLetter() + LetterOne);
		// As large on the screen as the name and its side.
		const int32 NameWidth = C.Bank.Drawn(Name).Width * Stage.Height() / 480 * Zoom / AsPainted;
		const int32 NameHeight = C.Bank.Drawn(Name).Height * Stage.Height() / 400 * Zoom / AsPainted;
		const int32 Side = NameHeight / SidePart;
		const int32 LetterZoom = (NameHeight - Side) * AsItIs / One.Height;
		const int32 LetterWidth = One.Width * LetterZoom / AsItIs;
		// The letter is a plain stroke: any closer and it reads as the name's own.
		const int32 Gap = LetterWidth;
		ShowScaled(Stage.OnPage(), Name, X - (LetterWidth + Gap) / 2, Y, Zoom);
		const std::size_t Before = C.Frame.Items.size();
		DrawZoomedLetter(C, {.Number = Stage.FirstLetter() + LetterOne}, Stage.Left() + X + (NameWidth + Gap - LetterWidth) / 2, Y - NameHeight / 2, LetterZoom);
		if (C.Frame.Items.size() > Before)
		{
			FFrameItem& Shadow = C.Frame.Items[Before];
			FFrameItem& Face = C.Frame.Items.back();
			Face.Ink.Keep = 0;
			Face.Ink.Set = static_cast<uint8>(Brightest + Dark * DarkerEach);
			Shadow = Face;
			Shadow.Ink.Set = OfSide;
			Shadow.X += Side / 2 * Pixel;
			Shadow.Y += Side * Pixel;
		}
	}
}
