// What the passes over a view of a game's frame are told, as FViewConstants has it.

#pragma once

cbuffer FParameters : register(b0, SDL_UNIFORMS)
{
	// The view's window in the target.
	int4 View;
	float2 PerTargetPixel;
	int2 DisplayPixels;

	// Where the view begins in the picture that goes through its water and light, and the first row of water from its top; none where it is not
	// above the view's end.
	int2 PictureCorner;
	int WaterSurface;
	uint WaterColours;

	int2 GroundPlace;
	// What lies under the middle of the view.
	float2 GroundMiddle;
	int3 GroundFar;
	// How many cells of light there are to a row, and one more; none where all of the view is fully lit.
	int LightAcross;
	// The column and row where the middle is seen, and how much all sways.
	float2 GroundSeenAt;
	float GroundSway;

	// As the core's FFrameFloor has them, with rows counted from the first that shows it.
	float FloorHorizon;
	// Where the tiles' numbers are, and where the tiles side by side and how far those go.
	int2 FloorMap;
	int FloorKnown;
	int FloorEvery;
	int3 FloorTiles;
	float FloorUnused;
	float2 FloorPlace;
	float2 FloorSeenAt;
	float2 FloorAhead;
	float2 FloorAside;
	float4 FloorShadow;

	int2 BackdropPlace;
	// How far a pixel to the right leads in the picture, across and down, in 65536ths of its pixels.
	int2 BackdropStep;
};
