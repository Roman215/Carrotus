#include "Jazz2/Sound/ModulePitch.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>

namespace Carrotus::Jazz2::ModulePitch
{
	namespace
	{
		constexpr int32 SemitonesInOctave = 12;
		constexpr int32 NoteCount = 120;
		constexpr int32 StepsInOctave = 768;
		constexpr int32 WaveSteps = 64;
		constexpr int32 KnownWaves = 3;

		double Octaves(double Count)
		{
			return std::exp2(Count);
		}

		std::array<uint32, NoteCount> MakePeriods()
		{
			constexpr double MiddlePeriod = 6848;
			constexpr double Longest = 0xff00;
			constexpr int32 MiddleNote = 60;
			constexpr std::size_t LastOctave = NoteCount - SemitonesInOctave;
			std::array<uint32, NoteCount> Periods{};
			for (std::size_t Note = 0; Note < LastOctave; ++Note)
			{
				const double Period = MiddlePeriod * Octaves(static_cast<double>(MiddleNote - static_cast<int32>(Note)) / SemitonesInOctave);
				Periods[Note] = static_cast<uint32>(std::lround(std::min(Period, Longest)));
			}
			// The highest octave was made from the rounded one below, and is off by one here and there.
			for (std::size_t Note = LastOctave; Note < NoteCount; ++Note)
			{
				Periods[Note] = (Periods[Note - SemitonesInOctave] + 1) / 2;
			}
			return Periods;
		}

		const std::array<uint32, NoteCount>& Periods()
		{
			static const std::array<uint32, NoteCount> Table = MakePeriods();
			return Table;
		}

		/** What rates are multiplied by along an octave downwards, in 32768ths. */
		const std::array<uint32, StepsInOctave>& Shares()
		{
			static const std::array<uint32, StepsInOctave> Table = []
			{
				std::array<uint32, StepsInOctave> Made{};
				for (std::size_t Step = 0; Step < Made.size(); ++Step)
				{
					Made[Step] = static_cast<uint32>(0x8000 * Octaves(-static_cast<double>(Step) / StepsInOctave));
				}
				return Made;
			}();
			return Table;
		}
	}

	uint32 PeriodOf(bool bByPeriods, int32 Note, uint32 SampleRate)
	{
		constexpr uint32 StepsInSemitone = 0x100;
		if (Note < 0 || Note >= NoteCount)
		{
			return 0;
		}
		if (!bByPeriods)
		{
			return static_cast<uint32>(NoteCount - Note) * StepsInSemitone;
		}
		return SampleRate != 0 ? Periods()[static_cast<std::size_t>(Note)] * MiddleRate / SampleRate : 0;
	}

	uint32 RateOf(bool bByPeriods, uint32 Period, uint32 SampleRate)
	{
		// The Amiga's clock times sixteen, as its periods are kept that much finer.
		constexpr uint32 Clock = 0x369de40;
		constexpr uint32 PeriodsInOctave = StepsInOctave * 4;
		constexpr uint32 Finest = 10;
		if (bByPeriods)
		{
			return Clock / Period;
		}
		const uint64 Share = Shares()[Period % PeriodsInOctave / 4];
		return static_cast<uint32>(Share * SampleRate >> (Period / PeriodsInOctave + Finest));
	}

	int32 Raised(int32 Period, int32 Semitones)
	{
		const auto Share = static_cast<int32>(std::lround(0x8000 * Octaves(-static_cast<double>(Semitones) / SemitonesInOctave)));
		return Period * Share >> 15;
	}

	uint32 TunedRate(int32 Step)
	{
		constexpr double StepsInSemitone = 8;
		const double Semitones = (Step & 7) / StepsInSemitone - (Step >> 3);
		const auto Share = static_cast<uint32>(std::lround(0x8000 * Octaves(Semitones / SemitonesInOctave)));
		return Share * MiddleRate >> 15;
	}

	uint32 RaisedRate(int32 Semitones, int32 Finer)
	{
		constexpr int32 FinestSteps = 256;
		const auto RateAt = [](int32 Semitone) { return static_cast<uint32>(MiddleRate * Octaves(static_cast<double>(Semitone) / SemitonesInOctave)); };
		// On the straight line between the notes on both sides, so that even a sample that needs no tuning is a little sharp.
		const uint32 Below = RateAt(Semitones - 1);
		return Below + (static_cast<uint32>(Finer + FinestSteps / 2) * (RateAt(Semitones + 1) - Below)) / FinestSteps;
	}

	int32 WaveAt(uint8 Wave, uint16 Phase)
	{
		constexpr int32 Height = 255;
		constexpr int32 LastStep = WaveSteps - 1;
		const int32 Step = Phase >> 10;
		switch (Wave)
		{
		case 0:
			return static_cast<int32>(Height * std::sin(Step * 2 * std::numbers::pi / WaveSteps));
		case 1:
			return Height - (2 * Height * Step + LastStep / 2) / LastStep;
		case 2:
			return Step < WaveSteps / 2 ? Height : -Height;
		default:
			break;
		}
		// There are no more shapes, but songs can ask for them: the original then looks on into the tables that follow.
		const auto Beyond = static_cast<std::size_t>((Wave - KnownWaves) * WaveSteps + Step);
		return static_cast<int32>(Beyond < Periods().size() ? Periods()[Beyond] : Shares()[(Beyond - Periods().size()) % StepsInOctave]);
	}
}
