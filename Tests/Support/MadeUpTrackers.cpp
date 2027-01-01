#include "Support/MadeUpTrackers.h"

#include "Support/MadeUpTrackerParts.h"

#include <algorithm>
#include <array>

namespace Carrotus::Tests
{
	namespace
	{
		constexpr uint32 Rows = 64;
		constexpr uint32 Patterns = 3;

		/** An order of up to six patterns in a field of Size, filled up with End. */
		uint32 AddOrder(FBytes& Out, FXorShift32& Dice, uint32 Size, uint32 End)
		{
			const uint32 Length = 3 + Dice.Below(4);
			for (uint32 Entry = 0; Entry < Size; ++Entry)
			{
				Out.U8(Entry < Length ? Dice.Below(Patterns) : End);
			}
			return Length;
		}
	}

	FMadeUpWave MakeWave(FXorShift32& Dice, bool bMayBeWide, bool bMayTurn)
	{
		constexpr uint32 Shortest = 1600;
		constexpr uint32 EarliestEnd = 1100;
		FMadeUpWave Wave;
		Wave.Count = Shortest + Dice.Below(2000);
		Wave.Start = 100 + Dice.Below(Wave.Count - 400);
		const uint32 Least = std::max(Wave.Start + 100, EarliestEnd);
		Wave.End = Least + 1 + Dice.Below(Wave.Count - Least);
		Wave.bLoops = Dice.Below(3) != 0;
		Wave.bWide = bMayBeWide && Dice.Below(2) != 0;
		Wave.bTurns = bMayTurn && Wave.bLoops && Dice.Below(2) != 0;
		return Wave;
	}

	void AddValues(FBytes& Out, FXorShift32& Dice, const FMadeUpWave& Wave)
	{
		for (uint32 Index = 0; Index < Wave.Size(); ++Index)
		{
			Out.U8(Dice.Below(256));
		}
	}

	uint32 MakePace(FXorShift32& Dice)
	{
		return Dice.Below(2) != 0 ? 1 + Dice.Below(8) : 60 + Dice.Below(190);
	}

	FMadeUpEffect MakeAmigaEffect(FXorShift32& Dice, uint32 PatternCount, bool bTurns)
	{
		FMadeUpEffect Effect{Dice.Below(16), Dice.Below(256)};
		const uint32 Kind = Effect.Parameter >> 4;
		switch (Effect.Number)
		{
		case 0x9:
			Effect = bTurns ? FMadeUpEffect{0xa, Effect.Parameter} : FMadeUpEffect{0x9, Dice.Below(2)};
			break;
		case 0xb:
			Effect.Parameter = Dice.Below(PatternCount + 2);
			break;
		case 0xd:
			Effect.Parameter = Dice.Below(8);
			break;
		case 0xe:
			if (Kind == 0xd || (bTurns && Kind == 0x9))
			{
				Effect.Parameter = 0xa0 | (Effect.Parameter & 0x0f);
			}
			else if (Kind == 0xe)
			{
				Effect.Parameter = 0xe0 | Dice.Below(3);
			}
			break;
		case 0xf:
			Effect.Parameter = MakePace(Dice);
			break;
		default:
			break;
		}
		return Effect;
	}

	FBytes MakeMultiSong(FXorShift32& Dice)
	{
		constexpr uint32 Channels = 5;
		constexpr uint32 Tracks = 9;
		constexpr uint32 Samples = 4;
		constexpr uint32 AllChannels = 32;

		FBytes Song;
		Song.Text("MTM").U8(0x10).Field("made up", 20).U16(Tracks).U8(Patterns - 1);
		FBytes Order;
		const uint32 Length = AddOrder(Order, Dice, 128, 0);
		const uint32 TextSize = Dice.Below(30);
		Song.U8(Length - 1).U16(TextSize).U8(Samples).U8(0).U8(Rows).U8(Channels);
		for (uint32 Channel = 0; Channel < AllChannels; ++Channel)
		{
			Song.U8(Dice.Below(16));
		}
		std::array<FMadeUpWave, Samples> Waves;
		for (FMadeUpWave& Wave : Waves)
		{
			Wave = MakeWave(Dice, true, false);
			Song.Zeros(22).U32(Wave.Size());
			Song.U32(Wave.bLoops ? Wave.Bytes(Wave.Start) : 0).U32(Wave.bLoops ? Wave.Bytes(Wave.End) : Dice.Below(3));
			Song.U8(Dice.Below(16));
			Song.U8(Dice.Below(70));
			Song.U8(Wave.bWide ? 1 : 0);
		}
		Song.Add(Order);
		for (uint32 Cell = 0; Cell < Tracks * Rows; ++Cell)
		{
			const uint32 Note = Dice.Below(3) == 0 ? 1 + Dice.Below(40) : 0;
			const uint32 Instrument = Dice.Below(3) == 0 ? Dice.Below(Samples + 1) : 0;
			const FMadeUpEffect Effect = Dice.Below(2) != 0 ? MakeAmigaEffect(Dice, Patterns, false) : FMadeUpEffect{};
			Song.U8(Note << 2 | Instrument >> 4).U8(Instrument << 4 | Effect.Number).U8(Effect.Parameter);
		}
		for (uint32 Pattern = 0; Pattern < Patterns; ++Pattern)
		{
			for (uint32 Channel = 0; Channel < AllChannels; ++Channel)
			{
				Song.U16(Channel < Channels ? Dice.Below(Tracks + 1) : 0);
			}
		}
		Song.Zeros(TextSize);
		for (const FMadeUpWave& Wave : Waves)
		{
			AddValues(Song, Dice, Wave);
		}
		return Song;
	}

