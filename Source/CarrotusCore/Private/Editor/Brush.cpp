#include "Editor/Brush.h"

#include "Editor/Kit.h"

#include <algorithm>
#include <cstdlib>

namespace Carrotus::Editor
{
	namespace
	{
		/** The part of a repeated length that a place lies in. */
		int32 Within(int32 Place, int32 Length) { return (Place % Length + Length) % Length; }

		void PutCell(FLevelWork& Work, std::size_t Layer, const FBrush& Brush, FCell At, std::size_t Place)
		{
			Work.SetTile(Layer, At, Brush.Tiles[Place]);
			if (Layer == Work.Drawing().Play && !Brush.Things.empty())
			{
				PutThing(Work, At, Brush.Things[Place]);
			}
		}
	}

	FBrush FBrush::Flipped(const FKit& Kit) const
	{
		FBrush Other = *this;
		for (int32 Y = 0; Y < Height; ++Y)
		{
			for (int32 X = 0; X < Width; ++X)
			{
				const std::size_t From = PlaceOf(Width - 1 - X, Y);
				Other.Tiles[PlaceOf(X, Y)] = Kit.TileOf(Tiles[From]) != nullptr ? Kit.Flipped(Tiles[From]) : Tiles[From];
				if (!Things.empty())
				{
					Other.Things[PlaceOf(X, Y)] = Things[From];
				}
			}
		}
		return Other;
	}

	FBrush FBrush::Cut(const FDrawing& Drawing, std::size_t Layer, const FBox& Cells)
	{
		FBrush Brush;
		Brush.Width = Cells.Width;
		Brush.Height = Cells.Height;
		Brush.Tiles.clear();
		for (int32 Y = Cells.Y; Y < Cells.Y + Cells.Height; ++Y)
		{
			for (int32 X = Cells.X; X < Cells.X + Cells.Width; ++X)
			{
				Brush.Tiles.push_back(Drawing.Layers[Layer].At({X, Y}));
				if (Layer == Drawing.Play)
				{
					Brush.Things.push_back(Drawing.ThingAt({X, Y}));
				}
			}
		}
		return Brush;
	}

	uint32 ThingIn(const FDrawing& Drawing, FCell At)
	{
		const uint32 Thing = Drawing.ThingAt(At);
		return Thing == 0 && Drawing.Settings.Start == At ? StartThing : Thing;
	}

	void PutThing(FLevelWork& Work, FCell At, uint32 Thing)
	{
		if (Thing != StartThing)
		{
			Work.SetThing(At, Thing);
			return;
		}
		if (Work.Drawing().PlayLayer().Has(At))
		{
			FLevelSettings Settings = Work.Drawing().Settings;
			Settings.Start = At;
			Work.SetSettings(std::move(Settings));
		}
	}

	void Stamp(FLevelWork& Work, std::size_t Layer, const FBrush& Brush, FCell At)
	{
		Cover(Work, Layer, Brush, {At.X, At.Y, Brush.Width, Brush.Height});
	}

	void Cover(FLevelWork& Work, std::size_t Layer, const FBrush& Brush, const FBox& Cells)
	{
		Work.Open();
		for (int32 Y = 0; Y < Cells.Height; ++Y)
		{
			for (int32 X = 0; X < Cells.Width; ++X)
			{
				PutCell(Work, Layer, Brush, {Cells.X + X, Cells.Y + Y}, Brush.PlaceOf(X % Brush.Width, Y % Brush.Height));
			}
		}
		Work.Close();
	}

	void Pour(FLevelWork& Work, std::size_t Layer, const FBrush& Brush, FCell At)
	{
		const FTileLayer& Is = Work.Drawing().Layers[Layer];
		if (!Is.Has(At))
		{
			return;
		}
		const uint32 Like = Is.At(At);
		std::vector<bool> Reached(static_cast<std::size_t>(Is.Width) * static_cast<std::size_t>(Is.Height));
		std::vector<FCell> Cells;
		const auto Reach = [&](FCell Cell)
		{
			const std::size_t Place = static_cast<std::size_t>(Cell.Y) * static_cast<std::size_t>(Is.Width) + static_cast<std::size_t>(Cell.X);
			if (Is.Has(Cell) && !Reached[Place] && Is.At(Cell) == Like)
			{
				Reached[Place] = true;
				Cells.push_back(Cell);
			}
		};
		Reach(At);
		for (std::size_t Next = 0; Next < Cells.size(); ++Next)
		{
			const FCell Cell = Cells[Next];
			Reach({Cell.X - 1, Cell.Y});
			Reach({Cell.X + 1, Cell.Y});
			Reach({Cell.X, Cell.Y - 1});
			Reach({Cell.X, Cell.Y + 1});
		}
		Work.Open();
		for (const FCell& Cell : Cells)
		{
			PutCell(Work, Layer, Brush, Cell, Brush.PlaceOf(Within(Cell.X - At.X, Brush.Width), Within(Cell.Y - At.Y, Brush.Height)));
		}
		Work.Close();
	}

	void Clear(FLevelWork& Work, std::size_t Layer, const FBox& Cells, uint32 Air, bool bTiles, bool bThings)
	{
		Work.Open();
		for (int32 Y = Cells.Y; Y < Cells.Y + Cells.Height; ++Y)
		{
			for (int32 X = Cells.X; X < Cells.X + Cells.Width; ++X)
			{
				if (bTiles)
				{
					Work.SetTile(Layer, {X, Y}, Air);
				}
				if (bThings && Layer == Work.Drawing().Play)
				{
					Work.SetThing({X, Y}, 0);
				}
			}
		}
		Work.Close();
	}

	std::vector<FCell> CellsBetween(FCell From, FCell To)
	{
		const int32 Steps = std::max(std::abs(To.X - From.X), std::abs(To.Y - From.Y));
		std::vector<FCell> Cells{From};
		for (int32 Step = 1; Step <= Steps; ++Step)
		{
			const auto Between = [&](int32 First, int32 Last)
			{
				const int32 Way = (Last - First) * Step * 2;
				return First + (Way + (Way < 0 ? -Steps : Steps)) / (Steps * 2);
			};
			Cells.push_back({Between(From.X, To.X), Between(From.Y, To.Y)});
		}
		return Cells;
	}

	FBox CellsFromTo(FCell From, FCell To)
	{
		const auto [Left, Right] = std::minmax(From.X, To.X);
		const auto [Top, Bottom] = std::minmax(From.Y, To.Y);
		return {Left, Top, Right - Left + 1, Bottom - Top + 1};
	}
}
