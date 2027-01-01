#include "Jazz2/Sound/TrackerReaders.h"

#include <utility>

namespace Carrotus::Jazz2
{
	FModule BeginSong(bool bByPeriods, uint8 Speed, uint8 Tempo)
	{
		FModule Module;
		Module.bByPeriods = bByPeriods;
		Module.Speed = Speed;
		Module.Tempo = Tempo;
		Module.LeastPeriod = AmigaLimits.Least;
		Module.MostPeriod = AmigaLimits.Most;
		Module.Volume = 0x7f;
		Module.Patterns.resize(FModule::MaxPatterns);
		return Module;
	}

	std::vector<uint8> ReadOrder(FByteReader& Reader, std::size_t Size)
	{
		constexpr std::size_t LongestOrder = 0xff;
		const std::span<const uint8> Order = Reader.Take(Size);
		const std::span<const uint8> Played = Order.first(std::min(Order.size(), LongestOrder));
		return {Played.begin(), std::ranges::find(Played, FModule::End)};
	}

	std::vector<uint8> ReadFixedOrder(FByteReader& Reader, std::size_t Size, uint8 Last)
	{
		const std::span<const uint8> Order = Reader.Take(Size);
		const std::span<const uint8> Played = Order.first(std::min(Order.size(), Last + std::size_t{1}));
		return {Played.begin(), Played.end()};
	}

	void AddCell(FModule& Module, FModulePattern& Pattern, FModuleCell Cell)
	{
		Cell.bHasEffect = Cell.Effect != 0 || Cell.Parameter != 0;
		if (Cell.bHasEffect || Cell.Note != 0 || Cell.Instrument != 0 || Cell.Volume)
		{
			Pattern.Cells.push_back(Cell);
			Module.ChannelCount = std::max(Module.ChannelCount, Cell.Channel + 1);
		}
	}

	void CountInValues(FSampleForm& Form)
	{
		if (Form.bWide)
		{
			for (uint32* const Each : {&Form.Count, &Form.LoopStart, &Form.LoopEnd})
			{
				*Each /= 2;
			}
		}
	}

	bool FillInstrument(FInstrument& Instrument, FLoneSample& Lone, FByteReader& Reader)
	{
		const bool bGood = FillSample(Lone.Sample, Lone.Form, Reader.Rest());
		Reader.Skip(bGood ? std::size_t{Lone.Form.Count} * (Lone.Form.bWide ? 2 : 1) : 0);
		Instrument.bIsThere = true;
		Instrument.Samples.push_back(std::move(Lone.Sample));
		return bGood;
	}

	bool AddInstruments(FModule& Module, std::span<FLoneSample> Samples, FByteReader& Reader)
	{
		for (FLoneSample& Each : Samples)
		{
			if (!FillInstrument(Module.Instruments.emplace_back(), Each, Reader))
			{
				return false;
			}
		}
		// A channel that has not been told one yet has the first.
		Module.Instruments.resize(std::max(Module.Instruments.size(), std::size_t{1}));
		return true;
	}

	void PutPointsBehind(FArticulation& Lines, std::size_t SampleCount)
	{
		constexpr std::size_t Behind = FEnvelope::MaxPoints;
		const auto Pair = [](int32 Low, int32 High) { return static_cast<uint16>(Low | High << 8); };
		const auto Continue = [&Pair](FEnvelope& Line, const FEnvelope& Next)
		{
			const int32 Marks = (Next.bOn ? 1 : 0) | (Next.bHolds ? 2 : 0) | (Next.bLoops ? 4 : 0);
			Line.Points[Behind] = {Line.Fade, static_cast<int16>(Marks)};
			Line.Points[Behind + 1] = {Pair(Next.Last, Next.Held), static_cast<int16>(Pair(Next.LoopFirst, Next.LoopLast))};
			std::copy_n(Next.Points.begin(), FEnvelope::ReachedPoints - Behind - 2, Line.Points.begin() + Behind + 2);
		};
		Continue(Lines.Volume, Lines.Pitch);
		Continue(Lines.Pitch, Lines.Pan);
		// Behind the last line stand the samples, whose number and mark come first.
		Lines.Pan.Points[Behind] = {Lines.Pan.Fade, static_cast<int16>(SampleCount)};
		Lines.Pan.Points[Behind + 1] = {Pair('S', 'A'), static_cast<int16>(Pair('M', 'P'))};
		Lines.Pan.Points[Behind + 2] = {0x40, 0};
	}
}
