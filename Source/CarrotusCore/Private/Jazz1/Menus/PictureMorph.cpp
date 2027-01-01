#include "Jazz1/Menus/PictureMorph.h"

#include <utility>

namespace Carrotus::Jazz1
{
	class FPictureMorph::FScatteredWalk
	{
	public:
		FScatteredWalk(const FPictureMorph& InMorph, FRabbit InRabbit, int32 InTurn) : Morph(InMorph), Rabbit(InRabbit), Turn(InTurn) {}

		/** Whether it has been through all rows; it goes on after that, from one row to any other. */
		bool IsThrough() const { return bThrough; }

		FPoint Next()
		{
			FPoint Point;
			do
			{
				if (++Column == Width)
				{
					Column = 0;
					++Row;
					bThrough = bThrough || Row == LastRow;
					// The step on which it is through leads nowhere.
					if (bThrough && !std::exchange(bWasThrough, true))
					{
						++Column;
					}
				}
				if (bThrough)
				{
					Row = Morph.Rows[Mixed(0)];
				}
				Point.X = Morph.Columns[Mixed(Turn)];
				Point.Y = Row;
				Point.Number = Rabbit.At(Point.X, Point.Y);
			} while (Point.Number == 0);
			return Point;
		}

	private:
		std::size_t Mixed(int32 By) const { return static_cast<std::size_t>((Column + Row + By) % Width); }

		const FPictureMorph& Morph;
		FRabbit Rabbit;
		int32 Turn;
		int32 Column = 0;
		int32 Row = 0;
		bool bThrough = false;
		bool bWasThrough = false;
	};

	FPictureMorph::FPictureMorph(FDice& Dice, int32 InBeside) : Beside(InBeside)
	{
		for (std::size_t Index = 0; Index < Columns.size(); ++Index)
		{
			Columns[Index] = static_cast<uint8>(Index);
			Rows[Index] = static_cast<uint8>(Index % LastRow);
		}
		Shuffle(Columns, Dice);
		Shuffle(Rows, Dice);
	}

	void FPictureMorph::Shuffle(std::array<uint8, Width>& Places, FDice& Dice)
	{
		for (int32 Swaps = 2 * Width; Swaps > 0; --Swaps)
		{
			const std::size_t One = Dice.Roll(Width);
			const std::size_t Other = Dice.Roll(Width);
			std::swap(Places[One], Places[Other]);
		}
	}

	void FPictureMorph::Begin(const FMenuPage& Behind, int32 X, int32 Y)
	{
		// The pictures come out of their frames two pixels further left and one higher than they went in.
		Frames.assign(std::size_t{FrameCount} * Width * Height, 0);
		for (int32 Frame = 0; Frame < FrameCount; ++Frame)
		{
			std::size_t Place = static_cast<std::size_t>(Frame * Width * Height + Width + 2);
			for (int32 Row = 0; Row < ShownHeight; ++Row)
			{
				for (int32 Column = 0; Column < Width; ++Column)
				{
					Frames[Place++] = Behind.At(X + Column, Y + Row);
				}
			}
		}
	}

	void FPictureMorph::Fly(const FPoint& From, const FPoint& To)
	{
		// Two numbers of a point may lie further apart than fits the step: then it goes through other numbers.
		const auto StepOf = [](int32 Start, int32 End) { return static_cast<int16>((End - Start) * 0x100) / FrameCount; };
		const int32 StepX = StepOf(From.X, To.X);
		const int32 StepY = StepOf(From.Y, To.Y);
		const int32 StepNumber = StepOf(From.Number, To.Number);
		int32 X = From.X * 0x100;
		int32 Y = From.Y * 0x100;
		int32 Number = From.Number * 0x100;
		for (int32 Frame = 0; Frame < FrameCount; ++Frame)
		{
			X += StepX;
			Y += StepY;
			Number += StepNumber;
			Frames[static_cast<std::size_t>((Frame * Height + (Y >> 8)) * Width + (X >> 8))] = static_cast<uint8>(Number >> 8);
		}
	}

	TScript<> FPictureMorph::Show(FMenuScreen& Screen, int32 X, int32 Y)
	{
		// The end of the longest line lies beside the rabbit.
		Screen.Shown.Copy(Screen.Work, {X - Beside, Y + 32, X - 1, Y + 111});
		for (int32 Frame = 0; Frame < FrameCount; ++Frame)
		{
			for (int32 Row = 0; Row < ShownHeight; ++Row)
			{
				for (int32 Column = 0; Column < ShownWidth; ++Column)
				{
					const int32 Place = (Frame * Height + Row + 1) * Width + Column + 2;
					Screen.Shown.Set(X + Column, Y + Row, Frames[static_cast<std::size_t>(Place)]);
				}
			}
			co_await Screen.Retrace();
		}
	}

	TScript<> FPictureMorph::Turn(FMenuScreen& Screen, int32 X, int32 Y, FRabbit From, FRabbit Into)
	{
		constexpr int32 HalfTurn = Width / 2;

		Begin(Screen.Work, X, Y);
		FScatteredWalk Old(*this, From, 0);
		FScatteredWalk New(*this, Into, HalfTurn);
		while (!Old.IsThrough() || !New.IsThrough())
		{
			const FPoint Start = Old.Next();
			Fly(Start, New.Next());
		}
		co_await Show(Screen, X, Y);
	}

	template <typename FGoalOf>
	void FPictureMorph::FlyAll(FRabbit From, FGoalOf GoalOf)
	{
		int32 Column = 0;
		int32 Row = 0;
		const auto GoOn = [&]
		{
			if (++Column == Width)
			{
				Column = 0;
				++Row;
			}
		};
		while (Row < LastRow)
		{
			while (Row < LastRow && From.At(Column, Row) == 0)
			{
				GoOn();
			}
			// Behind the last row one more point flies, with a number of that row's.
			const uint8 Number = From.At(Column, Row < LastRow ? Row : LastRow - 1);
			FPoint Goal = GoalOf();
			Goal.Number = Number;
			Fly({Column, Row, Number}, Goal);
			GoOn();
		}
	}

	TScript<> FPictureMorph::FallApart(FMenuScreen& Screen, int32 X, int32 Y, FRabbit From)
	{
		Begin(Screen.Work, X, Y);
		FlyAll(From,
			[&Dice = Screen.Dice]
			{
				FPoint Goal;
				if (Dice.Roll(2) == 0)
				{
					Goal.X = Dice.Roll(2) == 0 ? Width - 1 : 0;
					Goal.Y = Dice.Roll(Height);
				}
				else
				{
					Goal.X = Dice.Roll(Width);
					Goal.Y = Dice.Roll(2) * LastRow;
				}
				return Goal;
			});
		co_await Show(Screen, X, Y);
	}

	TScript<> FPictureMorph::Shrink(FMenuScreen& Screen, int32 X, int32 Y, FRabbit From)
	{
		Begin(Screen.Work, X, Y);
		FlyAll(From, [] { return FPoint{Width / 2, Height / 2, 0}; });
		co_await Show(Screen, X, Y);
	}
}
