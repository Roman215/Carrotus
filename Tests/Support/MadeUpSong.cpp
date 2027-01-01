#include "Support/MadeUpSong.h"

#include "Foundation/LittleEndian.h"
#include "Support/XorShift32.h"

#include <algorithm>
#include <array>
#include <string_view>

namespace Carrotus::Tests
{
	namespace
	{
		constexpr uint32 WaveCount = 6;
		constexpr uint32 ShortestWave = 200;

		/** A file as it grows. */
		struct FBytes
		{
			std::vector<uint8> All;

			void U8(uint32 Value) { All.push_back(static_cast<uint8>(Value)); }
			void U16(uint32 Value)
			{
				U8(Value);
				U8(Value >> 8);
			}
			void U32(uint32 Value)
			{
				U16(Value);
				U16(Value >> 16);
			}
			void Text(std::string_view Letters) { All.insert(All.end(), Letters.begin(), Letters.end()); }
			void Add(const FBytes& Other) { All.insert(All.end(), Other.All.begin(), Other.All.end()); }
			void Part(std::string_view Name, const FBytes& Contents)
			{
				Text(Name);
				U32(static_cast<uint32>(Contents.All.size()));
				Add(Contents);
			}
			void PatternName(uint32 Number)
			{
				U8('P');
				U8('0' + Number);
				Text("  ");
			}
		};

		FBytes MakeWave(FXorShift32& Dice, uint32 Number)
		{
			constexpr std::size_t HeadSize = 0x60;
			const uint32 Size = ShortestWave + Dice.Below(3000);
			const uint32 LoopStart = Dice.Below(Size - 20);
			const uint32 LoopEnd = LoopStart + 10 + Dice.Below(Size - LoopStart - 10) + 1;
			FBytes Wave;
			Wave.All.resize(HeadSize);
			const uint32 Loops = Dice.Below(2) * 0x80;
			const uint32 AsTheyAre = Dice.Below(2) * 0x10;
			Wave.All[0] = static_cast<uint8>(Loops | AsTheyAre);
			Wave.All[0x33] = 0xff;
			LittleEndian::WriteU16(Wave.All, 0x34, static_cast<uint16>(Number));
			LittleEndian::WriteU32(Wave.All, 0x36, Size);
			LittleEndian::WriteU32(Wave.All, 0x3a, LoopStart);
			LittleEndian::WriteU32(Wave.All, 0x3e, LoopEnd);
			Wave.All[0x44] = static_cast<uint8>(40 + Dice.Below(88));
			LittleEndian::WriteU32(Wave.All, 0x49, 4000 + Dice.Below(12000));
			for (uint32 Index = 0; Index < Size; ++Index)
			{
				Wave.U8(Dice.Below(31) - 15);
			}
			return Wave;
		}

		void AddEffect(FXorShift32& Dice, FBytes& Cell)
		{
			constexpr std::array<uint8, 31> Effects{0x01, 0x02, 0x03, 0x04, 0x05, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f, 0x10, 0x11, 0x15, 0x16, 0x17, 0x18,
				0x1f, 0x20, 0x29, 0x2a, 0x2b, 0x2c, 0x2d, 0x34, 0x35, 0x36, 0x3d, 0x3e, 0x47, 0x48, 0x49};
			const uint8 Effect = Effects[Dice.Below(static_cast<uint32>(Effects.size()))];
			Cell.U8(Effect);
			switch (Effect)
			{
			case 0x05:
			case 0x2d:
				break;
			case 0x29:
				Cell.U8(Dice.Below(ShortestWave - 1));
				Cell.U16(0);
				break;
			case 0x3e:
				Cell.U8(40 + Dice.Below(200));
				break;
			case 0x16:
			case 0x20:
				Cell.U8(Dice.Below(8));
				break;
			case 0x2a:
			case 0x2b:
			case 0x2c:
				Cell.U8(Dice.Below(6));
				break;
			case 0x35:
				Cell.U8(Dice.Below(3));
				break;
			case 0x36:
				Cell.U8(Dice.Below(4));
				break;
			case 0x3d:
				Cell.U8(Dice.Below(9));
				break;
			case 0x48:
				Cell.U8(Dice.Below(16));
				break;
			default:
				Cell.U8(Dice.Below(256));
				break;
			}
		}

