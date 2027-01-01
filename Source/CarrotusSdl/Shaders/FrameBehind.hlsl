// What lies flat behind all that is drawn in a view of a game's frame (FrameBehindRules.ush).

#include "SdlBindings.hlsli"

#define PIXEL_TEXTURES 1
SDL_PIXEL_TEXTURE(float4, Sheet, 0);
#include "FrameCommon.hlsli"
#include "FrameViewParameters.hlsli"

// To a row of the game's pixels: where it begins in the picture, across and down, the step to the next pixel, and how many of 63
// parts of its colour are left.
SDL_PIXEL_BUFFER(int4, GroundRows, 1, PIXEL_TEXTURES);

#include "FrameBehindRules.ush"
