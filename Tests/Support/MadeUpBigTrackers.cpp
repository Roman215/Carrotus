#include "Support/MadeUpTrackerParts.h"

#include <algorithm>
#include <array>

namespace Carrotus::Tests
{
	namespace
	{
		constexpr uint32 Rows = 64;
		constexpr uint32 Patterns = 3;

		FBytes MakePolyPattern(FXorShift32& Dice, uint32 Channels, uint32 Instruments, bool bTurns)
		{
			FBytes Out;
			for (uint32 Row = 0; Row < Rows; ++Row)
			{
				for (uint32 Channel = 0; Channel < Channels; ++Channel)
				{
					const uint32 Fields = Dice.Below(8) << 5;
					if (Fields == 0)
					{
						continue;
					}
					Out.U8(Fields | Channel);
					if ((Fields & 0x20) != 0)
					{
						const uint32 Kind = Dice.Below(10);
						Out.U8(Kind == 0 ? 0xfe : Kind == 1 ? 0xff : Kind == 2 ? 0x61 : 20 + Dice.Below(36));
						Out.U8(Dice.Below(Instruments + 1));
					}
					if ((Fields & 0x40) != 0)
					{
						FMadeUpEffect Effect = MakeAmigaEffect(Dice, Patterns, bTurns);
						if (Dice.Below(4) == 0)
						{
							// The slides that go on, those that are once with the row, and effects the player does not know.
							constexpr std::array<uint32, 4> Kinds{0x1, 0x2, 0xa, 0x12};
							Effect.Number = Kinds[Dice.Below(4)];
							Effect.Parameter = Dice.Below(3) == 0 ? 0 : 0xe0 | Dice.Below(32);
						}
						Out.U8(Effect.Number).U8(Effect.Parameter);
					}
					if ((Fields & 0x80) != 0)
					{
						Out.U8(Dice.Below(66));
					}
				}
				Out.U8(0);
			}
			Out.Zeros((16 - Out.All.size() % 16) % 16);
			return Out;
		}

		FBytes MakeUltraTrack(FXorShift32& Dice, uint32 Instruments, bool bTurns)
		{
			const auto MakeEffect = [&]
			{
				FMadeUpEffect Effect = Dice.Below(2) != 0 ? MakeAmigaEffect(Dice, Patterns, bTurns) : FMadeUpEffect{};
				// Here a pan has the number of the leap, and a start is counted in quarters of what it is to the player.
				const bool bStarts = Effect.Number == 0x9;
				return FMadeUpEffect{Effect.Number, bStarts ? Effect.Parameter * 64 + Effect.Parameter : Effect.Parameter};
			};
			FBytes Out;
			uint32 Row = 0;
			while (Row < Rows)
			{
				uint32 Times = 1;
				if (Dice.Below(3) == 0)
				{
					Times = std::min(1 + Dice.Below(12), Rows - Row);
					Out.U8(0xfc).U8(Times);
				}
				Row += Times;
				const uint32 Note = Dice.Below(3) == 0 ? 5 + Dice.Below(36) : Dice.Below(12) == 0 ? 0x49 : 0;
				Out.U8(Note);
				Out.U8(Dice.Below(3) == 0 ? Dice.Below(Instruments + 1) : 0);
				const FMadeUpEffect Low = MakeEffect();
				const FMadeUpEffect High = MakeEffect();
				Out.U8(High.Number << 4 | Low.Number).U8(Low.Parameter).U8(High.Parameter);
			}
			return Out;
		}

		void AddFastCell(FBytes& Out, FXorShift32& Dice, uint32 Instruments, bool bTurns)
		{
			const uint32 Kind = Dice.Below(12);
			const uint32 Note = Kind == 0 ? 97 : Kind == 1 ? 98 : Kind < 7 ? 20 + Dice.Below(36) : 0;
			const uint32 Instrument = Dice.Below(Instruments + 1);
			const uint32 Column = Dice.Below(3) == 0 ? 0x10 + Dice.Below(0x44) : Dice.Below(256);
			FMadeUpEffect Effect = MakeAmigaEffect(Dice, Patterns, bTurns);
			if (Dice.Below(6) == 0)
			{
				constexpr std::array<uint32, 5> Kinds{0x1c, 0x22, 0x14, 0x11, 0x1d};
				Effect.Number = Kinds[Dice.Below(5)];
			}
			const uint32 Fields = Dice.Below(33);
			if (Fields == 32)
			{
				Out.U8(Note).U8(Instrument).U8(Column).U8(Effect.Number).U8(Effect.Parameter);
				return;
			}
			// An effect and its parameter are left out together, or the parameter would be another's.
			const uint32 Told = (Fields & 8) != 0 ? Fields | 0x10 : Fields & 0x0f;
			Out.U8(0x80 | Told);
			uint32 Field = 1;
			for (const uint32 Each : {Note, Instrument, Column, Effect.Number, Effect.Parameter})
			{
				if ((Told & Field) != 0)
				{
					Out.U8(Each);
				}
				Field <<= 1;
			}
		}

