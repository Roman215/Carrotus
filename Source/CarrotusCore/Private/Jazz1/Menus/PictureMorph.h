#pragma once

#include "Jazz1/Menus/MenuScreen.h"

#include <array>
#include <vector>

namespace Carrotus::Jazz1
{
	/** One of the four pictures of a rabbit, on the page that has them all. */
	struct FRabbit
	{
		/** What of its quarter is seen begins that far from the left. */
		static constexpr int32 Left = 20;

		std::span<const uint8> Page;
		int32 Difficulty = 0;

		/** Off its last row the place counts on. */
		uint8 At(int32 X, int32 Y) const
		{
			const std::size_t Place = static_cast<std::size_t>((Y + Difficulty / 2 * 100) * 320 + Difficulty % 2 * 160 + Left + X);
			return Page[Place % Page.size()];
		}
	};

	/** Turns the rabbit of one difficulty into that of another: every point of the one flies to a point of the other. */
	class FPictureMorph
	{
	public:
		static constexpr int32 ShownWidth = 112;
		static constexpr int32 ShownHeight = 98;

		/** Draws by lot which points fly to which. So many columns left of the rabbit are brought up to date with it, where the lines of the choices end. */
		explicit FPictureMorph(FDice& Dice, int32 InBeside = 32);

		/** What it turns into: another rabbit, nothing by falling apart, or nothing by shrinking away. */
		TScript<> Turn(FMenuScreen& Screen, int32 X, int32 Y, FRabbit From, FRabbit Into);
		TScript<> FallApart(FMenuScreen& Screen, int32 X, int32 Y, FRabbit From);
		TScript<> Shrink(FMenuScreen& Screen, int32 X, int32 Y, FRabbit From);

	private:
		static constexpr int32 Width = 128;
		static constexpr int32 Height = 100;
		static constexpr int32 LastRow = 99;
		static constexpr int32 FrameCount = 32;

		struct FPoint
		{
			int32 X = 0;
			int32 Y = 0;
			uint8 Number = 0;
		};

		/** Goes over a rabbit's points in an order that looks like none. */
		class FScatteredWalk;
		/** Goes over them row by row; Next goes on by one place, whether there is anything or not. */
		struct FPlainWalk;

		static void Shuffle(std::array<uint8, Width>& Places, FDice& Dice);
		void Begin(const FMenuPage& Behind, int32 X, int32 Y);
		void Fly(const FPoint& From, const FPoint& To);
		template <typename FGoalOf>
		void FlyAll(FRabbit From, FGoalOf GoalOf);
		TScript<> Show(FMenuScreen& Screen, int32 X, int32 Y);

		std::array<uint8, Width> Columns{};
		std::array<uint8, Width> Rows{};
		std::vector<uint8> Frames;
		int32 Beside;
	};
}
