#include "Jazz2/Sound/FastInstruments.h"

namespace Carrotus::Jazz2
{
	namespace
	{
		struct FFastHead
		{
			std::size_t Channels = 0;
			std::size_t Patterns = 0;
			std::size_t Instruments = 0;
		};

		/** A cell as the file has it; what is left out is as here. */
		struct FPackedCell
		{
			uint8 Note = 0;
			uint8 Instrument = 0;
			/** A volume or an effect that has to do with it, by the upper half. */
			uint8 VolumeColumn = 0;
			uint8 Effect = 0;
			uint8 Parameter = 0;
		};

		FPackedCell ReadPacked(FByteReader& Reader)
		{
			constexpr uint8 LeavesOut = 0x80;
			constexpr uint8 All = 0x1f;
			FPackedCell Cell;
			const uint8 First = Reader.U8();
			const bool bLeavesOut = (First & LeavesOut) != 0;
			const uint8 Fields = bLeavesOut ? First : All;
			uint8 Field = 1;
			for (uint8* const Each : {&Cell.Note, &Cell.Instrument, &Cell.VolumeColumn, &Cell.Effect, &Cell.Parameter})
			{
				if ((Fields & Field) != 0)
				{
					*Each = Each == &Cell.Note && !bLeavesOut ? First : Reader.U8();
				}
				Field = static_cast<uint8>(Field << 1);
			}
			return Cell;
		}

		/** The player has no effects for the volume's column: they are played where a cell has no other. */
		void PutColumnEffect(FModuleCell& Cell, uint8 Column)
		{
			const uint8 Low = Column & 0x0f;
			const auto High = static_cast<uint8>(Column << 4);
			const auto Put = [&Cell](EModuleEffect Effect, uint8 Parameter)
			{
				Cell.Effect = static_cast<uint8>(Effect);
				Cell.Parameter = Parameter;
			};
			const auto PutFine = [&](EFineEffect Effect) { Put(EModuleEffect::Fine, static_cast<uint8>(static_cast<uint8>(Effect) << 4 | Low)); };
			switch (Column >> 4)
			{
			case 0x6:
				Put(EModuleEffect::SlideVolume, Low);
				break;
			case 0x7:
				Put(EModuleEffect::SlideVolume, High);
				break;
			case 0x8:
				PutFine(EFineEffect::SofterOnce);
				break;
			case 0x9:
				PutFine(EFineEffect::LouderOnce);
				break;
			case 0xa:
				Put(EModuleEffect::Vibrato, High);
				break;
			case 0xb:
				Put(EModuleEffect::Vibrato, Low);
				break;
			case 0xc:
				PutFine(EFineEffect::Pan);
				break;
			case 0xf:
				Put(EModuleEffect::Glide, High);
				break;
			default:
				break;
			}
		}

		/** Effects the player does not know are left out, but for two, which it takes for a pan. */
		void PutEffect(FModuleCell& Cell, uint8 Effect, uint8 Parameter)
		{
			constexpr uint8 Pan = static_cast<uint8>(EModuleEffect::Pan);
			constexpr uint8 Volume = static_cast<uint8>(EModuleEffect::Volume);
			constexpr uint8 LastKnown = 0x0f;
			if (Effect == 0x1c || Effect == 0x22)
			{
				Cell.Effect = Pan;
				Cell.Parameter = Parameter;
			}
			else if (Effect <= LastKnown)
			{
				Cell.Effect = Effect;
				Cell.Parameter = Effect == Pan ? static_cast<uint8>(Parameter / 2) : Effect == Volume ? DoubledVolume(Parameter) : Parameter;
			}
		}

		FModuleCell CellOf(const FPackedCell& Packed, uint8 Channel)
		{
			constexpr uint8 LetsGo = 0x14;
			constexpr uint8 Release = 0x61;
			constexpr uint8 LowestNote = 12;
			constexpr uint8 FirstVolume = 0x10;
			constexpr uint8 LastVolume = 0x50;

			FModuleCell Cell;
			Cell.Channel = Channel;
			Cell.Instrument = Packed.Instrument;
			const uint8 Note = Packed.Effect == LetsGo ? Release : Packed.Note;
			if (Note == Release)
			{
				Cell.Note = FModuleCell::Release;
			}
			else if (Note != 0 && Note < Release)
			{
				Cell.Note = Note + LowestNote;
			}
			PutEffect(Cell, Packed.Effect, Packed.Parameter);
			if (Cell.Effect == 0 && Cell.Parameter == 0)
			{
				PutColumnEffect(Cell, Packed.VolumeColumn);
			}
			if (Packed.VolumeColumn >= FirstVolume && Packed.VolumeColumn <= LastVolume)
			{
				Cell.Volume = DoubledVolume(static_cast<uint8>(Packed.VolumeColumn - FirstVolume));
			}
			return Cell;
		}

