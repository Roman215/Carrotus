#include "Jazz2/Sound/FastInstruments.h"

#include "Jazz2/Sound/ModulePitch.h"

namespace Carrotus::Jazz2
{
	namespace
	{
		constexpr uint8 LowHalf = 0x0f;
		constexpr int32 SmallStepsInTick = 16;
		constexpr int32 MostValue = 0x7fff;

		/** What is told of a line apart from its points. */
		struct FLineHead
		{
			uint8 Count = 0;
			uint8 Held = 0;
			uint8 LoopFirst = 0;
			uint8 LoopLast = 0;
			uint8 Marks = 0;
		};

		FEnvelope LineOf(const FLineHead& Head, FByteReader Points, int32 Middle, int32 Scale)
		{
			constexpr uint8 On = 1;
			constexpr uint8 Holds = 2;
			constexpr uint8 Loops = 4;

			FEnvelope Line;
			Line.bOn = (Head.Marks & On) != 0;
			Line.bHolds = (Head.Marks & Holds) != 0;
			Line.bLoops = (Head.Marks & Loops) != 0;
			// A line without a point would go on forever.
			const auto Last = static_cast<uint8>((Head.Count & LowHalf) - 1);
			Line.Last = std::min(Last, static_cast<uint8>(FEnvelope::ReachedPoints - 1));
			Line.Held = Head.Held & LowHalf;
			Line.LoopFirst = Head.LoopFirst & LowHalf;
			Line.LoopLast = Head.LoopLast & LowHalf;
			for (FEnvelope::FPoint& Point : std::span(Line.Points).first(FEnvelope::MaxPoints))
			{
				Point.Time = static_cast<uint16>(Points.U16() * SmallStepsInTick);
				Point.Value = static_cast<int16>(std::min((Points.U16() - Middle) * Scale, MostValue));
			}
			return Line;
		}

		FArticulation ReadArticulation(FByteReader Reader)
		{
			constexpr std::size_t PointsSize = 48;
			const FByteReader VolumePoints(Reader.Take(PointsSize));
			const FByteReader PanPoints(Reader.Take(PointsSize));
			FLineHead Volume;
			FLineHead Pan;
			Volume.Count = Reader.U8();
			Pan.Count = Reader.U8();
			for (FLineHead* const Head : {&Volume, &Pan})
			{
				Head->Held = Reader.U8();
				Head->LoopFirst = Reader.U8();
				Head->LoopLast = Reader.U8();
			}
			Volume.Marks = Reader.U8();
			Pan.Marks = Reader.U8();

			FArticulation Lines;
			Lines.Volume = LineOf(Volume, VolumePoints, 0, 0x200);
			Lines.Pan = LineOf(Pan, PanPoints, 0x20, 0x400);
			Lines.Vibrato.Wave = Reader.U8();
			Reader.Skip(1);
			Lines.Vibrato.Depth = static_cast<uint16>(static_cast<int8>(Reader.U8()) * 4);
			Lines.Vibrato.Speed = static_cast<uint16>(static_cast<int8>(Reader.U8()) * 16);
			Lines.Volume.Fade = static_cast<uint16>(((Reader.U16() + 1) / 2 + 8) / 16);
			return Lines;
		}

		FLoneSample ReadSampleHead(FByteReader Reader)
		{
			constexpr uint8 Loops = 1;
			constexpr uint8 Turns = 2;
			constexpr uint8 Wide = 0x10;

			FLoneSample Head;
			Head.Form.Count = Reader.U32();
			if (Head.Form.Count == 0)
			{
				return Head;
			}
			Head.Form.LoopStart = Reader.U32();
			Head.Form.LoopEnd = Head.Form.LoopStart + Reader.U32();
			Head.Sample.Volume = WideVolume(Reader.U8());
			const auto Finer = static_cast<int8>(Reader.U8());
			const uint8 Marks = Reader.U8();
			Head.Sample.Pan = static_cast<uint16>(Reader.U8() << 7);
			Head.Sample.Rate = ModulePitch::RaisedRate(static_cast<int8>(Reader.U8()), Finer);
			Head.Form.bTurns = (Marks & Turns) != 0;
			Head.Form.bLoops = Head.Form.bTurns || (Marks & Loops) != 0;
			Head.Form.bWide = (Marks & Wide) != 0;
			Head.Form.Differences = EDifferences::OfValues;
			CountInValues(Head.Form);
			return Head;
		}
	}

	bool ReadFastInstrument(FByteReader& Reader, FPatternRoom& Heads, FInstrument& Instrument)
	{
		constexpr std::size_t SizeOfSize = 4;
		constexpr std::size_t CountPlace = 0x17;
		constexpr std::size_t KeysPlace = 0x1d;
		constexpr std::size_t KeyCount = 96;
		constexpr std::size_t LowestKey = 12;
		constexpr std::size_t LinesPlace = 0x7d;

		const std::size_t Size = Reader.U32();
		const std::span<const uint8> Told = Reader.Take(std::max(Size, SizeOfSize) - SizeOfSize);
		const std::span<const uint8> Head = Heads.Put(Told).Rest();
		FByteReader Counts(Head, CountPlace);
		const std::size_t SampleCount = Counts.U16();
		const std::size_t SampleHeadSize = Counts.U32();
		Instrument.bIsThere = true;
		if (SampleCount == 0 || !Reader.Ok())
		{
			return Reader.Ok();
		}
		std::ranges::copy(Head.subspan(KeysPlace, KeyCount), Instrument.SampleOf.begin() + LowestKey);
		std::vector<FLoneSample> Samples;
		while (Samples.size() < SampleCount && Reader.Ok())
		{
			Samples.push_back(ReadSampleHead(FByteReader(Reader.Take(SampleHeadSize))));
		}
		Instrument.Articulation = ReadArticulation(FByteReader(Head, LinesPlace));
		PutPointsBehind(Instrument.Articulation, SampleCount);
		for (FLoneSample& Each : Samples)
		{
			if (!Reader.Ok() || !FillInstrument(Instrument, Each, Reader))
			{
				return false;
			}
		}
		return true;
	}
}
