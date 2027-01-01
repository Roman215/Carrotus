#include "Jazz2/Sound/InstrumentReader.h"

#include "Foundation/LittleEndian.h"
#include "Jazz2/Formats/ByteReader.h"

#include <algorithm>

namespace Carrotus::Jazz2
{
	namespace
	{
		FEnvelope ReadEnvelope(FByteReader& Reader)
		{
			constexpr uint8 On = 1;
			constexpr uint8 Holds = 2;
			constexpr uint8 Loops = 4;

			FEnvelope Envelope;
			const uint8 Marks = Reader.U8();
			Reader.Skip(1);
			Envelope.Last = Reader.U8();
			Envelope.Held = Reader.U8();
			Envelope.LoopFirst = Reader.U8();
			Envelope.LoopLast = Reader.U8();
			for (FEnvelope::FPoint& Point : std::span(Envelope.Points).first(FEnvelope::MaxPoints))
			{
				Point.Time = Reader.U16();
				Point.Value = Reader.S16();
			}
			Envelope.Fade = Reader.U16();
			Envelope.bOn = (Marks & On) != 0;
			Envelope.bHolds = (Marks & Holds) != 0;
			Envelope.bLoops = (Marks & Loops) != 0;
			return Envelope;
		}

		FArticulation ReadArticulation(FByteReader& Reader)
		{
			FArticulation Articulation;
			Articulation.Vibrato.Wave = Reader.U8();
			Reader.Skip(2);
			Articulation.Vibrato.Depth = Reader.U16();
			Articulation.Vibrato.Speed = Reader.U16();
			Articulation.Tremolo.Wave = Reader.U8();
			Reader.Skip(2);
			Articulation.Tremolo.Depth = Reader.U16();
			Articulation.Tremolo.Speed = Reader.U16();
			Articulation.Volume = ReadEnvelope(Reader);
			Articulation.Pitch = ReadEnvelope(Reader);
			Articulation.Pan = ReadEnvelope(Reader);
			return Articulation;
		}

		bool IsSound(const FArticulation& Articulation)
		{
			constexpr uint8 Waves = 8;
			const auto IsSoundLine = [](const FEnvelope& Envelope)
			{
				return !Envelope.bOn || std::max({Envelope.Last, Envelope.Held, Envelope.LoopFirst, Envelope.LoopLast}) < FEnvelope::MaxPoints;
			};
			return Articulation.Vibrato.Wave < Waves && Articulation.Tremolo.Wave < Waves && IsSoundLine(Articulation.Volume)
				&& IsSoundLine(Articulation.Pitch) && IsSoundLine(Articulation.Pan);
		}

		/** Marks of a sample: whether it is packed in a way none of the game's songs uses, and what it is played like. */
		namespace SampleMark
		{
			constexpr uint16 Differences = 1;
			constexpr uint16 Unsigned = 2;
			constexpr uint16 SixteenBits = 4;
			constexpr uint16 Loops = 8;
			constexpr uint16 Turns = 0x10;
			constexpr uint16 HasPan = 0x20;
			constexpr uint16 Stereo = 0x40;
			constexpr uint16 LoopsEvenLetGo = 0x80;
			constexpr uint16 Unknown = Differences | Unsigned | Stereo;
		}

		bool ReadSample(std::span<const uint8> Bytes, FModuleSample& Sample)
		{
			constexpr std::size_t NameSize = 32;
			FByteReader Reader(Bytes);
			FByteReader Head(Reader.Take(Reader.U32()));
			Head.Skip(NameSize);
			const uint16 Pan = Head.U16();
			Sample.Volume = std::min<uint16>(Head.U16(), 0x7fff);
			const uint16 Marks = Head.U16();
			Head.Skip(sizeof(uint16));
			FSampleForm Form;
			Form.Count = Head.U32();
			Form.LoopStart = Head.U32();
			Form.LoopEnd = Head.U32();
			Sample.Rate = Head.U32();
			const bool bHasArticulation = Head.U32() != 0;
			if ((Marks & SampleMark::Unknown) != 0)
			{
				return false;
			}
			if ((Marks & SampleMark::HasPan) != 0)
			{
				Sample.Pan = Pan;
			}
			if (bHasArticulation)
			{
				Sample.Articulation = ReadArticulation(Reader);
				if (!IsSound(*Sample.Articulation))
				{
					return false;
				}
			}
			Form.bWide = (Marks & SampleMark::SixteenBits) != 0;
			Form.bLoops = (Marks & SampleMark::Loops) != 0;
			Form.bTurns = (Marks & SampleMark::Turns) != 0;
			const bool bGood = Head.Ok() && Reader.Ok() && FillSample(Sample, Form, Reader.Rest());
			Sample.bLoopsWhileHeld = Sample.bLoops && (Marks & SampleMark::LoopsEvenLetGo) == 0;
			return bGood;
		}