		bool ReadHead(FByteReader& Reader, FModule& Module, FFastHead& Head)
		{
			constexpr std::size_t OrderSize = 256;
			constexpr uint16 EvenHeights = 1;

			const auto Last = static_cast<uint8>(Reader.U16() - 1);
			Reader.Skip(2);
			Head.Channels = Reader.U16();
			Head.Patterns = Reader.U16();
			Head.Instruments = Reader.U16();
			Module.bByPeriods = (Reader.U16() & EvenHeights) == 0;
			Module.Speed = static_cast<uint8>(Reader.U16());
			Module.Tempo = static_cast<uint8>(Reader.U16());
			Module.Order = ReadFixedOrder(Reader, OrderSize, Last);
			std::ranges::fill_n(Module.Pans.begin(), static_cast<std::ptrdiff_t>(std::min(Head.Channels, Module.Pans.size())), PanMiddle);
			return Reader.Ok() && Head.Channels <= FModule::MaxChannels && Head.Patterns <= FModule::MaxPatterns && Head.Instruments <= MostInstruments;
		}

		bool ReadPattern(FByteReader& Reader, FPatternRoom& Room, std::size_t Channels, FModule& Module, FModulePattern& Pattern)
		{
			constexpr std::size_t UsualHeadSize = 9;
			const std::size_t HeadSize = Reader.U32();
			Reader.Skip(1);
			const int32 Rows = Reader.U16();
			const std::size_t Size = Reader.U16();
			if (Rows == 0 || HeadSize < UsualHeadSize)
			{
				return false;
			}
			Reader.Skip(HeadSize - UsualHeadSize);
			// One without cells has no size, and so sounds like the one read before it.
			FByteReader Cells = Room.Put(Reader.Take(Size));
			// The original keeps the number of rows less one in a byte.
			const int32 LastRow = static_cast<uint8>(Rows - 1);
			for (int32 Row = 0; Row <= LastRow; ++Row)
			{
				BeginRow(Pattern);
				for (std::size_t Channel = 0; Channel < Channels; ++Channel)
				{
					AddCell(Module, Pattern, CellOf(ReadPacked(Cells), static_cast<uint8>(Channel)));
				}
			}
			BeginRow(Pattern);
			return Reader.Ok();
		}
	}

	TResult<FModule> ReadFastSong(std::span<const uint8> Bytes)
	{
		constexpr std::size_t NamePlace = 0x11;
		constexpr std::size_t NameSize = 20;
		constexpr std::size_t VersionPlace = 0x3a;
		constexpr std::size_t HeadPlace = 0x3c;
		constexpr uint16 Version = 0x104;
		constexpr std::size_t PatternSize = 0xc000;

		if (FByteReader(Bytes, VersionPlace).U16() != Version)
		{
			return MakeError("music of a kind the game does not play");
		}
		FModule Module = BeginSong(true, 0, 0);
		Module.LeastPeriod = WideLimits.Least;
		Module.MostPeriod = WideLimits.Most;
		Module.Name = FByteReader(Bytes, NamePlace).Text(NameSize);
		FByteReader Reader(Bytes, HeadPlace);
		const std::size_t HeadSize = Reader.U32();
		FFastHead Head;
		bool bGood = ReadHead(Reader, Module, Head);
		Reader = FByteReader(Bytes, HeadPlace + HeadSize);
		FPatternRoom Room(PatternSize);
		for (std::size_t Number = 0; Number < Head.Patterns && bGood; ++Number)
		{
			bGood = ReadPattern(Reader, Room, Head.Channels, Module, Module.Patterns[Number]);
		}
		FPatternRoom Heads(FastHeadSize);
		for (std::size_t Index = 0; Index < Head.Instruments && bGood; ++Index)
		{
			bGood = ReadFastInstrument(Reader, Heads, Module.Instruments.emplace_back());
		}
		Module.Instruments.resize(std::max(Module.Instruments.size(), std::size_t{1}));
		return bGood ? TResult<FModule>(std::move(Module)) : TResult<FModule>(MakeError("the music is damaged"));
	}
}
