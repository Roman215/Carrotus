// The water and the light the pictures of a frame's views go through (FrameViewRules.ush).

#include "SdlBindings.hlsli"

#define PIXEL_TEXTURES 2
SDL_PIXEL_TEXTURE(float4, Sheet, 2);
#include "FrameCommon.hlsli"
#include "FrameViewParameters.hlsli"

SDL_PIXEL_TEXTURE(float4, Picture, 0);
SDL_PIXEL_TEXTURE(float4, PicturePlaces, 1);

// To a row of the game's pixels, the places of the wave it begins at: aside in the lowest byte, down in the next.
SDL_PIXEL_BUFFER(uint, WaterRows, 1, PIXEL_TEXTURES);
SDL_PIXEL_BUFFER(int, WaterWave, 2, PIXEL_TEXTURES);
// Row by row, as many to a row as the view has cells and one more.
SDL_PIXEL_BUFFER(uint, LightCorners, 3, PIXEL_TEXTURES);

#include "FrameViewRules.ush"