		void AddUp(std::span<int16> Values, bool bHalves)
		{
			uint32 Sum = 0;
			for (int16& Value : Values)
			{
				const auto Difference = static_cast<uint16>(Value);
				if (bHalves)
				{
					const uint32 Low = Sum + (Difference & 0xffu);
					Sum = Low + (Difference >> 8);
					Value = static_cast<int16>((Low & 0xff) | (Sum & 0xff) << 8);
				}
				else
				{
					Sum += Difference;
					Value = static_cast<int16>(Sum);
				}
			}
		}
	}

	bool FillSample(FModuleSample& Sample, const FSampleForm& Form, std::span<const uint8> Bytes)
	{
		constexpr int32 Middle = 0x8000;
		const std::size_t Size = Form.bWide ? 2 : 1;
		if (Bytes.size() / Size < Form.Count)
		{
			return false;
		}
		Sample.LoopStart = Form.LoopStart;
		Sample.LoopEnd = std::min(Form.LoopEnd, Form.Count);
		Sample.bLoops = Form.bLoops && Sample.LoopStart < Sample.LoopEnd;
		Sample.bTurns = Sample.bLoops && Form.bTurns;
		Sample.Values.resize(Form.Count);
		for (std::size_t Index = 0; Index < Sample.Values.size(); ++Index)
		{
			const int32 Value = Form.bWide ? LittleEndian::ReadS16(Bytes, Index * 2) : Bytes[Index] << 8;
			Sample.Values[Index] = static_cast<int16>(Form.bUnsigned ? Value - Middle : Value);
		}
		if (Form.Differences != EDifferences::None)
		{
			AddUp(Sample.Values, Form.bWide && Form.Differences == EDifferences::OfBytes);
		}
		return true;
	}

	FModulePart NextModulePart(FByteReader& Reader)
	{
		constexpr std::size_t NameSize = 4;
		FModulePart Part;
		Part.Name = Reader.Text(NameSize);
		const std::size_t Size = Reader.U32();
		Part.Bytes = Reader.Take(Size);
		// Parts begin at even places, but the last one's filling may be left out.
		if (Reader.Ok() && !Reader.Rest().empty())
		{
			Reader.Skip(Size & 1);
		}
		return Part;
	}

	bool ReadInstrument(std::span<const uint8> Bytes, std::vector<FInstrument>& Instruments)
	{
		constexpr std::size_t NameSize = 32;
		FByteReader Reader(Bytes);
		FByteReader Head(Reader.Take(Reader.U32()));
		const uint8 Bank = Head.U8();
		const uint8 Number = Head.U8();
		FInstrument Instrument;
		Instrument.bIsThere = true;
		Head.Skip(NameSize);
		std::ranges::copy(Head.Take(Instrument.SampleOf.size()), Instrument.SampleOf.begin());
		Instrument.Articulation = ReadArticulation(Head);
		Instrument.Samples.resize(Head.U16());
		if (!Head.Ok() || Bank != 0 || Number >= Instruments.size() || !IsSound(Instrument.Articulation))
		{
			return false;
		}
		for (FModuleSample& Sample : Instrument.Samples)
		{
			const FModulePart Whole = NextModulePart(Reader);
			FByteReader Inside(Whole.Bytes);
			const std::string Kind = Inside.Text(4);
			const FModulePart Part = NextModulePart(Inside);
			if (!Reader.Ok() || Whole.Name != "RIFF" || Kind != "AS  ")
			{
				return false;
			}
			// An instrument can have a sample that is nothing: it is silent.
			if (Part.Name == "SAMP" && !ReadSample(Part.Bytes, Sample))
			{
				return false;
			}
		}
		Instruments[Number] = std::move(Instrument);
		return true;
	}
}
