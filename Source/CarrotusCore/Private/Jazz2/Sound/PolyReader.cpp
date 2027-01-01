#include "Jazz2/Sound/TrackerReaders.h"

namespace Carrotus::Jazz2
{
	namespace
	{
		/** Places of patterns are counted in sixteens of bytes. */
		constexpr uint32 PlaceSize = 16;
		constexpr std::size_t RowCount = 64;
		constexpr std::size_t MostPatterns = 128;

		/** What a channel's slides said last; it goes on through all patterns in the order they are first played. */
		using FLastSlides = std::array<uint8, FModule::MaxChannels>;

		struct FPolyHead
		{
			std::size_t Instruments = 0;
			std::size_t Patterns = 0;
			/** Where each pattern starts, and by that where the one before ends. */
			std::array<uint16, MostPatterns + 1> Places{};
		};

		bool ReadHead(std::span<const uint8> Bytes, FModule& Module, FPolyHead& Head)
		{
			constexpr std::size_t NameSize = 28;
			constexpr std::size_t CountsPlace = 0x20;
			constexpr std::size_t PansPlace = 0x40;
			constexpr std::size_t OrderPlace = 0x60;
			constexpr std::size_t OrderSize = 256;

			Module.Name = FByteReader(Bytes).Text(NameSize);
			FByteReader Counts(Bytes, CountsPlace);
			const auto Last = static_cast<uint8>(Counts.U16() - 1);
			Head.Instruments = Counts.U16();
			Head.Patterns = Counts.U16();
			const std::size_t Channels = std::min<std::size_t>(Counts.U16(), FModule::MaxChannels);
			FByteReader Pans(Bytes, PansPlace);
			std::ranges::generate_n(Module.Pans.begin(), static_cast<std::ptrdiff_t>(Channels), [&Pans] { return static_cast<uint8>(Pans.U8() << 3); });
			FByteReader Lists(Bytes, OrderPlace);
			Module.Order = ReadFixedOrder(Lists, OrderSize, Last);
			std::ranges::generate_n(Head.Places.begin(), MostPatterns, [&Lists] { return Lists.U16(); });
			return Lists.Ok() && Head.Instruments <= MostInstruments;
		}

		/** False for a damaged one. Place is where its values are, and stays 0 for one that has no sample. */
		bool ReadPolyInstrument(std::span<const uint8> Bytes, FByteReader Reader, FInstrument& Instrument, uint32& Place)
		{
			constexpr uint8 HasSample = 1;
			constexpr uint8 Loops = 4;
			constexpr uint8 Turns = 8;
			constexpr uint8 Wide = 0x10;
			constexpr std::size_t FileNameSize = 12;

			const uint8 Marks = Reader.U8();
			Instrument.bIsThere = true;
			if ((Marks & HasSample) == 0)
			{
				return Reader.Ok();
			}
			FLoneSample Head;
			Reader.Skip(FileNameSize);
			Head.Sample.Volume = WideVolume(Reader.U8());
			Head.Sample.Rate = Reader.U16();
			Reader.Skip(2);
			Place = Reader.U32();
			Head.Form.Count = Reader.U32();
			Head.Form.LoopStart = Reader.U32();
			Head.Form.LoopEnd = Reader.U32();
			Head.Form.bLoops = (Marks & Loops) != 0;
			Head.Form.bTurns = (Marks & Turns) != 0;
			Head.Form.bWide = (Marks & Wide) != 0;
			Head.Form.Differences = EDifferences::OfBytes;
			CountInValues(Head.Form);
			FByteReader Values(From(Bytes, Place));
			return Reader.Ok() && FillInstrument(Instrument, Head, Values);
		}

		void PutEffect(FModuleCell& Cell, uint8 Effect, uint8 Parameter, uint8& LastSlide)
		{
			constexpr uint8 Known = 0x0f;
			if (Effect > Known)
			{
				return;
			}
			const uint8 Kind = Parameter >> 4;
			Cell.Effect = Effect;
			Cell.Parameter = Parameter;
			switch (static_cast<EModuleEffect>(Effect))
			{
			// Up and down are the other way round, and go by the letters of Scream Tracker.
			case EModuleEffect::Higher:
				PutLetterEffect(Cell, ELetter::Lower, Parameter, LastSlide);
				break;
			case EModuleEffect::Lower:
				PutLetterEffect(Cell, ELetter::Higher, Parameter, LastSlide);
				break;
			case EModuleEffect::SlideVolume:
				PutLetterEffect(Cell, ELetter::SlideVolume, Parameter, LastSlide);
				break;
			case EModuleEffect::Volume:
				Cell.Parameter = DoubledVolume(Parameter);
				break;
			case EModuleEffect::Fine:
				if (Kind == static_cast<uint8>(EFineEffect::Higher) || Kind == static_cast<uint8>(EFineEffect::Lower))
				{
					Cell.Parameter = static_cast<uint8>(Parameter ^ 0x30);
				}
				break;
			default:
				break;
			}
		}

