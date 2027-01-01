// What all passes of a game's frame share, as SDL's GPU API binds it. Each file declares the colour numbers' Sheet first, in a slot of its
// own, and says how many textures come before the buffers of its pixel shaders.

#pragma once

#include "SdlBindings.hlsli"

// 256 to a set, red in the lowest byte.
SDL_PIXEL_BUFFER(uint, Colours, 0, PIXEL_TEXTURES);

uint SheetAt(int2 Place)
{
	return uint(Sheet.Load(int3(Place, 0)).r * 255.0 + 0.5);
}

// SDL reads no whole numbers from a texture: a place goes into four colours of a byte each.
#define PLACE_HELD float4
#define PLACE_AT(Texture, At) PlaceOfHeld(Texture.Load(int3(At, 0)))

float4 Held(uint Place)
{
	return float4(uint4(Place, Place >> 8, Place >> 16, Place >> 24) & 0xff) / 255.0;
}

uint PlaceOfHeld(float4 Its)
{
	const uint4 Bytes = uint4(Its * 255.0 + 0.5);
	return Bytes.x | Bytes.y << 8 | Bytes.z << 16 | Bytes.w << 24;
}
