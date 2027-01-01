#pragma once

#include "Jazz1/Formats/Scene.h"

namespace Carrotus::Jazz1
{
	/** Draws a frame of an animation over the picture on the screen, which is as wide as the original's. */
	void DrawSceneFrame(ESceneFrameCoding Coding, std::span<const uint8> Code, std::span<uint8> Screen);
}
