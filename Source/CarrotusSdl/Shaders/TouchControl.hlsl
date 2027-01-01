// A control of the touch pad, drawn by the distances to its shapes so that it is sharp at any size: a dark disc with a light rim and its
// sign, or the stick's bowl and its knob where the finger has it, or the cross; lighter while it is held.

#include "SdlBindings.hlsli"

cbuffer FParameters : register(b0, space3)
{
	float2 Middle;
	float Radius;
	uint Sign;
	float2 Knob;
	uint Held;
	float Strength;
};

// ETouch's numbers from Jump on, and two of its own for the ways.
static const uint Sign_Jump = 4, Sign_Fire = 5, Sign_Weapon = 6, Sign_Run = 7, Sign_Menu = 8, Sign_Confirm = 9, Sign_Back = 10, Sign_Cross = 11, Sign_Stick = 12;

float Line(float2 At, float2 From, float2 To)
{
	const float2 Along = To - From;
	return length(At - From - Along * saturate(dot(At - From, Along) / dot(Along, Along)));
}

float Box(float2 At, float2 Half)
{
	const float2 Past = abs(At) - Half;
	return length(max(Past, 0.0)) + min(max(Past.x, Past.y), 0.0);
}

// Pointing up, its corners Size from its middle.
float Triangle(float2 At, float Size)
{
	const float Slope = sqrt(3.0), Half = Size * Slope * 0.5;
	float2 P = float2(abs(At.x) - Half, Half / Slope - At.y);
	if (P.x + Slope * P.y > 0.0)
	{
		P = float2(P.x - Slope * P.y, -Slope * P.x - P.y) * 0.5;
	}
	P.x -= clamp(P.x, -2.0 * Half, 0.0);
	return -length(P) * sign(P.y);
}

// In shares of the control's radius, as are the places in it.
float SignAway(float2 At)
{
	const float Stroke = 0.06;
	switch (Sign)
	{
	case Sign_Jump:
		// An arrow off the ground.
		return min(min(Line(At, float2(0.0, 0.2), float2(0.0, -0.42)), min(Line(At, float2(0.0, -0.42), float2(-0.27, -0.13)), Line(At, float2(0.0, -0.42), float2(0.27, -0.13)))),
			Line(At, float2(-0.3, 0.42), float2(0.3, 0.42))) - Stroke;
	case Sign_Fire:
	{
		// A shot, and the flash it comes from.
		const float Shot = Box(At - float2(0.22, 0.0), float2(0.13, 0.03)) - 0.1;
		const float Flash = min(Line(At, float2(-0.42, 0.0), float2(-0.16, 0.0)), min(Line(At, float2(-0.36, -0.28), float2(-0.13, -0.16)), Line(At, float2(-0.36, 0.28), float2(-0.13, 0.16))));
		return min(Shot, Flash - Stroke);
	}
	case Sign_Weapon:
	{
		// From one to the next.
		const float Upper = min(Line(At, float2(-0.36, -0.17), float2(0.36, -0.17)), Line(At, float2(0.36, -0.17), float2(0.14, -0.39)));
		const float Lower = min(Line(At, float2(-0.36, 0.17), float2(0.36, 0.17)), Line(At, float2(-0.36, 0.17), float2(-0.14, 0.39)));
		return min(Upper, Lower) - Stroke;
	}
	case Sign_Run:
	{
		const float2 Folded = float2(At.x, abs(At.y));
		return min(Line(Folded, float2(-0.34, 0.32), float2(-0.02, 0.0)), Line(Folded, float2(0.04, 0.32), float2(0.36, 0.0))) - Stroke;
	}
	case Sign_Menu:
	{
		const float Nearest = clamp(floor(At.y / 0.26 + 0.5), -1.0, 1.0) * 0.26;
		return Line(At, float2(-0.36, Nearest), float2(0.36, Nearest)) - Stroke;
	}
	case Sign_Confirm:
		return min(Line(At, float2(-0.38, 0.03), float2(-0.1, 0.31)), Line(At, float2(-0.1, 0.31), float2(0.4, -0.28))) - Stroke;
	default:
		return min(Line(At, float2(-0.4, 0.0), float2(0.4, 0.0)), min(Line(At, float2(-0.4, 0.0), float2(-0.1, -0.3)), Line(At, float2(-0.4, 0.0), float2(-0.1, 0.3)))) - Stroke;
	}
}

