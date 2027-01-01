#include "Jazz2/Sound/TrackerReaders.h"

#include <iterator>

namespace Carrotus::Jazz2
{
	namespace
	{
		constexpr std::size_t RowCount = 64;
		using FPackedCell = std::array<uint8, 5>;
		/** What one channel does in one pattern. */
		using FTrack = std::array<FPackedCell, RowCount>;

		FLoneSample ReadSampleHead(FByteReader& Reader, bool bHasRate)
		{
			constexpr std::size_t NamesSize = 32 + 12;
			constexpr uint8 Wide = 4;
			constexpr uint8 Loops = 8;
			constexpr uint8 Turns = 0x10;
			constexpr uint16 UsualRate = 8363;

			FLoneSample Head;
			Reader.Skip(NamesSize);
			Head.Form.LoopStart = Reader.U32();
			Head.Form.LoopEnd = Reader.U32();
			const uint32 Start = Reader.U32();
			Head.Form.Count = Reader.U32() - Start;
			Head.Sample.Volume = static_cast<uint16>(Reader.U8() << 7);
			const uint8 Marks = Reader.U8();
			const int32 Finer = Reader.S16();
			Head.Sample.Rate = static_cast<uint32>(Finer + (bHasRate ? Reader.U16() : UsualRate));
			Head.Form.bLoops = (Marks & Loops) != 0;
			Head.Form.bTurns = (Marks & Turns) != 0;
			Head.Form.bWide = (Marks & Wide) != 0;
			if (Head.Form.bWide)
			{
				// Unlike the loop, the length is already counted in values.
				Head.Form.LoopStart /= 2;
				Head.Form.LoopEnd /= 2;
			}
			return Head;
		}

		FTrack ReadTrack(FByteReader& Reader)
		{
			constexpr uint8 Repeated = 0xfc;
			FTrack Track{};
			std::size_t Row = 0;
			while (Row < RowCount && Reader.Ok())
			{
				FPackedCell Cell{Reader.U8()};
				std::size_t Times = 1;
				if (Cell[0] == Repeated)
				{
					Times = Reader.U8();
					Cell[0] = Reader.U8();
				}
				std::generate(Cell.begin() + 1, Cell.end(), [&Reader] { return Reader.U8(); });
				const std::size_t End = std::min(Row + Times, RowCount);
				std::fill(Track.begin() + static_cast<std::ptrdiff_t>(Row), Track.begin() + static_cast<std::ptrdiff_t>(End), Cell);
				Row = End;
			}
			return Track;
		}

		void PutEffect(FModuleCell& Cell, uint8 Effect, uint8 Parameter)
		{
			constexpr uint8 PlaysBackwards = 5;
			constexpr uint8 PutsPan = 0xb;
			constexpr uint8 HoldsRow = 8;

			const uint8 Low = Parameter & 0x0f;
			const auto PutFine = [&](EFineEffect Kind)
			{
				Effect = static_cast<uint8>(EModuleEffect::Fine);
				Parameter = static_cast<uint8>(static_cast<uint8>(Kind) << 4 | Low);
			};
			switch (Effect)
			{
			case PlaysBackwards:
				return;
			case PutsPan:
				PutFine(EFineEffect::Pan);
				break;
			case static_cast<uint8>(EModuleEffect::StartWithin):
				Parameter = static_cast<uint8>(Parameter << 2);
				break;
			case static_cast<uint8>(EModuleEffect::Volume):
				Parameter /= 2;
				break;
			case static_cast<uint8>(EModuleEffect::Fine):
				if (Parameter >> 4 == HoldsRow)
				{
					PutFine(EFineEffect::HoldRow);
				}
				break;
			default:
				break;
			}
			Cell.Effect = Effect;
			Cell.Parameter = Parameter;
		}

		FModuleCell CellOf(const FPackedCell& Packed, uint8 Channel)
		{
			constexpr uint8 HighestNote = 0x48;
			constexpr uint8 LowestNote = 0x24;
			const uint8 Low = Packed[2] & 0x0f;
			const uint8 High = Packed[2] >> 4;
			FModuleCell Cell;
			Cell.Channel = Channel;
			Cell.Note = static_cast<uint8>(Packed[0] != 0 && Packed[0] <= HighestNote ? Packed[0] + LowestNote : 0);
			Cell.Instrument = Packed[1];
			// A cell has two effects. The player knows one, and the greater number wins.
			PutEffect(Cell, std::max(Low, High), Low >= High ? Packed[3] : Packed[4]);
			return Cell;
		}
	}

	TResult<FModule> ReadUltraSong(std::span<const uint8> Bytes)
	{
		constexpr std::size_t VersionPlace = 14;
		constexpr std::size_t NameSize = 32;
		constexpr std::size_t LineSize = 32;
		constexpr std::size_t OrderSize = 256;
		constexpr uint8 FirstWithPans = '3';
		constexpr uint8 FirstWithRates = '4';
		constexpr uint8 UsualPan = 7;

		FByteReader Reader(Bytes, VersionPlace);
		const uint8 Version = Reader.U8();
		if (Version > FirstWithRates)
		{
			return MakeError("music of a kind the game does not play");
		}
		FModule Module = BeginSong(true, 6, 125);
		Module.Name = Reader.Text(NameSize);
		Reader.Skip(Reader.U8() * LineSize);
		std::vector<FLoneSample> Samples(Reader.U8());
		std::ranges::generate(Samples, [&] { return ReadSampleHead(Reader, Version >= FirstWithRates); });
		Module.Order = ReadOrder(Reader, OrderSize);
		const std::size_t Channels = Reader.U8() + std::size_t{1};
		const std::size_t Patterns = Reader.U8() + std::size_t{1};
		if (!Reader.Ok() || Channels > FModule::MaxChannels)
		{
			return MakeError("the music is damaged");
		}
		std::ranges::generate_n(Module.Pans.begin(), static_cast<std::ptrdiff_t>(Channels),
			[&] { return static_cast<uint8>((Version >= FirstWithPans ? Reader.U8() : UsualPan) << 3); });
		// The first channel's tracks for all patterns stand first, then the second's.
		std::vector<FTrack> Tracks;
		std::generate_n(std::back_inserter(Tracks), Channels * Patterns, [&Reader] { return ReadTrack(Reader); });
		for (std::size_t Number = 0; Number < Patterns; ++Number)
		{
			FModulePattern& Pattern = Module.Patterns[Number];
			for (std::size_t Row = 0; Row < RowCount; ++Row)
			{
				BeginRow(Pattern);
				for (std::size_t Channel = 0; Channel < Channels; ++Channel)
				{
					AddCell(Module, Pattern, CellOf(Tracks[Channel * Patterns + Number][Row], static_cast<uint8>(Channel)));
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
