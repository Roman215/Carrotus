#pragma once

#include "CoreMinimal.h"
#include "Presentation/FrameDrawing.h"

class UTextureRenderTarget2D;

/** A frame as the card draws it, read back. */
TArray<FColor> DrawOnCard(FFrameDrawing& Drawing, const Carrotus::FFrameShown& Shown, Carrotus::FPixelScale Scale, UTextureRenderTarget2D& Target);

/** The same by the core's raster, in the middle of a target of that size. */
TArray<FColor> DrawByCore(const Carrotus::FFrameShown& Shown, Carrotus::FPixelScale Scale, FIntPoint Size);
