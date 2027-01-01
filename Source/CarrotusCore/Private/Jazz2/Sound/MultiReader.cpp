#include "Jazz2/Sound/TrackerReaders.h"

namespace Carrotus::Jazz2
{
	namespace
	{
		constexpr std::size_t RowCount = 64;
		constexpr std::size_t CellSize = 3;
		constexpr std::size_t TrackSize = RowCount * CellSize;

		FLoneSample ReadSampleHead(FByteReader& Reader, const FAmigaTuning& Tuning)
		{
			constexpr std::size_t NameSize = 22;
			constexpr uint8 Wide = 1;
			constexpr uint32 ShortestLoopEnd = 3;

			FLoneSample Head;
			Reader.Skip(NameSize);
			Head.Form.Count = Reader.U32();
			Head.Form.LoopStart = Reader.U32();
			Head.Form.LoopEnd = Reader.U32();
			Head.Sample.Rate = Tuning.Rates[Reader.U8() % Tuning.Rates.size()];
			Head.Sample.Volume = WideVolume(Reader.U8());
			Head.Form.bWide = (Reader.U8() & Wide) != 0;
			Head.Form.bUnsigned = true;
			CountInValues(Head.Form);
			Head.Form.bLoops = Head.Form.LoopEnd >= ShortestLoopEnd;
			return Head;
		}

		FModuleCell ReadCell(FByteReader Reader, uint8 Channel)
		{
			constexpr uint8 LowestNote = 37;

			const uint8 First = Reader.U8();
			const uint8 Second = Reader.U8();
			FModuleCell Cell;
			Cell.Channel = Channel;
			Cell.Note = static_cast<uint8>(First >> 2 != 0 ? (First >> 2) + LowestNote : 0);
			Cell.Instrument = static_cast<uint8>((First & 3) << 4 | Second >> 4);
			Cell.Effect = Second & 0x0f;
			Cell.Parameter = Reader.U8();
			if (static_cast<EModuleEffect>(Cell.Effect) == EModuleEffect::Volume)
			{
				Cell.Parameter = DoubledVolume(Cell.Parameter);
			}
			return Cell;
		}
	}

	TResult<FModule> ReadMultiSong(std::span<const uint8> Bytes, const FAmigaTuning& Tuning)
	{
		constexpr std::size_t MarkSize = 4;
		constexpr std::size_t NameSize = 20;
		constexpr std::size_t OrderSize = 128;

		FByteReader Reader(Bytes, MarkSize);
		FModule Module = BeginSong(true, 6, 125);
		Module.Name = Reader.Text(NameSize);
		const std::size_t TrackCount = Reader.U16();
		const std::size_t PatternCount = Reader.U8() + std::size_t{1};
		const uint8 LastEntry = Reader.U8();
		const std::size_t TextSize = Reader.U16();
		std::vector<FLoneSample> Samples(Reader.U8());
		Reader.Skip(3);
		std::ranges::generate(Module.Pans, [&Reader] { return static_cast<uint8>(Reader.U8() << 3); });
		std::ranges::generate(Samples, [&] { return ReadSampleHead(Reader, Tuning); });
		Module.Order = ReadFixedOrder(Reader, OrderSize, LastEntry);
		const std::size_t Tracks = Reader.Where();
		Reader.Skip(TrackCount * TrackSize);
		for (std::size_t Number = 0; Number < PatternCount; ++Number)
		{
			std::array<uint16, FModule::MaxChannels> TrackOf{};
			std::ranges::generate(TrackOf, [&Reader] { return Reader.U16(); });
			FModulePattern& Pattern = Module.Patterns[Number];
			for (std::size_t Row = 0; Row < RowCount; ++Row)
			{
				BeginRow(Pattern);
				for (std::size_t Channel = 0; Channel < TrackOf.size(); ++Channel)
				{
					if (TrackOf[Channel] != 0)
					{
						const std::size_t Place = Tracks + (TrackOf[Channel] - std::size_t{1}) * TrackSize + Row * CellSize;
						AddCell(Module, Pattern, ReadCell(FByteReader(From(Bytes, Place)), static_cast<uint8>(Channel)));
					}
				}
			}
			BeginRow(Pattern);
		}
		Reader.Skip(TextSize);
		if (Tuning.Rates.front() == 0)
		{
			return MakeError("this music is tuned by the game's program, which is missing");
		}
		if (!Reader.Ok() || !AddInstruments(Module, Samples, Reader))
		{
			return MakeError("the music is damaged");
		}
		return Module;
	}
}
