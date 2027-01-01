#pragma once

#include "CoreMinimal.h"
#include "Presentation/FrameForCard.h"
#include "RHIFwd.h"

/** The core's numbers as the card's programs are given them here. */
inline FIntPoint ToEngine(const Carrotus::FInts2& Numbers) { return FIntPoint(Numbers[0], Numbers[1]); }
inline FIntVector ToEngine(const Carrotus::FInts3& Numbers) { return FIntVector(Numbers[0], Numbers[1], Numbers[2]); }
inline FVector2f ToEngine(const Carrotus::FFloats2& Numbers) { return FVector2f(Numbers[0], Numbers[1]); }
inline FVector4f ToEngine(const Carrotus::FFloats4& Numbers) { return FVector4f(Numbers[0], Numbers[1], Numbers[2], Numbers[3]); }
inline FIntVector4 ToEngine(const Carrotus::FBox& Box) { return FIntVector4(Box.X, Box.Y, Box.Width, Box.Height); }
inline FIntPoint ToEngine(Carrotus::FPixelScale Scale) { return FIntPoint(Scale.X, Scale.Y); }

/** Draws a frame in the middle of a target, black around it. On the render thread. */
void DrawFrameOnCard(FRHICommandListImmediate& RHICmdList, const Carrotus::FFrameForCard& Frame, FRHITexture* Sheet, FRHITexture* Target);
