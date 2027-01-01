#include "Jazz2/Sound/InstrumentReader.h"
#include "Jazz2/Sound/TrackerReaders.h"

#include <algorithm>

namespace Carrotus::Jazz2
{
	namespace
	{
		/** Places in the file are counted in sixteens of bytes. */
		constexpr std::size_t PlaceSize = 16;
		constexpr std::size_t RowCount = 64;

		/** The numbers a cell left out stand for the channel's last ones, through all patterns in the order they are first played. */
		struct FLastOfChannel
		{
			uint8 Instrument = 0;
			uint8 Volume = 0;
			uint8 Letter = 0;
			uint8 Slide = 0;
		};
		using FLastOfChannels = std::array<FLastOfChannel, FModule::MaxChannels>;
		constexpr uint8 AsLast = 0xff;

		struct FScreamHead
		{
			uint16 Marks = 0;
			bool bUnsigned = false;
			std::vector<uint16> Instruments;
			std::vector<uint16> Patterns;
			/** Those a song can have cells for: one more than it says it has. */
			int32 ChannelLimit = 0;
		};

		uint8 PanOf(uint8 Setting, uint8 Pan)
		{
			constexpr uint8 HasPan = 0x20;
			constexpr uint8 FirstOnTheRight = 8;
			if ((Pan & HasPan) != 0)
			{
				return static_cast<uint8>((Pan & 0x0f) << 3);
			}
			return Setting < FirstOnTheRight ? PanLeft : PanRight;
		}

		bool ReadHead(FByteReader& Reader, FModule& Module, FScreamHead& Head)
		{
			constexpr std::size_t NameSize = 28;
			constexpr uint8 IsSong = 0x10;
			constexpr uint16 UnsignedValues = 2;
			constexpr uint8 Stereo = 0x80;
			constexpr uint8 PansFollow = 0xfc;
			constexpr uint8 Unused = 0xff;

			Module.Name = Reader.Text(NameSize);
			Reader.Skip(1);
			const bool bIsSong = Reader.U8() == IsSong;
			Reader.Skip(2);
			const std::size_t OrderSize = Reader.U16();
			Head.Instruments.resize(Reader.U16());
			Head.Patterns.resize(Reader.U16());
			Head.Marks = Reader.U16();
			Reader.Skip(2);
			Head.bUnsigned = (Reader.U16() & UnsignedValues) != 0;
			Reader.Skip(4);
			Module.Volume = static_cast<uint8>(Reader.U8() * 2);
			Module.Speed = Reader.U8();
			Module.Tempo = Reader.U8();
			const bool bStereo = (Reader.U8() & Stereo) != 0;
			Reader.Skip(1);
			const bool bPansFollow = Reader.U8() == PansFollow;
			Reader.Skip(10);
			const std::span<const uint8> Settings = Reader.Take(FModule::MaxChannels);
			Module.Order = ReadOrder(Reader, OrderSize);
			std::ranges::generate(Head.Instruments, [&] { return Reader.U16(); });
			std::ranges::generate(Head.Patterns, [&] { return Reader.U16(); });
			std::array<uint8, FModule::MaxChannels> Pans{};
			Pans.fill(PanMiddle);
			if (bPansFollow)
			{
				std::ranges::generate(Pans, [&] { return Reader.U8(); });
			}
			if (!Reader.Ok() || !bIsSong || Head.Instruments.size() > MostInstruments)
			{
				return false;
			}
			const auto Channels = static_cast<std::size_t>(std::ranges::find(Settings, Unused) - Settings.begin());
			Head.ChannelLimit = static_cast<int32>(std::min(Channels + 1, FModule::MaxChannels));
			// The one more is where the bare number says.
			Module.Pans = Pans;
			for (std::size_t Channel = 0; Channel < Channels; ++Channel)
			{
				Module.Pans[Channel] = bStereo ? PanOf(Settings[Channel], Pans[Channel]) : PanMiddle;
			}
			return true;
		}

		bool ReadScreamInstrument(std::span<const uint8> Bytes, std::size_t Place, bool bUnsigned, FInstrument& Instrument)
		{
			constexpr std::size_t MarkPlace = 0x4c;
			constexpr uint8 Loops = 1;
			constexpr uint8 Wide = 4;

			Instrument.bIsThere = true;
			if (FByteReader(Bytes, Place + MarkPlace).Text(4) != "SCRS")
			{
				return true;
			}
			FByteReader Reader(Bytes, Place + 0x0e);
			const std::size_t Values = Reader.U16() * PlaceSize;
			FSampleForm Form;
			Form.Count = Reader.U32();
			Form.LoopStart = Reader.U32();
			Form.LoopEnd = Reader.U32();
			FModuleSample Sample;
			Sample.Volume = WideVolume(Reader.U8());
			Reader.Skip(2);
			const uint8 Marks = Reader.U8();
			Sample.Rate = Reader.U32();
			Form.bLoops = (Marks & Loops) != 0;
			Form.bWide = (Marks & Wide) != 0;
			Form.bUnsigned = bUnsigned;
			const bool bGood = Reader.Ok() && FillSample(Sample, Form, From(Bytes, Values));
			Instrument.Samples.push_back(std::move(Sample));
			return bGood;
		}

