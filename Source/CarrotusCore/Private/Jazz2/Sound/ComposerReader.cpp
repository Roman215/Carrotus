#include "Jazz2/Sound/TrackerReaders.h"

namespace Carrotus::Jazz2
{
	namespace
	{
		constexpr std::size_t PatternLimit = 128;
		constexpr uint8 ChannelCount = 8;

		FLoneSample ReadSampleHead(FByteReader& Reader)
		{
			constexpr std::size_t NameSize = 13;
			constexpr uint32 NoLoop = 0xfffff;

			FLoneSample Head;
			Reader.Skip(NameSize);
			Head.Form.Count = Reader.U32();
			Head.Form.LoopStart = Reader.U32();
			Head.Form.LoopEnd = Reader.U32();
			Head.Form.bLoops = Head.Form.LoopEnd != NoLoop;
			Head.Form.bUnsigned = true;
			Head.Sample.Rate = 0x2100;
			Head.Sample.Volume = 0x7800;
			return Head;
		}

		void PutEffect(FModuleCell& Cell, uint8 Command, uint8 Parameter)
		{
			constexpr uint8 PaceCommand = 5;
			constexpr std::array Effects{EModuleEffect::Higher, EModuleEffect::Lower, EModuleEffect::Glide, EModuleEffect::Fine, EModuleEffect::Vibrato,
				EModuleEffect::Pace};
			if (Command > PaceCommand)
			{
				return;
			}
			const EModuleEffect Effect = Effects[Command];
			Cell.Effect = static_cast<uint8>(Effect);
			Cell.Parameter = Parameter;
			if (Effect == EModuleEffect::Fine)
			{
				Cell.Parameter |= static_cast<uint8>(static_cast<uint8>(EFineEffect::Higher) << 4);
			}
			else if (Effect == EModuleEffect::Vibrato)
			{
				Cell.Parameter = static_cast<uint8>(Parameter << 4 | 1);
			}
		}

		FModuleCell ReadCell(FByteReader& Reader, uint8 Channel, std::optional<uint8> Speed)
		{
			constexpr uint8 OnlyVolume = 0xfe;
			constexpr uint8 Nothing = 0xff;
			constexpr uint8 LowestNote = 37;
			constexpr uint8 PaceCommand = 5;

			const uint8 First = Reader.U8();
			const uint8 Second = Reader.U8();
			const uint8 Third = Reader.U8();
			FModuleCell Cell;
			Cell.Channel = Channel;
			if (First < OnlyVolume)
			{
				Cell.Note = static_cast<uint8>((First >> 2) + LowestNote);
				Cell.Instrument = static_cast<uint8>((Second >> 4 | (First & 3) << 4) + 1);
			}
			if (First != Nothing)
			{
				Cell.Volume = static_cast<uint8>((Second & 0x0f) << 3);
			}
			if (Speed)
			{
				PutEffect(Cell, PaceCommand, *Speed);
			}
			else
			{
				// A cell without an effect is told to slide by nothing.
				PutEffect(Cell, Third == Nothing ? 0 : Third >> 4, Third == Nothing ? 0 : Third & 0x0f);
			}
			return Cell;
		}
	}

	TResult<FModule> ReadComposerSong(std::span<const uint8> Bytes)
	{
		constexpr std::size_t MarkSize = 2;
		constexpr std::size_t NameSize = 32;
		constexpr std::size_t TextSize = 108;
		constexpr std::size_t PatternSize = 0x600;

		FByteReader Reader(Bytes, MarkSize);
		FModule Module = BeginSong(false, 3, 80);
		Module.Name = Reader.Text(NameSize);
		Reader.Skip(TextSize - NameSize);
		std::vector<FLoneSample> Samples(Reader.U8());
		const std::size_t PatternCount = Reader.U8();
		Reader.Skip(1);
		Module.Order = ReadOrder(Reader, PatternLimit);
		const std::span<const uint8> Speeds = Reader.Take(PatternLimit);
		const std::span<const uint8> LastRows = Reader.Take(PatternLimit);
		if (!Reader.Ok() || PatternCount > PatternLimit)
		{
			return MakeError("the music is damaged");
		}
		for (std::size_t Channel = 0; Channel < ChannelCount; ++Channel)
		{
			Module.Pans[Channel] = Channel % 2 == 0 ? PanLeft : PanRight;
		}
		std::ranges::generate(Samples, [&Reader] { return ReadSampleHead(Reader); });
		for (std::size_t Number = 0; Number < PatternCount; ++Number)
		{
			FByteReader Cells(Reader.Take(PatternSize));
			FModulePattern& Pattern = Module.Patterns[Number];
			for (int32 Row = 0; Row <= LastRows[Number]; ++Row)
			{
				BeginRow(Pattern);
				for (uint8 Channel = 0; Channel < ChannelCount; ++Channel)
				{
					// Where another kind has its speed in the head, this has one for every pattern.
					AddCell(Module, Pattern, ReadCell(Cells, Channel, Row == 0 && Channel == 0 ? std::optional(Speeds[Number]) : std::nullopt));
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
