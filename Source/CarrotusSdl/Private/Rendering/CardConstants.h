#pragma once

#include "Presentation/FrameForCard.h"

namespace Carrotus::Sdl
{
	// What the shaders are told with each pass, laid out as their files have it: nothing goes over the end of sixteen bytes.

	/** FrameQuad.hlsl's. */
	struct FQuadConstants
	{
		FInts2 Corner{};
		FFloats2 PerTargetPixel{};
		FInts2 DisplayPixels{};
		uint32 FirstQuad = 0;
		uint32 bSmoothsRows = 0;
		FInts4 SeenThrough{};
	};
	static_assert(sizeof(FQuadConstants) == 48);

	/** FrameViewParameters.hlsli's. */
	struct FViewConstants
	{
		FInts4 View{};
		FFloats2 PerTargetPixel{};
		FInts2 DisplayPixels{};

		FInts2 PictureCorner{};
		int32 WaterSurface = 0;
		uint32 WaterColours = 0;

		FInts2 GroundPlace{};
		FFloats2 GroundMiddle{};
		FInts3 GroundFar{};
		int32 LightAcross = 0;
		FFloats2 GroundSeenAt{};
		float GroundSway = 0.0f;

		float FloorHorizon = 0.0f;
		FInts2 FloorMap{};
		int32 FloorKnown = 0;
		int32 FloorEvery = 1;
		FInts3 FloorTiles{};
		float FloorUnused = 0.0f;
		FFloats2 FloorPlace{};
		FFloats2 FloorSeenAt{};
		FFloats2 FloorAhead{};
		FFloats2 FloorAside{};
		FFloats4 FloorShadow{};

		FInts2 BackdropPlace{};
		FInts2 BackdropStep{};
	};
	static_assert(sizeof(FViewConstants) == 192);

	/** FrameLook.hlsl's. */
	struct FLookConstants
	{
		FInts4 Window{};
		FInts4 OwnPixels{};
		FFloats2 PerTargetPixel{};
		FInts2 DisplayPixels{};
		FFloats4 GlowBounds{};
		FFloats2 GlowStep{};
		FFloats2 PerGlowPixel{};
		FFloats2 PerPicturePixel{};
		FFloats2 PerLightPixel{};
		float GlowStrength = 0.0f;
		float LightStrength = 0.0f;
		int32 TubeLines = 0;
		int32 Unused = 0;
	};
	static_assert(sizeof(FLookConstants) == 112);

	inline FFloats2 PerPixelOf(int32 Width, int32 Height) { return {1.0f / static_cast<float>(Width), 1.0f / static_cast<float>(Height)}; }
	/** The shaders count a target from its middle, one to each side. */
	inline FFloats2 PerTargetPixelOf(int32 Width, int32 Height) { return {2.0f / static_cast<float>(Width), 2.0f / static_cast<float>(Height)}; }
}
