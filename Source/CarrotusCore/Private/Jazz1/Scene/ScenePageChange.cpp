#include "Jazz1/Scene/ScenePageChange.h"

namespace Carrotus::Jazz1::ScenePageChange
{
	namespace
	{
		constexpr int32 Width = 320;
		constexpr int32 Height = 200;

		/** Two pixels at once, so that the circles leave few gaps between them. */
		void Take(std::span<const uint8> Page, std::span<uint8> Screen, int32 X, int32 Y)
		{
			if (X < 0 || X >= Width || Y < 0 || Y >= Height)
			{
				return;
			}
			const std::size_t Place = static_cast<std::size_t>(Y * Width + X);
			Screen[Place] = Page[Place];
			if (Place + 1 < Screen.size())
			{
				Screen[Place + 1] = Page[Place + 1];
			}
		}
	}

	FColourSet Faded(const FColourSet& Colours, int32 Step)
	{
		constexpr int32 ShareOfStep = 0x100 / (FadeSteps - 1);
		FColourSet Result = Colours;
		for (FColour& Colour : Result)
		{
			for (uint8& Part : Colour)
			{
				Part = static_cast<uint8>(Part * (ShareOfStep * Step) >> 8);
			}
		}
		return Result;
	}

	void OpenCircle(std::span<const uint8> Page, std::span<uint8> Screen, int32 Radius)
	{
		constexpr int32 MiddleX = Width / 2;
		constexpr int32 MiddleY = Height / 2;
		int32 Far = Radius;
		int32 Near = 0;
		int32 Error = 0;
		int32 Turn = 2 * Radius + 2;
		for (int32 Odd = 1; Odd <= Turn; Odd += 2)
		{
			for (const int32 SideX : {-1, 1})
			{
				for (const int32 SideY : {-1, 1})
				{
					Take(Page, Screen, MiddleX + SideX * Near, MiddleY + SideY * Far);
					Take(Page, Screen, MiddleX + SideX * Far, MiddleY + SideY * Near);
				}
			}
			++Near;
			Error += Odd;
			if (Error > Radius)
			{
				Error -= Turn;
				Turn -= 2;
				--Far;
			}
		}
	}
}