	FBytes MakeComposerSong(FXorShift32& Dice)
	{
		constexpr uint32 Channels = 8;
		constexpr uint32 Samples = 5;
		constexpr uint32 Limit = 128;

		FBytes Song;
		Song.Text(Dice.Below(2) != 0 ? "if" : "JN").Field("made up", 108).U8(Samples).U8(Patterns).U8(0);
		AddOrder(Song, Dice, Limit, 0xff);
		for (const uint32 Least : {1u, 20u})
		{
			for (uint32 Pattern = 0; Pattern < Limit; ++Pattern)
			{
				Song.U8(Pattern < Patterns ? Least + Dice.Below(Least == 1 ? 7 : 44) : 0);
			}
		}
		std::array<FMadeUpWave, Samples> Waves;
		for (FMadeUpWave& Wave : Waves)
		{
			Wave = MakeWave(Dice, false, false);
			Song.Zeros(13).U32(Wave.Count).U32(Wave.bLoops ? Wave.Start : 0).U32(Wave.bLoops ? Wave.End : 0xfffff);
		}
		for (uint32 Cell = 0; Cell < Patterns * Rows * Channels; ++Cell)
		{
			const uint32 Kind = Dice.Below(4);
			const uint32 Note = 5 + Dice.Below(36);
			const uint32 Instrument = Dice.Below(Samples);
			Song.U8(Kind == 0 ? 0xfe : Kind == 1 ? Note << 2 | Instrument >> 4 : 0xff);
			Song.U8(Instrument << 4 | Dice.Below(16));
			const uint32 Effect = Dice.Below(9);
			Song.U8(Dice.Below(2) != 0 ? 0xff : Effect << 4 | (1 + Dice.Below(15)));
		}
		for (const FMadeUpWave& Wave : Waves)
		{
			AddValues(Song, Dice, Wave);
		}
		return Song;
	}

	FBytes MakeOldScreamSong(FXorShift32& Dice)
	{
		constexpr uint32 Channels = 4;
		constexpr uint32 Samples = 31;
		constexpr uint32 Used = 5;
		constexpr uint32 PlaceSize = 16;
		constexpr uint32 End = 99;
		constexpr uint32 SamplesPlace = 0x30 + Samples * 0x20 + 128 + Patterns * Rows * Channels * 4;

		FBytes Song;
		Song.Field("made up", 20).Text(Dice.Below(2) != 0 ? "!Scream!" : "BMOD2STM").U8(0x1a).U8(2).U8(2).U8(21).U8(0x60).U8(Patterns);
		Song.U8(Dice.Below(66)).Zeros(13);
		FBytes Values;
		for (uint32 Sample = 0; Sample < Samples; ++Sample)
		{
			const FMadeUpWave Wave = Sample < Used ? MakeWave(Dice, false, false) : FMadeUpWave{};
			Song.Zeros(14).U16((SamplesPlace + static_cast<uint32>(Values.All.size())) / PlaceSize).U16(Wave.Count);
			Song.U16(Wave.bLoops ? Wave.Start : 0).U16(Wave.bLoops ? Wave.End : 0xffff);
			Song.U8(Dice.Below(66)).U8(0);
			Song.U16(6000 + Dice.Below(6000)).Zeros(6);
			AddValues(Values, Dice, Wave);
			Values.Zeros((PlaceSize - Values.All.size() % PlaceSize) % PlaceSize);
		}
		AddOrder(Song, Dice, 128, End);
		for (uint32 Cell = 0; Cell < Patterns * Rows * Channels; ++Cell)
		{
			const uint32 Kind = Dice.Below(12);
			const uint32 Note = Kind < 4 ? Dice.Below(4) << 4 | Dice.Below(12) : Kind == 4 ? 0xff : Kind == 5 ? 0xfe : 0;
			const uint32 Volume = Dice.Below(66);
			const uint32 Letter = Dice.Below(2) != 0 ? Dice.Below(16) : 0;
			uint32 Parameter = Dice.Below(256);
			Parameter = Letter == 1 ? (1 + Dice.Below(8)) << 4 : Letter == 2 ? Dice.Below(Patterns + 2) : Letter == 3 ? Dice.Below(8) : Parameter;
			Song.U8(Note).U8(Dice.Below(Used + 1) << 3 | (Volume & 7)).U8((Volume & 0x78) << 1 | Letter).U8(Parameter);
		}
		return Song.Add(Values);
	}

