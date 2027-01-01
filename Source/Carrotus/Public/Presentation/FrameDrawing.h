#pragma once

#include "CoreMinimal.h"
#include "Presentation/FrameLayout.h"
#include "Presentation/FrameShown.h"
#include "Presentation/SheetSent.h"
#include "Templates/SharedPointer.h"

class FRenderTarget;
struct FSheetOnCard;

/** Draws games' frames on the graphics card, pixel for pixel as the core's raster does. Used on the game thread. */
class CARROTUS_API FFrameDrawing
{
public:
	FFrameDrawing();
	~FFrameDrawing();

	/** Draws the frame in the middle of a target, which is black where the frame does not reach. */
	void Draw(const Carrotus::FFrameShown& Shown, Carrotus::FPixelScale Scale, FRenderTarget& Target);

private:
	/** Brings the card's sheet up to date: all of another one, or the images that are new since the last frame. */
	void SendSheet(const Carrotus::FImageSheet& Sheet, uint32 Number);

	Carrotus::FFrameLayout Layout;
	/** The sheet as a texture, made and read on the render thread. */
	TSharedRef<FSheetOnCard, ESPMode::ThreadSafe> Card;
	Carrotus::FSheetSent Sent;
};
