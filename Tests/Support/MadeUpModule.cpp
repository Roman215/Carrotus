#include "Support/MadeUpModule.h"

#include "Foundation/Crc32.h"
#include "Support/MadeUpBytes.h"
#include "Support/XorShift32.h"

#include <algorithm>
#include <array>
#include <span>
#include <string_view>

namespace Carrotus::Tests
{
	namespace
	{
		constexpr uint32 Channels = 6;
		constexpr uint32 Instruments = 5;
		constexpr uint32 Rows = 16;

		FBytes Part(std::string_view Name, const FBytes& Contents)
		{
			FBytes Made;
			Made.Text(Name).U32(static_cast<uint32>(Contents.All.size())).Add(Contents);
			return Made.Zeros(Contents.All.size() & 1);
		}

		void AddEnvelope(FBytes& Out, FXorShift32& Dice, int32 Low, int32 High)
		{
			constexpr int32 Points = 10;
			const uint32 Last = 1 + Dice.Below(9);
			const uint32 Held = Dice.Below(Last + 1);
			const uint32 First = Dice.Below(Last);
			Out.U8(Dice.Below(8)).U8(0).U8(Last).U8(Held).U8(First);
			Out.U8(First + 1 + Dice.Below(Last - First));
			uint32 Time = 0;
			for (int32 Point = 0; Point < Points; ++Point)
			{
				Out.U16(Time).U16(static_cast<uint32>(Low + static_cast<int32>(Dice.Below(static_cast<uint32>(High - Low)))));
				Time += 1 + Dice.Below(40);
			}
			Out.U16(Dice.Below(400));
		}

		void AddArticulation(FBytes& Out, FXorShift32& Dice)
		{
			for (const uint32 Depth : {1000u, 12000u})
			{
				const bool bTrembles = Dice.Below(3) == 0;
				Out.U8(Dice.Below(8)).U16(0);
				Out.U16(bTrembles ? Dice.Below(Depth) : 0);
				Out.U16(bTrembles ? Dice.Below(3000) : 0);
			}
			AddEnvelope(Out, Dice, 0, 0x7fff);
			AddEnvelope(Out, Dice, -500, 500);
			AddEnvelope(Out, Dice, -0x7fff, 0x7fff);
		}

		FBytes MakeSample(FXorShift32& Dice, bool bTurns)
		{
			constexpr std::array<uint32, 5> Loops{0, 8, 0x88, 0x98, 0x18};
			const uint32 Size = 400 + Dice.Below(3000);
			// Every loop ends behind the 256th value, as far as effect 9 goes here: the original goes wrong where it leaps over the end.
			const uint32 Start = 160 + Dice.Below(Size - 360);
			const uint32 End = Start + 100 + Dice.Below(Size - Start - 100) + 1;
			const uint32 Wide = Dice.Below(2);
			const bool bMoves = Dice.Below(4) == 0;
			uint32 Marks = Loops[Dice.Below(bTurns ? 5 : 3)] | Wide * 4;
			Marks |= Dice.Below(2) * 0x20;
			FBytes Out;
			Out.U32(0x40).Zeros(32);
			Out.U16(Dice.Below(0x8000));
			Out.U16(Dice.Below(0x8000));
			Out.U16(Marks).U16(0).U32(Size).U32(Start).U32(End);
			Out.U32(4000 + Dice.Below(20000));
			Out.U32(bMoves ? 1 : 0).U32(1);
			FBytes Values;
			for (uint32 Index = 0; Index < Size * (1 + Wide); ++Index)
			{
				Values.U8(Dice.Below(256));
			}
			if (bMoves)
			{
				AddArticulation(Out, Dice);
			}
			return Part("RIFF", FBytes().Text("AS  ").Add(Part("SAMP", Out.Add(Values))));
		}

		FBytes MakeInstrument(FXorShift32& Dice, uint32 Number, bool bTurns)
		{
			constexpr int32 Keys = 128;
			const uint32 Samples = 1 + Dice.Below(2);
			FBytes Head;
			Head.U8(0).U8(Number).Zeros(32);
			for (int32 Key = 0; Key < Keys; ++Key)
			{
				Head.U8(Dice.Below(Samples));
			}
			AddArticulation(Head, Dice);
			Head.U16(Samples);
			FBytes Out;
			Out.U32(static_cast<uint32>(Head.All.size())).Add(Head);
			for (uint32 Sample = 0; Sample < Samples; ++Sample)
			{
				Out.Add(MakeSample(Dice, bTurns));
			}
			return Part("RIFF", FBytes().Text("AI  ").Add(Part("INST", Out)));
		}

		struct FEffect
		{
			uint32 Number = 0;
			uint32 Parameter = 0;

			/** Whether it has the note come later in its row. */
			bool IsLate() const { return Number == 0xe && Parameter >> 4 == 0xd; }
		};

