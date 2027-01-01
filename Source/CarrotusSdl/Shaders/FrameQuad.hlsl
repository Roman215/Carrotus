// The rectangles of a game's frame (FrameQuadRules.ush).

#include "SdlBindings.hlsli"

#define PIXEL_TEXTURES 2
SDL_PIXEL_TEXTURE(float4, Sheet, 0);
#include "FrameCommon.hlsli"

// As FQuadConstants has them.
cbuffer FParameters : register(b0, SDL_UNIFORMS)
{
	int2 Corner;
	float2 PerTargetPixel;
	int2 DisplayPixels;
	uint FirstQuad;
	// The colours of a sky's rows go over into each other.
	uint bSmoothsRows;
	// The part of Behind that may be looked at.
	int4 SeenThrough;
};

// Three to a quad: its box; its place in the sheet, the step across and the ink; its mask's place in the sheet, then its colour
// set, the quarters that are put down and that stay, and those that shine; and how many pixels of the display one of the sheet's covers.
SDL_VERTEX_BUFFER(int4, Quads, 0);

// For what is seen bent: the picture so far.
SDL_PIXEL_TEXTURE(float4, Behind, 1);

#include "FrameQuadRules.ush"
