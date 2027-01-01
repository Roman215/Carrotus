#include "Jazz2/Sound/TrackerReaders.h"

namespace Carrotus::Jazz2
{
	namespace
	{
		constexpr uint8 ChannelCount = 16;

		FModuleCell ReadCell(FByteReader& Reader, uint8 Channel, std::optional<uint8> Speed)
		{
			constexpr int32 LowestNote = 0x30;
			constexpr int32 Loudest = 0x7f;

			const uint8 Note = Reader.U8();
			const uint8 Instrument = Reader.U8();
			const int32 Volume = Reader.U8() - 1;
			const uint8 Effect = Reader.U8();
			FModuleCell Cell;
			Cell.Channel = Channel;
			if (Note != 0)
			{
				Cell.Note = static_cast<uint8>(Note + LowestNote);
				Cell.Instrument = static_cast<uint8>(Instrument + 1);
			}
			// No volume is taken for one below the least, and that comes out as the greatest.
			Cell.Volume = static_cast<uint8>(std::min<int32>(static_cast<uint8>((Volume * 8) | ((Volume >> 6) << 1)), Loudest));
			// Of all effects only the pace is known.
			constexpr auto Pace = static_cast<uint8>(EModuleEffect::Pace);
			if (Speed || Effect >> 4 == Pace)
			{
				Cell.Effect = Pace;
				Cell.Parameter = Speed.value_or(Effect & 0x0f);
			}
			return Cell;
		}

		void ReadPattern(FByteReader Reader, FModule& Module, FModulePattern& Pattern)
		{
			// Where the pattern is left for the next, two rows before its end. The original keeps the number of rows less one in a byte.
			const int32 LastRow = static_cast<uint8>(Reader.U8() + 1);
			const uint8 Speed = Reader.U8();
			for (int32 Row = 0; Row <= LastRow; ++Row)
			{
				BeginRow(Pattern);
				for (uint8 Channel = 0; Channel < ChannelCount; ++Channel)
				{
					AddCell(Module, Pattern, ReadCell(Reader, Channel, Row == 0 && Channel == 0 ? std::optional(Speed) : std::nullopt));
				}
			}
			BeginRow(Pattern);
		}

		bool ReadSample(FByteReader& Reader, FInstrument& Instrument)
		{
			constexpr std::size_t NameSize = 32;
			constexpr uint8 Wide = 1;
			constexpr uint8 Loops = 8;

			FLoneSample Head;
			Reader.Skip(NameSize);
			Head.Form.Count = Reader.U32();
			Reader.Skip(2);
			Head.Form.LoopStart = Reader.U32();
			Head.Form.LoopEnd = Reader.U32();
			Head.Form.bWide = (Reader.U8() & Wide) != 0;
			Head.Form.bLoops = (Reader.U8() & Loops) != 0;
			CountInValues(Head.Form);
			Head.Sample.Rate = 0x205f;
			Head.Sample.Volume = 0x7fff;
			return Reader.Ok() && FillInstrument(Instrument, Head, Reader);
		}
	}

	TResult<FModule> ReadFarandoleSong(std::span<const uint8> Bytes)
	{
		constexpr std::size_t MarkSize = 4;
		constexpr std::size_t NameSize = 32;
		constexpr std::size_t PatternsPlace = 0x2f;
		constexpr std::size_t SpeedPlace = 0x4b;
		constexpr std::size_t TextSizePlace = 0x60;
		constexpr std::size_t OrderSize = 256;
		constexpr std::size_t PatternCount = 255;
		constexpr std::size_t PatternSize = 0x1002;
		constexpr std::size_t SampleCount = 64;

		FModule Module = BeginSong(false, 0, 80);
		Module.Name = FByteReader(Bytes, MarkSize).Text(NameSize);
		FByteReader Head(Bytes, SpeedPlace);
		Module.Speed = Head.U8();
		std::ranges::generate_n(Module.Pans.begin(), ChannelCount, [&Head] { return static_cast<uint8>(Head.U8() << 3); });
		const std::size_t TextSize = FByteReader(Bytes, TextSizePlace).U16();
		FByteReader Lists(Bytes, TextSizePlace + 2 + TextSize);
		const std::span<const uint8> Order = Lists.Take(OrderSize);
		Lists.Skip(1);
		FByteReader Entries(Order);
		Module.Order = ReadFixedOrder(Entries, OrderSize, static_cast<uint8>(Lists.U8() - 1));
		Lists.Skip(1);
		FByteReader Reader(Bytes, FByteReader(Bytes, PatternsPlace).U16());
		FPatternRoom Room(PatternSize);
		for (std::size_t Number = 0; Number < PatternCount; ++Number)
		{
			if (const std::size_t Size = Lists.U16(); Size != 0)
			{
				ReadPattern(Room.Put(Reader.Take(Size)), Module, Module.Patterns[Number]);
			}
		}
		const std::span<const uint8> IsThere = Reader.Take(SampleCount / 8);
		bool bGood = Lists.Ok() && Reader.Ok();
		Module.Instruments.resize(SampleCount);
		for (std::size_t Index = 0; Index < SampleCount && bGood; ++Index)
		{
			if ((IsThere[Index / 8] >> Index % 8 & 1) != 0)
			{
				bGood = ReadSample(Reader, Module.Instruments[Index]);
			}
		}
		return bGood ? TResult<FModule>(std::move(Module)) : TResult<FModule>(MakeError("the music is damaged"));
	}
}
