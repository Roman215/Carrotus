// What a player can have done to a finished picture (FrameLookRules.ush).

#include "SdlBindings.hlsli"

#define PIXEL_TEXTURES 5
SDL_PIXEL_TEXTURE(float4, Sheet, 5);
#include "FrameCommon.hlsli"

// As FLookConstants has them.
cbuffer FParameters : register(b0, SDL_UNIFORMS)
{
	// The size of the picture, and where it begins in the target.
	int4 Window;
	// How large the pixels are of what lies over the level in others than its own: of one size, and of another.
	int4 OwnPixels;
	float2 PerTargetPixel;
	int2 DisplayPixels;
	// The middles of the first and the last pixel a pass may look at, and how far apart the places are that it looks at, in one direction.
	float4 GlowBounds;
	float2 GlowStep;
	float2 PerGlowPixel;
	float2 PerPicturePixel;
	float2 PerLightPixel;
	// 0 where nothing shines or it is not to be seen.
	float GlowStrength;
	float LightStrength;
	// Lines a tube draws for a row of the game; 0 for a picture without one.
	int TubeLines;
};

SDL_PIXEL_TEXTURE(float4, Picture, 0);
// Where in its pixel of the game each pixel of the picture lies, and how far in front: PlaceInPixel. Whatever moves by less than a pixel of
// the game has a grid of its own.
SDL_PIXEL_TEXTURE(float4, Places, 1);
SDL_PIXEL_TEXTURE(float4, Glow, 2);
SDL_PIXEL_TEXTURE(float4, WideGlow, 3);
// How bright it is around what shines, far from it as well, and in no way cut off where it is brightest.
SDL_PIXEL_TEXTURE(float4, Light, 4);

// What a texture holds between its pixels.
#define SMOOTH_AT(Texture, Place) Texture.SampleLevel(Texture##Sampler, Place, 0)

#include "FrameLookRules.ush"
