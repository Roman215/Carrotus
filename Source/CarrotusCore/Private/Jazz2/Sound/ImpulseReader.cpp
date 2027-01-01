#include "Jazz2/Sound/ImpulseInstruments.h"
#include "Jazz2/Sound/TrackerReaders.h"

#include <algorithm>

namespace Carrotus::Jazz2
{
	namespace
	{
		struct FImpulseHead
		{
			bool bHasInstruments = false;
			std::vector<uint32> Instruments;
			std::vector<uint32> Samples;
			std::vector<uint32> Patterns;
		};

		/** What a channel's cells said last, which others can call for; it goes on through all patterns in the order they are first played. */
		struct FLastOfChannel
		{
			uint8 Fields = 0;
			uint8 Note = 0;
			uint8 Instrument = 0;
			uint8 Volume = 0;
			uint8 Letter = 0;
			uint8 Parameter = 0;
		};
		/** The file can speak of more channels than are played. */
		constexpr std::size_t ChannelsInFile = 64;
		using FLastOfChannels = std::array<FLastOfChannel, ChannelsInFile>;

		uint8 PanOf(uint8 Setting)
		{
			constexpr uint8 RightmostPan = 64;
			constexpr uint8 AllAround = 0xa0;
			return Setting <= RightmostPan ? DoubledVolume(Setting) : AllAround;
		}

		bool ReadHead(FByteReader& Reader, FModule& Module, FImpulseHead& Head)
		{
			constexpr std::size_t NameSize = 26;
			constexpr uint16 HasInstruments = 4;
			constexpr uint16 EvenHeights = 8;

			Reader.Skip(4);
			Module.Name = Reader.Text(NameSize);
			Reader.Skip(2);
			const std::size_t OrderSize = Reader.U16();
			Head.Instruments.resize(Reader.U16());
			Head.Samples.resize(Reader.U16());
			Head.Patterns.resize(std::min<std::size_t>(Reader.U16(), FModule::MaxPatterns));
			Reader.Skip(4);
			const uint16 Marks = Reader.U16();
			Reader.Skip(2);
			Module.Volume = Reader.U8();
			Reader.Skip(1);
			Module.Speed = Reader.U8();
			Module.Tempo = Reader.U8();
			Reader.Skip(12);
			std::ranges::generate(Module.Pans, [&] { return PanOf(Reader.U8()); });
			// The other channels' pans, and all their volumes.
			Reader.Skip(ChannelsInFile * 2 - FModule::MaxChannels);
			Module.Order = ReadOrder(Reader, OrderSize);
			for (std::vector<uint32>* const Places : {&Head.Instruments, &Head.Samples, &Head.Patterns})
			{
				std::ranges::generate(*Places, [&] { return Reader.U32(); });
			}
			Head.bHasInstruments = (Marks & HasInstruments) != 0;
			Module.bByPeriods = (Marks & EvenHeights) == 0;
			return Reader.Ok() && std::max(Head.Instruments.size(), Head.Samples.size()) <= MostInstruments;
		}

		void ReadNote(uint8 Note, FModuleCell& Cell)
		{
			constexpr uint8 NoteLimit = 0x78;
			constexpr uint8 Cut = 0xfe;
			constexpr uint8 Off = 0xff;
			if (Note == Cut)
			{
				Cell.Volume = uint8{0};
				return;
			}
			Cell.Note = Note == Off ? FModuleCell::Release : static_cast<uint8>(Note < NoteLimit ? Note + 1 : Note);
		}

		/** Whether a letter's slide goes on with the last one's parameter where its own is 0. */
		bool Slides(ELetter Letter)
		{
			return Letter == ELetter::Speed || (Letter >= ELetter::SlideVolume && Letter <= ELetter::Higher) || Letter == ELetter::VibratoAndVolume
				|| Letter == ELetter::GlideAndVolume;
		}

		void PutEffect(FModuleCell& Cell, ELetter Letter, uint8 Parameter, FLastOfChannel& Last)
		{
			constexpr uint8 LeastTempo = 0x20;
			if (Letter == ELetter::Speed)
			{
				Last.Parameter = Parameter != 0 ? Parameter : Last.Parameter;
				PutLetterEffect(Cell, Letter, Last.Parameter, Last.Parameter);
			}
			else if (Letter == ELetter::Tempo && Parameter < LeastTempo)
			{
				// A slide of the tempo is left as it is, and that is a vibrato to the player.
				Cell.Effect = static_cast<uint8>(Letter);
				Cell.Parameter = Parameter;
			}
			else if (Letter != ELetter::FineVibrato)
			{
				PutLetterEffect(Cell, Letter, Parameter, Last.Parameter);
			}
		}