		void AddCell(FXorShift32& Dice, uint32 Channel, FBytes& Row)
		{
			uint32 Fields = Dice.Below(4) != 0 ? 0xc0 : 0;
			Fields |= Dice.Below(3) == 0 ? 0x20 : 0;
			Fields |= Dice.Below(4) != 0 ? 0x10 : 0;
			Fields ^= Dice.Below(8) == 0 ? 0x40 : 0;
			Row.U8(Fields);
			Row.U8(Channel);
			if ((Fields & 0x80) != 0)
			{
				if (Dice.Below(12) == 0)
				{
					Row.U8(0xff);
				}
				else
				{
					const uint32 Octave = 2 + Dice.Below(5);
					Row.U8(Octave << 4 | Dice.Below(12));
				}
			}
			if ((Fields & 0x40) != 0)
			{
				Row.U8(Dice.Below(WaveCount));
			}
			if ((Fields & 0x20) != 0)
			{
				Row.U8(Dice.Below(140));
			}
			if ((Fields & 0x10) != 0)
			{
				AddEffect(Dice, Row);
			}
		}

		FBytes MakePattern(FXorShift32& Dice, uint32 Number, uint32 ChannelCount)
		{
			constexpr uint32 HeadSize = 10;
			const uint32 RowCount = 8 + Dice.Below(24);
			FBytes Rows;
			for (uint32 Index = 0; Index < RowCount; ++Index)
			{
				FBytes Row;
				for (uint32 Channel = 0; Channel < ChannelCount; ++Channel)
				{
					if (Dice.Below(2) != 0)
					{
						AddCell(Dice, Channel, Row);
					}
				}
				Rows.U16(static_cast<uint32>(Row.All.size()) + 2);
				Rows.Add(Row);
			}
			FBytes Pattern;
			Pattern.U32(static_cast<uint32>(Rows.All.size()) + HeadSize);
			Pattern.PatternName(Number);
			Pattern.U8(RowCount);
			Pattern.U8(0);
			Pattern.Add(Rows);
			return Pattern;
		}

		FBytes MakeOrder(FXorShift32& Dice, uint32 ChannelCount, uint32 PatternCount)
		{
			FBytes Commands;
			uint32 Count = 0;
			const auto Command = [&](uint32 Code) {
				++Count;
				Commands.U8(Code);
			};
			Command(0x0c);
			Commands.U8(0);
			Commands.U8(0xff);
			Commands.U16(0);
			Commands.U16(1);
			Command(0x07);
			Commands.U8(3 + Dice.Below(5));
			Command(0x08);
			Commands.U8(60 + Dice.Below(150));
			for (uint32 Channel = 0; Channel < ChannelCount; ++Channel)
			{
				constexpr std::array<uint8, 4> Spreads{0, 0, 2, 4};
				Command(0x0d);
				Commands.U8(Channel);
				Commands.U8(Dice.Below(256));
				Commands.U8(Spreads[Dice.Below(4)]);
				Command(0x0e);
				Commands.U8(Channel);
				Commands.U8(100 + Dice.Below(156));
			}
			const uint32 First = Count;
			for (int32 Index = 0; Index < 6; ++Index)
			{
				const uint32 Pattern = Dice.Below(PatternCount);
				Command(0x01);
				Commands.PatternName(Pattern);
				if (Dice.Below(3) == 0)
				{
					const uint32 FirstRow = Dice.Below(4);
					Command(0x02);
					Commands.PatternName(Pattern);
					Commands.U8(FirstRow);
					Commands.U8(FirstRow + 1 + Dice.Below(6));
				}
			}
			Command(0x05);
			Commands.U8(Dice.Below(ChannelCount));
			Commands.U8(1);
			const uint32 End = Dice.Below(3);
			Command(End == 0 ? 0x00 : End == 1 ? 0x03 : 0x04);
			if (End != 0)
			{
				Commands.U16(First);
			}
			if (End == 1)
			{
				Commands.U8(2);
			}
			FBytes Order;
			Order.U16(Count);
			Order.Add(Commands);
			return Order;
		}
	}

	std::vector<uint8> MakeUpSong(uint32 Seed)
	{
		FXorShift32 Dice(Seed);
		const uint32 ChannelCount = 2 + Dice.Below(7);
		const uint32 PatternCount = 3 + Dice.Below(3);
		FBytes Song;
		Song.Text("MAINSONG ");
		Song.U8(1);
		Song.U8(ChannelCount);
		Song.Part("OPLH", MakeOrder(Dice, ChannelCount, PatternCount));
		FBytes Name;
		Name.Text("MAINSONG");
		FBytes Parts;
		Parts.Part("SDFT", Name);
		for (uint32 Number = 0; Number < PatternCount; ++Number)
		{
			Parts.Part("PBOD", MakePattern(Dice, Number, ChannelCount));
		}
		Parts.Part("SONG", Song);
		for (uint32 Number = 0; Number < WaveCount; ++Number)
		{
			Parts.Part("DSMP", MakeWave(Dice, Number));
		}
		FBytes File;
		File.Text("PSM ");
		File.U32(static_cast<uint32>(Parts.All.size()));
		File.Text("FILE");
		File.Add(Parts);
		return File.All;
	}
}