		/** A line's points, whose number is told elsewhere: up to twelve. */
		void AddPoints(FBytes& Out, FXorShift32& Dice)
		{
			uint32 Time = 0;
			for (int32 Point = 0; Point < 12; ++Point)
			{
				Out.U16(Time).U16(Dice.Below(65));
				Time += 1 + Dice.Below(20);
			}
		}

		FBytes MakeFastInstrument(FXorShift32& Dice, bool bTurns)
		{
			constexpr uint32 HeadSize = 0x107;
			constexpr uint32 SampleHeadSize = 0x28;
			FBytes Head;
			const uint32 Samples = Dice.Below(4) == 0 ? 0 : 1 + Dice.Below(3);
			if (Samples == 0)
			{
				return Head.U32(0x21).Field("empty", 22).U8(0).U16(0).U32(SampleHeadSize);
			}
			Head.U32(HeadSize).Field("made up", 22).U8(0).U16(Samples).U32(SampleHeadSize);
			for (int32 Key = 0; Key < 96; ++Key)
			{
				Head.U8(Dice.Below(Samples));
			}
			AddPoints(Head, Dice);
			AddPoints(Head, Dice);
			std::array<uint32, 2> Counts{2 + Dice.Below(11), 2 + Dice.Below(11)};
			Head.U8(Counts[0]).U8(Counts[1]);
			for (const uint32 Count : Counts)
			{
				Head.U8(Dice.Below(Count));
				const uint32 First = Dice.Below(Count - 1);
				Head.U8(First).U8(First + 1 + Dice.Below(Count - First - 1));
			}
			Head.U8(Dice.Below(8));
			Head.U8(Dice.Below(8));
			Head.U8(Dice.Below(4)).U8(Dice.Below(256));
			Head.U8(Dice.Below(16)).U8(Dice.Below(64));
			Head.U16(Dice.Below(0x1000));
			Head.Zeros(HeadSize - Head.All.size());
			FBytes Values;
			for (uint32 Sample = 0; Sample < Samples; ++Sample)
			{
				if (Dice.Below(8) == 0)
				{
					Head.Zeros(SampleHeadSize);
					continue;
				}
				const FMadeUpWave Wave = MakeWave(Dice, true, bTurns);
				Head.U32(Wave.Size()).U32(Wave.Bytes(Wave.Start)).U32(Wave.Bytes(Wave.End - Wave.Start));
				Head.U8(Dice.Below(66)).U8(Dice.Below(256));
				Head.U8((Wave.bTurns ? 2 : Wave.bLoops ? 1 : 0) | (Wave.bWide ? 0x10 : 0));
				Head.U8(Dice.Below(256)).U8(256 - 12 + Dice.Below(24));
				Head.Zeros(23);
				AddValues(Values, Dice, Wave);
			}
			return Head.Add(Values);
		}
	}

	FBytes MakePolySong(FXorShift32& Dice)
	{
		constexpr uint32 Channels = 6;
		constexpr uint32 Instruments = 5;
		constexpr uint32 Used = 4;
		constexpr uint32 HeadSize = 0x260;
		constexpr uint32 InstrumentSize = 0x50;
		const bool bTurns = Dice.Below(2) != 0;
		const uint32 Length = 3 + Dice.Below(4);

		FBytes Song;
		Song.Field("made up", 28).U8(26).U16(0x203).U8(0).U16(Length).U16(Instruments).U16(Patterns).U16(Channels).U16(0).U16(0).Text("PTMF").Zeros(16);
		for (uint32 Channel = 0; Channel < 32; ++Channel)
		{
			Song.U8(Dice.Below(16));
		}
		for (uint32 Entry = 0; Entry < 256; ++Entry)
		{
			Song.U8(Entry < Length ? Dice.Below(Patterns) : 0);
		}
		FBytes Cells;
		for (uint32 Pattern = 0; Pattern < 128; ++Pattern)
		{
			Song.U16(Pattern < Patterns ? (HeadSize + Instruments * InstrumentSize + static_cast<uint32>(Cells.All.size())) / 16 : 0);
			if (Pattern < Patterns)
			{
				Cells.Add(MakePolyPattern(Dice, Channels, Instruments, bTurns));
			}
		}
		FBytes Values;
		const uint32 ValuesPlace = HeadSize + Instruments * InstrumentSize + static_cast<uint32>(Cells.All.size());
		for (uint32 Instrument = 0; Instrument < Instruments; ++Instrument)
		{
			if (Instrument == Used)
			{
				Song.Zeros(InstrumentSize);
				continue;
			}
			const FMadeUpWave Wave = MakeWave(Dice, true, bTurns);
			Song.U8(1 | (Wave.bLoops ? 4 : 0) | (Wave.bTurns ? 8 : 0) | (Wave.bWide ? 0x10 : 0)).Field("made up", 12).U8(Dice.Below(66));
			Song.U16(6000 + Dice.Below(8000)).U16(0).U32(ValuesPlace + static_cast<uint32>(Values.All.size()));
			Song.U32(Wave.Size()).U32(Wave.Bytes(Wave.Start)).U32(Wave.Bytes(Wave.End)).Zeros(14).Field("made up", 28).Text("PTMS");
			AddValues(Values, Dice, Wave);
		}
		return Song.Add(Cells).Add(Values);
	}

