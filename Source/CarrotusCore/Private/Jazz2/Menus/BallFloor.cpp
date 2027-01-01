#include "BallScene.h"

#include <algorithm>
#include <cmath>

namespace Carrotus::Jazz2
{
	void FBallScene::DrawShadows()
	{
		constexpr int32 Square = 16;
		constexpr uint8 BrightSquare = BallColours::Greys + 0x17;
		constexpr uint8 DarkSquare = BallColours::Greys + 5;
		for (int32 Row = 0; Row < FloorSide; ++Row)
		{
			for (int32 Column = 0; Column < FloorSide; ++Column)
			{
				const bool bIsEdge = Row == 0 || Column == 0 || Row == FloorSide - 1 || Column == FloorSide - 1;
				const bool bIsBright = (Row / Square + Column / Square) % 2 == 0;
				Floor[static_cast<std::size_t>(Row * FloorSide + Column)] = bIsEdge ? BallColours::Greys : bIsBright ? BrightSquare : DarkSquare;
			}
		}
		for (std::size_t Index = 0; Index < Thrown; ++Index)
		{
			DrawShadow(Balls[Index]);
		}
	}

	void FBallScene::DrawShadow(const FBall& Ball)
	{
		constexpr float Largest = 128.0f;
		constexpr int32 UnitsPerPixel = 8;
		constexpr int32 Middle = FloorSide / 2 - 1;
		constexpr int32 Whole = 16;
		if (Ball.At[2] < Light[2])
		{
			return;
		}
		const float Foot = static_cast<float>(Ball.Size) * 0.5f + Ball.At[2];
		const float Width = ((FloorDepth - Foot) / (FloorDepth - Light[2]) + 1.0f) * Ball.Size;
		const int32 Side = static_cast<int32>(Width * 0.5f);
		if (Width < 1.0f || Width > Largest || Side == 0)
		{
			return;
		}
		const float Aside = (Foot - FloorDepth) / (Light[2] - Foot);
		const auto EdgeOf = [&](std::size_t Axis) { return static_cast<int32>((Ball.At[Axis] - Light[Axis]) * Aside + Ball.At[Axis] - Width * 0.5f) / UnitsPerPixel; };
		const int32 Left = Middle + EdgeOf(0);
		const int32 Top = Middle - EdgeOf(1);
		const std::span<const uint8> Rows = Pictures.Rows(Side);
		std::span<const uint8> Pixels = Pictures.Shadow(Side);
		for (int32 Row = 0; Row < Side; ++Row)
		{
			const int32 First = Rows[static_cast<std::size_t>(Row * 2)];
			const std::size_t Count = Rows[static_cast<std::size_t>(Row * 2 + 1)];
			const int32 Y = Top + Row;
			for (std::size_t Index = 0; Y >= 0 && Y < FloorSide - 1 && Index < Count; ++Index)
			{
				const int32 X = Left + First + static_cast<int32>(Index);
				if (X >= 0 && X < FloorSide - 1)
				{
					uint8& Pixel = Floor[static_cast<std::size_t>(Y * FloorSide + X)];
					Pixel = static_cast<uint8>((Pixel - BallColours::Greys) * Pixels[Index] / Whole + BallColours::Greys);
				}
			}
			Pixels = Pixels.subspan(Count);
		}
	}