		/** Songs with loops that turn round start no sound within its sample: the original goes wrong there. */
		FEffect MakeEffect(FXorShift32& Dice, uint32 Patterns, bool bTurns)
		{
			// The fine ones have sixteen kinds of their own.
			constexpr std::array<uint32, 19> Effects{0x0, 0x1, 0x2, 0x3, 0x4, 0x5, 0x6, 0x7, 0x8, 0x9, 0xa, 0xc, 0xe, 0xe, 0xe, 0xe, 0xb, 0xd, 0xf};
			FEffect Effect{Effects[Dice.Below(19)]};
			Effect.Parameter = Dice.Below(256);
			if (Effect.Number == 0x9)
			{
				Effect.Parameter = Dice.Below(2);
			}
			else if (Effect.Number == 0xb)
			{
				Effect.Parameter = Dice.Below(Patterns + 2);
			}
			else if (Effect.Number == 0xd)
			{
				Effect.Parameter = Dice.Below(8);
			}
			else if (Effect.Number == 0xf)
			{
				Effect.Parameter = Dice.Below(2) != 0 ? 1 + Dice.Below(8) : 60 + Dice.Below(190);
			}
			else if (Effect.Number == 0xe && Effect.Parameter >> 4 == 0xe)
			{
				Effect.Parameter = 0xe0 | Dice.Below(3);
			}
			else if (bTurns && (Effect.Number == 0x9 || (Effect.Number == 0xe && Effect.Parameter >> 4 == 0x9)))
			{
				Effect.Number = 0xa;
			}
			return Effect;
		}

		uint32 MakeNote(FXorShift32& Dice, bool bLate)
		{
			constexpr uint32 Release = 0x80;
			const uint32 Note = 25 + Dice.Below(36);
			if (!bLate && Dice.Below(8) == 0)
			{
				return 0;
			}
			return !bLate && Dice.Below(8) == 0 ? Release : Note;
		}

		void AddCell(FBytes& Out, FXorShift32& Dice, uint32 Channel, uint32 Patterns, bool bTurns)
		{
			constexpr uint32 HasEffect = 0x80;
			constexpr uint32 HasNote = 0x40;
			constexpr uint32 HasVolume = 0x20;
			uint32 Fields = Dice.Below(2) != 0 ? HasEffect : 0;
			Fields |= Dice.Below(3) != 0 ? HasNote : 0;
			Fields |= Dice.Below(4) == 0 ? HasVolume : 0;
			if (Fields == 0)
			{
				return;
			}
			const FEffect Effect = (Fields & HasEffect) != 0 ? MakeEffect(Dice, Patterns, bTurns) : FEffect{};
			Fields |= Effect.IsLate() ? HasNote : 0;
			Out.U8(Fields | Channel);
			if ((Fields & HasEffect) != 0)
			{
				Out.U8(Effect.Parameter).U8(Effect.Number);
			}
			if ((Fields & HasNote) != 0)
			{
				const uint32 Note = MakeNote(Dice, Effect.IsLate());
				Out.U8(Dice.Below(Instruments + 1)).U8(Note);
			}
			if ((Fields & HasVolume) != 0)
			{
				Out.U8(Dice.Below(128));
			}
		}

		FBytes MakeSong(uint32 Seed)
		{
			FXorShift32 Dice(Seed);
			const uint32 Patterns = 2 + Dice.Below(3);
			const bool bTurns = Dice.Below(2) == 1;
			FBytes Head;
			Head.Zeros(64).U8(2 | Dice.Below(2)).U8(Channels);
			Head.U8(2 + Dice.Below(6));
			Head.U8(90 + Dice.Below(80));
			Head.U16(2500).U16(30000).U8(128);
			for (uint32 Channel = 0; Channel < Channels; ++Channel)
			{
				Head.U8(Dice.Below(0x80));
			}
			FBytes Order;
			Order.U8(5);
			for (int32 Entry = 0; Entry < 5; ++Entry)
			{
				Order.U8(Dice.Below(6) != 0 ? Dice.Below(Patterns) : 0xfe);
			}
			Order.U8(0);
			FBytes Song;
			Song.Text("AM  ").Add(Part("INIT", Head)).Add(Part("ORDR", Order));
			for (uint32 Pattern = 0; Pattern < Patterns; ++Pattern)
			{
				FBytes Cells;
				for (uint32 Row = 0; Row < Rows; ++Row)
				{
					for (uint32 Channel = 0; Channel < Channels; ++Channel)
					{
						AddCell(Cells, Dice, Channel, Patterns, bTurns);
					}
					Cells.U8(0);
				}
				FBytes Contents;
				Contents.U8(Pattern).U32(static_cast<uint32>(Cells.All.size() + 1)).U8(Rows - 1).Add(Cells);
				Song.Add(Part("PATT", Contents));
			}
			for (uint32 Instrument = 0; Instrument < Instruments; ++Instrument)
			{
				Song.Add(MakeInstrument(Dice, Instrument, bTurns));
			}
			return Part("RIFF", Song);
		}
	}

	std::vector<uint8> MakeUpModule(uint32 Seed)
	{
		const FBytes Song = MakeSong(Seed);
		const FBytes Packed = Stored(Song.All);
		constexpr uint32 HeadSize = 24;
		FBytes File;
		File.Text("MUSE").U32(0xafbeadde).U32(static_cast<uint32>(Packed.All.size()) + HeadSize).U32(Crc32(Packed.All));
		File.U32(static_cast<uint32>(Packed.All.size())).U32(static_cast<uint32>(Song.All.size())).Add(Packed);
		return File.All;
	}
}