	FBytes MakeUltraSong(FXorShift32& Dice)
	{
		constexpr uint32 Channels = 6;
		constexpr uint32 Instruments = 5;
		const bool bTurns = Dice.Below(2) != 0;
		const uint32 Version = '1' + Dice.Below(4);
		const uint32 Lines = Dice.Below(3);

		FBytes Song;
		Song.Text("MAS_UTrack_V00").U8(Version).Field("made up", 32).U8(Lines).Zeros(Lines * 32).U8(Instruments);
		FBytes Values;
		uint32 Place = 0;
		for (uint32 Instrument = 0; Instrument < Instruments; ++Instrument)
		{
			const FMadeUpWave Wave = MakeWave(Dice, true, bTurns);
			Song.Zeros(44).U32(Wave.Bytes(Wave.Start)).U32(Wave.Bytes(Wave.End)).U32(Place).U32(Place + Wave.Count);
			Song.U8(Dice.Below(256)).U8((Wave.bWide ? 4 : 0) | (Wave.bLoops ? 8 : 0) | (Wave.bTurns ? 0x10 : 0)).U16(Dice.Below(800) - 400);
			Place += Wave.Count;
			if (Version == '4')
			{
				Song.U16(6000 + Dice.Below(6000));
			}
			AddValues(Values, Dice, Wave);
		}
		const uint32 Length = 3 + Dice.Below(4);
		for (uint32 Entry = 0; Entry < 256; ++Entry)
		{
			Song.U8(Entry < Length ? Dice.Below(Patterns) : 0xff);
		}
		Song.U8(Channels - 1).U8(Patterns - 1);
		for (uint32 Channel = 0; Version >= '3' && Channel < Channels; ++Channel)
		{
			Song.U8(Dice.Below(16));
		}
		for (uint32 Track = 0; Track < Channels * Patterns; ++Track)
		{
			Song.Add(MakeUltraTrack(Dice, Instruments, bTurns));
		}
		return Song.Add(Values);
	}

	FBytes MakeFastSong(FXorShift32& Dice)
	{
		constexpr uint32 Channels = 6;
		constexpr uint32 Instruments = 5;
		constexpr uint32 AllPatterns = Patterns + 1;
		const bool bTurns = Dice.Below(2) != 0;
		const uint32 Length = 3 + Dice.Below(4);

		FBytes Song;
		Song.Text("Extended Module: ").Field("made up", 20).U8(26).Field("made up", 20).U16(0x104).U32(0x114);
		Song.U16(Length).U16(0).U16(Channels).U16(AllPatterns).U16(Instruments);
		Song.U16(Dice.Below(2));
		Song.U16(2 + Dice.Below(6));
		Song.U16(90 + Dice.Below(80));
		for (uint32 Entry = 0; Entry < 256; ++Entry)
		{
			Song.U8(Entry < Length ? Dice.Below(AllPatterns) : 0);
		}
		for (uint32 Pattern = 0; Pattern < AllPatterns; ++Pattern)
		{
			// The last has no cells of its own.
			const uint32 Told = Pattern < Patterns ? 16 + Dice.Below(50) : 0;
			FBytes Cells;
			for (uint32 Cell = 0; Cell < Told * Channels; ++Cell)
			{
				AddFastCell(Cells, Dice, Instruments, bTurns);
			}
			Song.U32(9).U8(0).U16(Told != 0 ? Told : 12).U16(static_cast<uint32>(Cells.All.size())).Add(Cells);
		}
		for (uint32 Instrument = 0; Instrument < Instruments; ++Instrument)
		{
			Song.Add(MakeFastInstrument(Dice, bTurns));
		}
		return Song;
	}
}