	FBytes MakeFarandoleSong(FXorShift32& Dice)
	{
		constexpr uint32 Channels = 16;
		constexpr uint32 AllSamples = 64;
		constexpr uint32 Limit = 256;

		const uint32 TextSize = Dice.Below(40);
		const uint32 Filling = Dice.Below(5);
		FBytes Song;
		Song.Text("FAR\xfe").Field("made up", 40).U8(13).U8(10).U8(26).U16(0x62 + 0x303 + TextSize + Filling).U8(0x10).Zeros(25);
		Song.U8(2 + Dice.Below(7));
		for (uint32 Channel = 0; Channel < Channels; ++Channel)
		{
			Song.U8(Dice.Below(16));
		}
		Song.Zeros(4).U16(TextSize).Zeros(TextSize);
		const uint32 Length = AddOrder(Song, Dice, Limit, 0xff);
		Song.U8(Patterns).U8(Length).U8(0);
		FBytes Cells;
		for (uint32 Pattern = 0; Pattern < Limit; ++Pattern)
		{
			if (Pattern >= Patterns)
			{
				Song.U16(0);
				continue;
			}
			// What the last one lacks is still there from the one before.
			const uint32 Told = Pattern + 1 < Patterns ? Rows : 10 + Dice.Below(50);
			Song.U16(2 + Told * Channels * 4);
			Cells.U8(Rows - 2 - Dice.Below(20));
			Cells.U8(2 + Dice.Below(7));
			for (uint32 Cell = 0; Cell < Told * Channels; ++Cell)
			{
				Cells.U8(Dice.Below(4) == 0 ? 1 + Dice.Below(40) : 0);
				Cells.U8(Dice.Below(6));
				Cells.U8(Dice.Below(3) == 0 ? 0 : 1 + Dice.Below(16));
				const uint32 Effect = Dice.Below(16);
				Cells.U8(Effect << 4 | (1 + Dice.Below(15)));
			}
		}
		Song.Zeros(Filling).Add(Cells);
		for (uint32 Eight = 0; Eight < AllSamples / 8; ++Eight)
		{
			// Of the instruments the cells call for the third is missing.
			Song.U8(Eight == 0 ? 0x3b : Eight == 7 ? 0x80 : 0);
		}
		for (uint32 Sample = 0; Sample < 6; ++Sample)
		{
			const FMadeUpWave Wave = MakeWave(Dice, true, false);
			Song.Field("made up", 32).U32(Wave.Size()).U8(0).U8(15).U32(Wave.Bytes(Wave.Start)).U32(Wave.Bytes(Wave.End));
			Song.U8(Wave.bWide ? 1 : 0).U8(Wave.bLoops ? 8 : 0);
			AddValues(Song, Dice, Wave);
		}
		return Song;
	}

	std::vector<uint8> MakeUpTrackerSong(ETracker Kind, uint32 Seed)
	{
		constexpr std::array<FBytes (*)(FXorShift32&), TrackerCount> Makers{MakeMultiSong, MakeComposerSong, MakeOldScreamSong, MakeFarandoleSong, MakePolySong, MakeUltraSong, MakeFastSong};
		FXorShift32 Dice(Seed);
		return Makers[static_cast<std::size_t>(Kind)](Dice).All;
	}
}
