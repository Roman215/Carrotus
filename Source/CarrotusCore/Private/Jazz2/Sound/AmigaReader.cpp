#include "Jazz2/Sound/TrackerReaders.h"

#include <algorithm>
#include <iterator>

namespace Carrotus::Jazz2
{
	namespace
	{
		constexpr std::size_t RowCount = 64;
		constexpr std::size_t OrderSize = 128;

		/** Told by a word behind the order; 0 for a song of an unknown kind. */
		std::size_t ChannelsOf(std::string_view Word)
		{
			const auto Digit = [Word](std::size_t Place) { return static_cast<std::size_t>(std::clamp<int32>(Word[Place] - '0', 0, 9)); };
			if (Word.size() != 4)
			{
				return 0;
			}
			if (Word.substr(2) == "CH")
			{
				return Digit(0) * 10 + Digit(1);
			}
			if (Word.substr(1) == "CHN")
			{
				return Digit(0);
			}
			if (Word == "CD81")
			{
				return 8;
			}
			return Word == "M.K." || Word == "M!K!" || Word == "FLT4" ? 4 : 0;
		}

		/** The Amiga's numbers have their upper byte first, and count its words. */
		uint32 ReadLength(FByteReader& Reader)
		{
			const uint32 High = Reader.U8();
			return (High << 8 | Reader.U8()) * 2;
		}

		FLoneSample ReadSampleHead(FByteReader& Reader, const FAmigaTuning& Tuning)
		{
			constexpr std::size_t NameSize = 22;
			constexpr uint32 ShortestLoopEnd = 3;

			FLoneSample Head;
			Reader.Skip(NameSize);
			Head.Form.Count = ReadLength(Reader);
			Head.Sample.Rate = Tuning.Rates[Reader.U8() % Tuning.Rates.size()];
			Head.Sample.Volume = WideVolume(Reader.U8());
			Head.Form.LoopStart = ReadLength(Reader);
			Head.Form.LoopEnd = Head.Form.LoopStart + ReadLength(Reader);
			// A loop of a single word stands for none; the original only finds one that begins with the sample.
			Head.Form.bLoops = Head.Form.LoopEnd >= ShortestLoopEnd;
			return Head;
		}

		FModuleCell ReadCell(FByteReader& Reader, uint8 Channel, const FAmigaTuning& Tuning)
		{
			constexpr uint8 LowestNote = 12;
			constexpr uint8 HighInstrument = 0x10;

			const uint8 First = Reader.U8();
			const int32 Period = (First & 0x0f) << 8 | Reader.U8();
			const uint8 Third = Reader.U8();
			FModuleCell Cell;
			Cell.Channel = Channel;
			Cell.Instrument = static_cast<uint8>((First & HighInstrument) | Third >> 4);
			Cell.Effect = Third & 0x0f;
			Cell.Parameter = Reader.U8();
			if (static_cast<EModuleEffect>(Cell.Effect) == EModuleEffect::Volume)
			{
				Cell.Parameter = DoubledVolume(Cell.Parameter);
			}
			if (Period != 0)
			{
				const auto Found = std::ranges::find_if(Tuning.Periods, [Period](uint16 Each) { return Each <= Period; });
				Cell.Note = static_cast<uint8>(Found - Tuning.Periods.begin() + LowestNote);
			}
			return Cell;
		}
	}

	TResult<FModule> ReadAmigaSong(std::span<const uint8> Bytes, const FAmigaTuning& Tuning)
	{
		constexpr std::size_t NameSize = 20;
		constexpr std::size_t SampleCount = 31;
		constexpr std::size_t PansInTurn = 4;

		FModule Module = BeginSong(true, 6, 125);
		FByteReader Reader(Bytes);
		Module.Name = Reader.Text(NameSize);
		std::vector<FLoneSample> Samples;
		std::generate_n(std::back_inserter(Samples), SampleCount, [&] { return ReadSampleHead(Reader, Tuning); });
		const std::size_t Length = Reader.U8();
		Reader.Skip(1);
		const std::span<const uint8> Order = Reader.Take(OrderSize);
		const std::span<const uint8> Word = Reader.Take(4);
		const std::size_t Channels = ChannelsOf({reinterpret_cast<const char*>(Word.data()), Word.size()});
		if (!Reader.Ok() || Channels == 0 || Channels > FModule::MaxChannels || Length == 0 || Length > OrderSize)
		{
			return MakeError("music of a kind the game does not play");
		}
		if (Tuning.Rates.front() == 0)
		{
			return MakeError("this music is tuned by the game's program, which is missing");
		}
		for (std::size_t Channel = 0; Channel < Channels; ++Channel)
		{
			Module.Pans[Channel] = Channel % PansInTurn == 0 || Channel % PansInTurn == 3 ? PanLeft : PanRight;
		}
		Module.Order.assign(Order.begin(), Order.begin() + static_cast<std::ptrdiff_t>(Length));
		// Also those the song never comes to stand before the samples.
		for (std::size_t Number = 0; Number <= std::ranges::max(Order); ++Number)
		{
			FModulePattern& Pattern = Module.Patterns[Number];
			for (std::size_t Row = 0; Row < RowCount; ++Row)
			{
				BeginRow(Pattern);
				for (std::size_t Channel = 0; Channel < Channels; ++Channel)
				{
					AddCell(Module, Pattern, ReadCell(Reader, static_cast<uint8>(Channel), Tuning));
				}
			}
			BeginRow(Pattern);
		}
		if (!Reader.Ok() || !AddInstruments(Module, Samples, Reader))
		{
			return MakeError("the music is damaged");
		}
		return Module;
	}
}
