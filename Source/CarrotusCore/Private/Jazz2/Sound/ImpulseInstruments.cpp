#include "Jazz2/Sound/ImpulseInstruments.h"

#include "Jazz2/Sound/InstrumentReader.h"
#include "Jazz2/Sound/TrackerReaders.h"

#include <algorithm>

namespace Carrotus::Jazz2
{
	namespace
	{
		/** One of the lines of an instrument: at most 25 points, of which the first ten are kept. */
		FEnvelope ReadLine(FByteReader Reader, int32 Scale)
		{
			constexpr uint8 On = 1;
			constexpr uint8 Loops = 2;
			constexpr uint8 Holds = 4;
			constexpr int32 SmallStepsInTick = 16;
			const auto Point = [&] { return static_cast<uint8>(Reader.U8() & 0x0f); };

			FEnvelope Line;
			const uint8 Marks = Reader.U8();
			Line.bOn = (Marks & On) != 0;
			Line.bLoops = (Marks & Loops) != 0;
			Line.bHolds = (Marks & Holds) != 0;
			// The original takes their number for that of the last, and so goes on to one that is not there.
			Line.Last = Point();
			Line.LoopFirst = Point();
			Line.LoopLast = Point();
			Line.Held = Point();
			Reader.Skip(1);
			for (FEnvelope::FPoint& Each : std::span(Line.Points).first(FEnvelope::MaxPoints))
			{
				Each.Value = static_cast<int16>(std::min(static_cast<int8>(Reader.U8()) * Scale, 0x7fff));
				Each.Time = static_cast<uint16>(Reader.U16() * SmallStepsInTick);
			}
			return Line;
		}

		/** Numbers the samples an instrument plays by which of its notes comes first, and tells which they are. */
		std::vector<uint8> ReadKeys(FByteReader Reader, FInstrument& Instrument)
		{
			constexpr std::size_t KeyCount = 120;
			std::vector<uint8> Samples;
			for (std::size_t Key = 0; Key < KeyCount; ++Key)
			{
				Reader.Skip(1);
				const uint8 Sample = Reader.U8();
				if (Sample != 0)
				{
					const auto Found = std::ranges::find(Samples, Sample);
					Instrument.SampleOf[Key] = static_cast<uint8>(Found - Samples.begin());
					if (Found == Samples.end())
					{
						Samples.push_back(Sample);
					}
				}
			}
			return Samples;
		}
	}

	bool ReadImpulseSample(std::span<const uint8> Bytes, std::size_t Place, bool bForInstrument, FModuleSample& Sample)
	{
		constexpr uint8 Wide = 2;
		constexpr uint8 Loops = 0x10;
		constexpr uint8 Turns = 0x40;
		constexpr uint8 Signed = 1;
		constexpr uint8 HasPan = 0x80;
		constexpr uint16 RightmostPan = 0x7fff;

		FByteReader Reader(Bytes, Place + 0x12);
		const uint8 Marks = Reader.U8();
		const uint8 Volume = Reader.U8();
		Reader.Skip(26);
		const uint8 Kind = Reader.U8();
		const uint8 Pan = Reader.U8();
		FSampleForm Form;
		Form.Count = Reader.U32();
		Form.LoopStart = Reader.U32();
		Form.LoopEnd = Reader.U32();
		const uint32 Rate = Reader.U32();
		Reader.Skip(8);
		const uint32 Values = Reader.U32();
		if (!Reader.Ok())
		{
			return false;
		}
		if (bForInstrument && Form.Count == 0)
		{
			return true;
		}
		Sample.Rate = Rate;
		Sample.Volume = WideVolume(Volume);
		if ((Pan & HasPan) != 0)
		{
			Sample.Pan = std::min(static_cast<uint16>(Pan << 9), RightmostPan);
		}
		Form.bWide = (Marks & Wide) != 0;
		Form.bUnsigned = (Kind & Signed) == 0;
		Form.bLoops = (Marks & Loops) != 0;
		Form.bTurns = (Marks & Turns) != 0;
		return FillSample(Sample, Form, From(Bytes, Values));
	}

	bool ReadImpulseInstrument(std::span<const uint8> Bytes, std::size_t Place, std::span<const uint32> Samples, FInstrument& Instrument)
	{
		constexpr std::size_t FadePlace = 0x14;
		constexpr std::size_t KeysPlace = 0x40;
		constexpr std::size_t VolumePlace = 0x130;
		constexpr std::size_t PanPlace = 0x182;
		constexpr std::size_t PitchPlace = 0x1d4;
		constexpr int32 MostFade = 0x7fff;

		Instrument.bIsThere = true;
		if (FByteReader(Bytes, Place).Text(4) != "IMPI")
		{
			return true;
		}
		FArticulation& Lines = Instrument.Articulation;
		Lines.Volume = ReadLine(FByteReader(Bytes, Place + VolumePlace), 0x200);
		Lines.Pan = ReadLine(FByteReader(Bytes, Place + PanPlace), 0x400);
		Lines.Pitch = ReadLine(FByteReader(Bytes, Place + PitchPlace), 0x80);
		// So the original has it.
		Lines.Pitch.bHolds = Lines.Pan.bHolds;
		Lines.Volume.Fade = static_cast<uint16>(std::min<int32>(static_cast<uint16>(FByteReader(Bytes, Place + FadePlace).U16() * 2), MostFade));
		for (const uint8 Number : ReadKeys(FByteReader(Bytes, Place + KeysPlace), Instrument))
		{
			FModuleSample& Sample = Instrument.Samples.emplace_back();
			if (Number <= Samples.size() && !ReadImpulseSample(Bytes, Samples[Number - std::size_t{1}], true, Sample))
			{
				return false;
			}
		}
		PutPointsBehind(Lines, Instrument.Samples.size());
		return true;
	}
}