		FModuleCell ReadCell(FByteReader& Reader, uint8 Fields, FLastSlides& Lasts)
		{
			constexpr uint8 HasNote = 0x20;
			constexpr uint8 HasEffect = 0x40;
			constexpr uint8 HasVolume = 0x80;
			constexpr uint8 Silence = 0xfe;
			constexpr uint8 HighestNote = 0x60;
			constexpr uint8 LowestNote = 12;
			constexpr uint8 Loudest = 0x7f;

			FModuleCell Cell;
			Cell.Channel = Fields & 0x1f;
			if ((Fields & HasNote) != 0)
			{
				const uint8 Note = Reader.U8();
				Cell.Instrument = Reader.U8();
				if (Note == Silence)
				{
					Cell.Note = FModuleCell::Release;
					Cell.Volume = uint8{0};
				}
				else if (Note <= HighestNote)
				{
					Cell.Note = Note + LowestNote;
				}
			}
			if ((Fields & HasEffect) != 0)
			{
				const uint8 Effect = Reader.U8();
				PutEffect(Cell, Effect, Reader.U8(), Lasts[Cell.Channel]);
			}
			if ((Fields & HasVolume) != 0)
			{
				const auto Volume = static_cast<uint8>(Reader.U8() << 1);
				Cell.Volume = static_cast<uint8>(Cell.Volume.value_or(Loudest) & std::min(Volume, Loudest));
			}
			return Cell;
		}
	}

	TResult<FModule> ReadPolySong(std::span<const uint8> Bytes)
	{
		constexpr std::size_t VersionPlace = 0x1d;
		constexpr uint16 Version = 0x203;
		constexpr std::size_t HeadSize = 0x260;
		constexpr std::size_t InstrumentSize = 0x50;
		constexpr std::size_t PatternSize = 0x3040;

		if (FByteReader(Bytes, VersionPlace).U16() != Version)
		{
			return MakeError("music of a kind the game does not play");
		}
		FModule Module = BeginSong(true, 6, 125);
		FPolyHead Head;
		if (!ReadHead(Bytes, Module, Head))
		{
			return MakeError("the music is damaged");
		}
		Module.Instruments.resize(std::max(Head.Instruments, std::size_t{1}));
		uint32 FirstValues = 0;
		for (std::size_t Index = 0; Index < Head.Instruments; ++Index)
		{
			uint32 Place = 0;
			if (!ReadPolyInstrument(Bytes, FByteReader(Bytes, HeadSize + Index * InstrumentSize), Module.Instruments[Index], Place))
			{
				return MakeError("the music is damaged");
			}
			FirstValues = FirstValues == 0 ? Place : FirstValues;
		}
		// The last pattern ends where the samples start.
		if (FirstValues != 0 && Head.Patterns < Head.Places.size())
		{
			Head.Places[Head.Patterns] = static_cast<uint16>(FirstValues / PlaceSize);
		}
		FPatternRoom Room(PatternSize);
		FLastSlides Lasts{};
		for (const uint8 Number : Module.Order)
		{
			if (Number >= MostPatterns || !Module.Patterns[Number].RowStarts.empty())
			{
				continue;
			}
			const uint32 Size = (uint32{Head.Places[Number + std::size_t{1}]} - Head.Places[Number]) * PlaceSize;
			const std::span<const uint8> Whole = From(Bytes, Head.Places[Number] * std::size_t{PlaceSize});
			FByteReader Reader = Room.Put(Whole.first(std::min<std::size_t>(Whole.size(), Size)));
			FModulePattern& Pattern = Module.Patterns[Number];
			for (std::size_t Row = 0; Row < RowCount; ++Row)
			{
				BeginRow(Pattern);
				for (uint8 Fields = Reader.U8(); Fields != 0; Fields = Reader.U8())
				{
					AddCell(Module, Pattern, ReadCell(Reader, Fields, Lasts));
				}
			}
			BeginRow(Pattern);
		}
		return Module;
	}
}