	void FBallScene::DrawFloor()
	{
		for (int32 Row = 0; Row < Picture.Height; ++Row)
		{
			const auto Start = Picture.Pixels.begin() + static_cast<std::ptrdiff_t>(Row) * Picture.Width;
			std::fill(Start, Start + Picture.Width, static_cast<uint8>(BallColours::Sky + (Row * (BallColours::SkyCount * 0x10000 / Picture.Height) >> 16)));
		}
		/** What changes evenly on the screen: the column, and the floor's own places by their nearness. */
		using FSpot = std::array<float, 4>;
		constexpr std::array<std::array<float, 2>, 4> Corners{{{1.0f, 1.0f}, {1.0f, -1.0f}, {-1.0f, -1.0f}, {-1.0f, 1.0f}}};
		constexpr float FarEdge = 255.0f;
		std::array<FSpot, 4> Spots{};
		std::array<int32, 4> Rows{};
		for (std::size_t Corner = 0; Corner < Corners.size(); ++Corner)
		{
			const FSeenPoint Point = See(FPlace{Corners[Corner][0] * FloorReach, Corners[Corner][1] * FloorReach, FloorDepth});
			Rows[Corner] = static_cast<int32>(std::ceil(Point.Y));
			Spots[Corner] = {Point.X, Corners[Corner][0] > 0.0f ? Point.Nearness * FarEdge : 0.0f, Corners[Corner][1] > 0.0f ? 0.0f : Point.Nearness * FarEdge, Point.Nearness};
		}
		struct FEdge
		{
			std::size_t Corner;
			/** The next corner is this one more or less. */
			std::size_t Way;
			int32 LastRow;
			FSpot Now{};
			FSpot Step{};
		};
		const auto Add = [](FSpot& To, const FSpot& More, float Times) { std::ranges::transform(To, More, To.begin(), [Times](float A, float B) { return A + B * Times; }); };
		const auto [Highest, Lowest] = std::ranges::minmax_element(Rows);
		int32 Row = *Highest;
		const std::size_t First = static_cast<std::size_t>(Highest - Rows.begin());
		std::array<FEdge, 2> Edges{FEdge{First, Corners.size() - 1, Row - 1}, FEdge{First, 1, Row - 1}};
		for (; Row < std::min(*Lowest, Picture.Height); ++Row)
		{
			for (FEdge& Edge : Edges)
			{
				if (Edge.LastRow < Row)
				{
					const std::size_t Next = (Edge.Corner + Edge.Way) % Corners.size();
					Edge.Now = Spots[Edge.Corner];
					Edge.LastRow = Rows[Next];
					if (Edge.LastRow > Row)
					{
						Edge.Step = {};
						const float Part = 1.0f / static_cast<float>(Edge.LastRow - Row);
						Add(Edge.Step, Spots[Next], Part);
						Add(Edge.Step, Spots[Edge.Corner], -Part);
					}
					Edge.Corner = Next;
				}
			}
			int32 Column = static_cast<int32>(std::ceil(Edges[0].Now[0]));
			int32 Count = static_cast<int32>(std::ceil(Edges[1].Now[0])) - Column;
			if (Row >= 0 && Column < Picture.Width && Count > 0)
			{
				// Only every 32nd place is found exactly.
				constexpr int32 Run = 32;
				FSpot Spot = Edges[0].Now;
				FSpot Step{};
				const float Part = static_cast<float>(Run) / static_cast<float>(Count);
				Add(Step, Edges[1].Now, Part);
				Add(Step, Edges[0].Now, -Part);
				if (Column < 0)
				{
					Count += Column;
					Add(Spot, Step, static_cast<float>(-Column) / Run);
					Column = 0;
				}
				Count = std::min(Count, Picture.Width - Column);
				uint8* Pixel = Picture.Pixels.data() + static_cast<std::ptrdiff_t>(Row) * Picture.Width + Column;
				const auto PlaceOf = [](const FSpot& Of, std::size_t Axis) { return static_cast<int32>(std::lround(Of[Axis] / Of[3] * 64.0f)); };
				std::array<int32, 2> From{PlaceOf(Spot, 1), PlaceOf(Spot, 2)};
				for (; Count > 0; Count -= Run)
				{
					Add(Spot, Step, 1.0f);
					const std::array<int32, 2> To{PlaceOf(Spot, 1), PlaceOf(Spot, 2)};
					for (int32 Index = 0; Index < std::min(Count, Run); ++Index)
					{
						const int32 X = (From[0] + Index * ((To[0] - From[0]) >> 5)) >> 7 & (FloorSide - 1);
						const int32 Y = (From[1] + Index * ((To[1] - From[1]) >> 5)) >> 7 & (FloorSide - 1);
						*Pixel++ = Floor[static_cast<std::size_t>(Y * FloorSide + X)];
					}
					From = To;
				}
			}
			for (FEdge& Edge : Edges)
			{
				Add(Edge.Now, Edge.Step, 1.0f);
			}
		}
	}
}