float3 SignColour()
{
	switch (Sign)
	{
	case Sign_Jump:
	case Sign_Confirm: return float3(0.48, 0.9, 0.45);
	case Sign_Fire: return float3(1.0, 0.58, 0.25);
	case Sign_Weapon: return float3(0.5, 0.75, 1.0);
	case Sign_Run: return float3(1.0, 0.86, 0.35);
	default: return float3(0.92, 0.92, 0.92);
	}
}

// How much of a pixel a shape covers, by how far the pixel is from its edge (within it: less than 0).
float Covered(float Away) { return saturate(0.5 - Away); }

float4 Over(float4 Under, float3 Colour, float Alpha) { return float4(Colour * Alpha, Alpha) + Under * (1.0 - Alpha); }

// Its colours are weighed by their alpha.
float4 MainPS(float4 Position : SV_Position) : SV_Target0
{
	const float2 At = Position.xy - Middle;
	const float Rim = max(0.75, Radius * 0.02);
	const float3 Dark = float3(0.04, 0.04, 0.06), Light = float3(0.85, 0.87, 0.9);
	const bool bHeld = Held != 0;
	const float Disc = length(At) - Radius;
	float4 Result = 0.0;
	if (Sign == Sign_Stick)
	{
		Result = Over(Result, Dark, Covered(Disc) * 0.3);
		Result = Over(Result, Light, Covered(abs(Disc + Rim) - Rim) * 0.45);
		const float Ball = length(At - Knob * Radius) - Radius * 0.45;
		Result = Over(Result, bHeld ? Light : Dark, Covered(Ball) * (bHeld ? 0.55 : 0.5));
		Result = Over(Result, Light, Covered(abs(Ball + Rim) - Rim) * 0.7);
	}
	else if (Sign == Sign_Cross)
	{
		// Its arms, and on each an arrow; the knob tells the ways that are held.
		const float Half = Radius * 0.31, Round = Radius * 0.09;
		const float Arms = min(Box(At, float2(Radius, Half) - Round), Box(At, float2(Half, Radius) - Round)) - Round;
		Result = Over(Result, Dark, Covered(Arms) * 0.4);
		const float2 Out[4] = {float2(0.0, -1.0), float2(0.0, 1.0), float2(-1.0, 0.0), float2(1.0, 0.0)};
		for (int Each = 0; Each < 4; ++Each)
		{
			const float2 Way = Out[Each];
			// Turned so that it points up.
			const float2 Turned = float2(dot(At, float2(-Way.y, Way.x)), -dot(At, Way));
			const bool bPressed = dot(Knob, Way) > 0.5;
			if (bPressed)
			{
				Result = Over(Result, Light, Covered(max(Arms, Turned.y + Half)) * 0.5);
			}
			Result = Over(Result, bPressed ? float3(1.0, 1.0, 1.0) : Light, Covered(Triangle(Turned + float2(0.0, Radius * 0.66), Radius * 0.17)) * 0.8);
		}
		Result = Over(Result, Light, Covered(abs(Arms + Rim) - Rim) * 0.6);
	}
	else
	{
		const float3 Colour = SignColour();
		Result = Over(Result, bHeld ? Colour : Dark, Covered(Disc) * (bHeld ? 0.5 : 0.35));
		Result = Over(Result, Light, Covered(abs(Disc + Rim) - Rim) * 0.6);
		Result = Over(Result, bHeld ? float3(1.0, 1.0, 1.0) : Colour, Covered(SignAway(At / Radius) * Radius) * 0.9);
	}
	return Result * Strength;
}
