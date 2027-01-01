#include "Jazz2/Sound/TrackerReaders.h"

namespace Carrotus::Jazz2
{
	namespace
	{
		constexpr std::size_t PlaceSize = 16;

		FLoneSample ReadSampleHead(FByteReader& Reader, std::size_t& Place)
		{
			constexpr std::size_t NameSize = 14;
			constexpr uint32 NoLoop = 0xffff;

			FLoneSample Head;
			Reader.Skip(NameSize);
			Place = Reader.U16() * PlaceSize;
			Head.Form.Count = Reader.U16();
			Head.Form.LoopStart = Reader.U16();
			Head.Form.LoopEnd = Reader.U16();
			Head.Form.bLoops = Head.Form.LoopEnd != NoLoop;
			Head.Sample.Volume = WideVolume(Reader.U8());
			Reader.Skip(1);
			Head.Sample.Rate = Reader.U16();
			Reader.Skip(6);
			return Head;
		}

		/** Which of the player's effects a letter stands for, A being 1. */
		void PutEffect(FModuleCell& Cell, uint8 Letter, uint8 Parameter)
		{
			const auto Put = [&Cell](EModuleEffect Effect, uint8 Number)
			{
				Cell.Effect = static_cast<uint8>(Effect);
				Cell.Parameter = Number;
			};
			switch (Letter)
			{
			case 1:
				Put(EModuleEffect::Pace, Parameter >> 4);
				break;
			case 2:
				Put(EModuleEffect::GoTo, Parameter);
				break;
			case 3:
				Put(EModuleEffect::NextPattern, Parameter);
				break;
			case 4:
				Put(EModuleEffect::SlideVolume, Parameter);
				break;
			case 5:
				Put(EModuleEffect::Lower, Parameter);
				break;
			case 6:
				Put(EModuleEffect::Higher, Parameter);
				break;
			case 7:
			case 12:
				Put(EModuleEffect::Tremolo, Parameter);
				break;
			case 8:
				Put(EModuleEffect::Pan, Parameter);
				break;
			case 10:
				Put(EModuleEffect::Arpeggio, Parameter);
				break;
			default:
				break;
			}
		}

		FModuleCell ReadCell(FByteReader& Reader, uint8 Channel)
		{
			constexpr int32 LowestNote = 37;
			constexpr int32 Loudest = 0x7f;
			constexpr int32 LoudestTold = 0x40;

			const uint8 First = Reader.U8();
			const uint8 Second = Reader.U8();
			const uint8 Third = Reader.U8();
			FModuleCell Cell;
			Cell.Channel = Channel;
			// An empty cell's ffh is made a note as well, one that lets go of whatever sounds.
			Cell.Note = static_cast<uint8>(First != 0 ? (First >> 4) * 12 + (First & 0x0f) + LowestNote : 0);
			Cell.Instrument = Second >> 3;
			// Doubled first and then held against the limit of what is not: a note in the louder half has its sample's volume.
			const int32 Volume = std::min((Third & 0xf0) + (Second & 7) * 2, Loudest);
			if (Volume <= LoudestTold)
			{
				Cell.Volume = static_cast<uint8>(Volume);
			}
			PutEffect(Cell, Third & 0x0f, Reader.U8());
			return Cell;
		}
	}

	TResult<FModule> ReadOldScreamSong(std::span<const uint8> Bytes)
	{
		constexpr std::size_t NameSize = 20;
		constexpr std::size_t CountPlace = 0x21;
		constexpr std::size_t HeadSize = 0x30;
		constexpr std::size_t SampleCount = 31;
		constexpr std::size_t OrderSize = 128;
		constexpr std::size_t RowCount = 64;
		constexpr uint8 ChannelCount = 4;
		constexpr uint8 End = 99;

		FModule Module = BeginSong(true, 6, 125);
		Module.Name = FByteReader(Bytes).Text(NameSize);
		FByteReader Head(Bytes, CountPlace);
		const std::size_t PatternCount = Head.U8();
		Module.Volume = static_cast<uint8>(Head.U8() * 2);
		std::ranges::fill_n(Module.Pans.begin(), ChannelCount, PanMiddle);
		FByteReader Reader(Bytes, HeadSize);
		std::array<std::size_t, SampleCount> Places{};
		std::vector<FLoneSample> Samples(SampleCount);
		for (std::size_t Index = 0; Index < SampleCount; ++Index)
		{
			Samples[Index] = ReadSampleHead(Reader, Places[Index]);
		}
		const std::span<const uint8> Order = Reader.Take(OrderSize);
		Module.Order.assign(Order.begin(), std::ranges::find(Order, End));
		for (std::size_t Number = 0; Number < PatternCount; ++Number)
		{
			FModulePattern& Pattern = Module.Patterns[Number];
			for (std::size_t Row = 0; Row < RowCount; ++Row)
			{
				BeginRow(Pattern);
				for (uint8 Channel = 0; Channel < ChannelCount; ++Channel)
				{
					AddCell(Module, Pattern, ReadCell(Reader, Channel));
				}
			}
			BeginRow(Pattern);
		}
		bool bGood = Reader.Ok();
		for (std::size_t Index = 0; Index < SampleCount && bGood; ++Index)
		{
			FByteReader Values(From(Bytes, Places[Index]));
			bGood = AddInstruments(Module, std::span(Samples).subspan(Index, 1), Values);
		}
		return bGood ? TResult<FModule>(std::move(Module)) : TResult<FModule>(MakeError("the music is damaged"));
	}
}