		void ReadNote(FByteReader& Reader, FLastOfChannel& Last, FModuleCell& Cell)
		{
			constexpr uint8 Silence = 0xfe;
			constexpr uint8 NoteLimit = 0x7c;
			constexpr uint8 LowestNote = 13;
			const uint8 Note = Reader.U8();
			const uint8 Instrument = Reader.U8();
			if (Note == Silence)
			{
				Cell.Note = FModuleCell::Release;
				Cell.Volume = uint8{0};
				return;
			}
			if (Note < NoteLimit)
			{
				Cell.Note = static_cast<uint8>((Note >> 4) * 12 + (Note & 0x0f) + LowestNote);
			}
			Last.Instrument = Instrument == AsLast ? Last.Instrument : Instrument;
			Cell.Instrument = Last.Instrument;
		}

		FModuleCell ReadCell(FByteReader& Reader, uint8 Fields, FLastOfChannels& Lasts)
		{
			constexpr uint8 HasNote = 0x20;
			constexpr uint8 HasVolume = 0x40;
			constexpr uint8 HasEffect = 0x80;

			FModuleCell Cell;
			Cell.Channel = Fields & 0x1f;
			FLastOfChannel& Last = Lasts[Cell.Channel];
			if ((Fields & HasNote) != 0)
			{
				ReadNote(Reader, Last, Cell);
			}
			if ((Fields & HasVolume) != 0)
			{
				const uint8 Volume = Reader.U8();
				Last.Volume = Volume == AsLast ? Last.Volume : DoubledVolume(static_cast<uint8>(Volume & 0x7f));
				// A note that is let go is silent at once.
				Cell.Volume = static_cast<uint8>(Cell.Volume.value_or(0x7f) & Last.Volume);
			}
			if ((Fields & HasEffect) != 0)
			{
				const uint8 Letter = Reader.U8();
				Last.Letter = Letter == AsLast ? Last.Letter : Letter;
				PutLetterEffect(Cell, static_cast<ELetter>(Last.Letter), Reader.U8(), Last.Slide);
			}
			return Cell;
		}

		void ReadPattern(FByteReader Packed, const FScreamHead& Head, FLastOfChannels& Lasts, FModule& Module, FModulePattern& Pattern)
		{
			for (std::size_t Row = 0; Row < RowCount; ++Row)
			{
				BeginRow(Pattern);
				for (uint8 Fields = Packed.U8(); Fields != 0; Fields = Packed.U8())
				{
					const FModuleCell Cell = ReadCell(Packed, Fields, Lasts);
					if (Cell.Channel < Head.ChannelLimit)
					{
						AddCell(Module, Pattern, Cell);
					}
				}
			}
			BeginRow(Pattern);
		}
	}

	TResult<FModule> ReadScreamSong(std::span<const uint8> Bytes)
	{
		constexpr uint16 KeepsToAmigaLimits = 0x10;
		constexpr std::size_t PatternSize = 0x3040;

		FModule Module;
		FScreamHead Head;
		FByteReader Reader(Bytes);
		if (!ReadHead(Reader, Module, Head))
		{
			return MakeError("the music is damaged");
		}
		Module.bByPeriods = true;
		const FPeriodLimits Limits = (Head.Marks & KeepsToAmigaLimits) != 0 ? AmigaLimits : WideLimits;
		Module.LeastPeriod = Limits.Least;
		Module.MostPeriod = Limits.Most;
		Module.Instruments.resize(std::max(Head.Instruments.size(), std::size_t{1}));
		for (std::size_t Index = 0; Index < Head.Instruments.size(); ++Index)
		{
			if (!ReadScreamInstrument(Bytes, Head.Instruments[Index] * PlaceSize, Head.bUnsigned, Module.Instruments[Index]))
			{
				return MakeError("the music is damaged");
			}
		}
		Module.Patterns.resize(FModule::MaxPatterns);
		FPatternRoom Room(PatternSize);
		FLastOfChannels Lasts{};
		for (const uint8 Number : Module.Order)
		{
			if (Number < Head.Patterns.size() && Module.Patterns[Number].RowStarts.empty())
			{
				FByteReader Start(From(Bytes, Head.Patterns[Number] * PlaceSize));
				const std::size_t Size = Start.U16();
				ReadPattern(Room.PutNext(Start, Size), Head, Lasts, Module, Module.Patterns[Number]);
			}
		}
		return Module;
	}
}