		FModuleCell ReadCell(FByteReader& Reader, uint8 Start, FLastOfChannels& Lasts)
		{
			constexpr uint8 HasNote = 1;
			constexpr uint8 HasInstrument = 2;
			constexpr uint8 HasVolume = 4;
			constexpr uint8 HasEffect = 8;
			constexpr uint8 LastNote = 0x10;
			constexpr uint8 LastInstrument = 0x20;
			constexpr uint8 LastVolume = 0x40;
			constexpr uint8 LastEffect = 0x80;
			constexpr uint8 NewFields = 0x80;
			constexpr uint8 FullVolume = 0x40;
			constexpr uint8 Loudest = 0x7f;

			FModuleCell Cell;
			Cell.Channel = static_cast<uint8>((Start - 1) & (ChannelsInFile - 1));
			FLastOfChannel& Last = Lasts[Cell.Channel];
			Last.Fields = (Start & NewFields) != 0 ? Reader.U8() : Last.Fields;
			const auto Has = [&Last](uint8 Field) { return (Last.Fields & Field) != 0; };
			// A note that is cut stays at 0.
			const auto PutVolume = [&](uint8 Volume) { Cell.Volume = static_cast<uint8>(Cell.Volume.value_or(Loudest) & Volume); };
			if (Has(HasNote))
			{
				ReadNote(Reader.U8(), Cell);
				Last.Note = Cell.Note;
			}
			if (Has(HasInstrument))
			{
				Cell.Instrument = Reader.U8();
				Last.Instrument = Cell.Instrument;
			}
			if (Has(HasVolume))
			{
				Last.Volume = Reader.U8();
				if (Last.Volume <= FullVolume)
				{
					Last.Volume = DoubledVolume(Last.Volume);
					PutVolume(Last.Volume);
				}
			}
			ELetter Letter{};
			uint8 Parameter = 0;
			if (Has(HasEffect))
			{
				Last.Letter = Reader.U8();
				Letter = static_cast<ELetter>(Last.Letter);
				Parameter = Reader.U8();
				Last.Parameter = Slides(Letter) ? Last.Parameter : Parameter;
			}
			if (Has(LastNote))
			{
				Cell.Note = Last.Note;
			}
			if (Has(LastInstrument))
			{
				Cell.Instrument = Last.Instrument;
			}
			// What stands there for other things than a volume is passed over, but taken for one when it is called for again.
			if (Has(LastVolume) && Last.Volume <= Loudest)
			{
				PutVolume(Last.Volume);
			}
			if (Has(LastEffect))
			{
				Letter = static_cast<ELetter>(Last.Letter);
				Parameter = Last.Parameter;
			}
			PutEffect(Cell, Letter, Parameter, Last);
			return Cell;
		}

		void ReadPattern(FByteReader Reader, FPatternRoom& Room, FLastOfChannels& Lasts, FModule& Module, FModulePattern& Pattern)
		{
			const std::size_t Size = Reader.U16();
			const int32 Rows = Reader.U16();
			Reader.Skip(4);
			// Without rows it is like one the file leaves out.
			if (Rows == 0)
			{
				return;
			}
			FByteReader Packed = Room.PutNext(Reader, Size);
			for (int32 Row = 0; Row < Rows; ++Row)
			{
				BeginRow(Pattern);
				for (uint8 Start = Packed.U8(); Start != 0; Start = Packed.U8())
				{
					const FModuleCell Cell = ReadCell(Packed, Start, Lasts);
					if (Cell.Channel < FModule::MaxChannels)
					{
						AddCell(Module, Pattern, Cell);
					}
				}
			}
			BeginRow(Pattern);
		}
	}

	TResult<FModule> ReadImpulseSong(std::span<const uint8> Bytes)
	{
		constexpr std::size_t PatternSize = 0xe000;

		FModule Module;
		FImpulseHead Head;
		FByteReader Reader(Bytes);
		if (!ReadHead(Reader, Module, Head))
		{
			return MakeError("the music is damaged");
		}
		Module.LeastPeriod = WideLimits.Least;
		Module.MostPeriod = WideLimits.Most;
		// Without instruments the cells call the samples themselves.
		const std::vector<uint32>& Places = Head.bHasInstruments ? Head.Instruments : Head.Samples;
		Module.Instruments.resize(std::max(Places.size(), std::size_t{1}));
		for (std::size_t Index = 0; Index < Places.size(); ++Index)
		{
			FInstrument& Instrument = Module.Instruments[Index];
			bool bGood = true;
			if (Head.bHasInstruments)
			{
				bGood = ReadImpulseInstrument(Bytes, Places[Index], Head.Samples, Instrument);
			}
			else if (Instrument.bIsThere = true; FByteReader(Bytes, Places[Index]).Text(4) == "IMPS")
			{
				bGood = ReadImpulseSample(Bytes, Places[Index], false, Instrument.Samples.emplace_back());
			}
			if (!bGood)
			{
				return MakeError("the music is damaged");
			}
		}
		Module.Patterns.resize(FModule::MaxPatterns);
		FPatternRoom Room(PatternSize);
		FLastOfChannels Lasts{};
		for (const uint8 Number : Module.Order)
		{
			if (Number < Head.Patterns.size() && Head.Patterns[Number] != 0 && Module.Patterns[Number].RowStarts.empty())
			{
				ReadPattern(FByteReader(From(Bytes, Head.Patterns[Number])), Room, Lasts, Module, Module.Patterns[Number]);
			}
		}
		return Module;
	}
}
