#include "Foundation/FixedSine.h"
#include "Presentation/FrameView.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace Carrotus
{
	namespace
	{
		constexpr int32 Furthest = 63;

		/** Overflows as the original does: the picture repeats, so nothing of it is seen. */
		int32 Sum(int64 A, int64 B)
		{
			return static_cast<int32>(static_cast<uint32>(A + B));
		}

		/** How much of the ground is left of its colour in each row of the upper half, from the top to the horizon. */
		std::vector<int32> FindFades(int32 Height)
		{
			std::vector<int32> Fades(static_cast<std::size_t>(Height / 2));
			int32 Last = 0;
			for (int32 Row = 0; Row < Height / 2; ++Row)
			{
				const int64 Away = (Height / 2 - Row) * 0x10000 / Height;
				const auto Here = static_cast<int32>(Away * Away * 0x1340 >> 32);
				Last = Row == 0 ? Here : (Here + Last) / 2;
				Fades[static_cast<std::size_t>(Row)] = std::min(Last / 8, Furthest);
			}
			return Fades;
		}
	}

	std::vector<FGroundRow> FindGroundRows(const FFrameGround& Ground, int32 Width, int32 Height)
	{
		std::vector<FGroundRow> Rows(static_cast<std::size_t>(Height));
		const std::vector<int32> Fades = FindFades(Height - Ground.Below);
		const int32 Half = (Height - Ground.Below) / 2;
		for (int32 Row = 0; Row < Height && Half > 0; ++Row)
		{
			const int32 Down = Row - Half;
			const int32 Step = 0x3c0000 / (std::abs(Down) + 8);
			const int32 Swing = Ground.Sway != 0 ? Sine(Down + Ground.Sway * 8) * Ground.Sway : 0;
			FGroundRow& Found = Rows[static_cast<std::size_t>(Row)];
			Found.U = Sum(Ground.U, -int64{Width / 2} * Step - (Swing >> 4));
			Found.V = Sum(Ground.V, int64{Down} * Step * 32 + (Swing >> 3)) >> 16 & (FFrameGround::Side - 1);
			Found.Step = Step + (Swing >> 14);
			Found.Fade = Fades[static_cast<std::size_t>(Row < Half ? Row : std::max(2 * Half - 1 - Row, 0))];
		}
		return Rows;
	}

	std::array<double, 2> FFrameFloor::PlaceAt(double AtColumn, double AtRow) const
	{
		const double Up = (Row - AtRow) / (AtRow - Horizon);
		const double Way = AtColumn - Column;
		const double Aside = (Every > 1 ? std::floor((Way + 0.5) / Every) * Every : Way) / (AtRow - Horizon);
		std::array<double, 2> Place{X + Up * AheadX + Aside * AsideX, Y + Up * AheadY + Aside * AsideY};
		for (std::size_t Axis = 0; Axis < Place.size(); ++Axis)
		{
			const double First = std::floor(Axis == 0 ? X : Y) - Known / 2;
			Place[Axis] -= std::floor((Place[Axis] - First) / Known) * Known;
		}
		return Place;
	}

	std::vector<FWaterRow> FindWaterRows(const FFrameWater& Water, int32 Surface, int32 Height)
	{
		std::vector<FWaterRow> Rows(static_cast<std::size_t>(Height));
		for (int32 Row = Surface; Row < Height; ++Row)
		{
			const int32 Below = Row - Surface;
			Rows[static_cast<std::size_t>(Row)] = {static_cast<uint8>((Water.ViewX - Sine((Below & 0xff) * 4) / 128 + Water.Steps * 8) / 4), static_cast<uint8>(Water.Steps + Below)};
		}
		return Rows;
	}

	const std::array<int32, 256>& WaterWave()
	{
		static const std::array<int32, 256> Wave = []
		{
			std::array<int32, 256> Made{};
			for (std::size_t Place = 0; Place < Made.size(); ++Place)
			{
				Made[Place] = Sine(static_cast<int32>(Place) * 4) / 65 + 128;
			}
			return Made;
		}();
		return Wave;
	}
}
