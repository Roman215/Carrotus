#include "Jazz1/Formats/Program.h"

#include "Foundation/LittleEndian.h"
#include "Jazz1/Formats/ProgramSegments.h"

#include <algorithm>
#include <string_view>

namespace Carrotus::Jazz1
{
	namespace
	{
		constexpr std::size_t SparkRowsOffset = 0x2d8;
		constexpr std::size_t SparkColumnsOffset = 0x3d8;
		constexpr std::size_t SparkShiftsOffset = 0x4d8;
		constexpr std::size_t CircleOffset = 0x5d8;
		constexpr std::size_t FrameStepsOffset = 0x660;
		constexpr std::size_t BlastAnimationOffset = 0x1484;
		constexpr std::size_t WordsEnd = 0x6920;

		constexpr std::size_t BonusWordsEnd = 0x44f7;

		template <std::size_t Count>
		void ReadSigned(std::span<const uint8> Data, std::size_t Offset, std::array<int8, Count>& Out)
		{
			std::transform(Data.begin() + static_cast<std::ptrdiff_t>(Offset), Data.begin() + static_cast<std::ptrdiff_t>(Offset + Count),
				Out.begin(), [](uint8 Byte) { return static_cast<int8>(Byte); });
		}

		constexpr std::size_t CheatsOffset = 0x682;
		constexpr std::size_t CheatSize = 8;

		/** The words stand there as the keys to press, one after another. */
		std::string ReadCheat(std::span<const uint8> Data, std::size_t Offset)
		{
			constexpr std::size_t FirstKey = 0x10;
			constexpr std::string_view Letters = "QWERTYUIOP    ASDFGHJKL     ZXCVBNM";
			std::string Word = ReadProgramWord(Data, Offset);
			for (char& Key : Word)
			{
				const std::size_t Place = static_cast<uint8>(Key) - FirstKey;
				Key = Place < Letters.size() ? Letters[Place] : ' ';
			}
			return Word;
		}

		FPlayWords ReadWords(std::span<const uint8> Code)
		{
			FPlayWords Words;
			Words.GetReady = ReadProgramWord(Code, 0x681e);
			Words.TimeUp = ReadProgramWord(Code, 0x3d9c);
			Words.BigGun = ReadProgramWord(Code, 0x624e);
			Words.Haha = ReadProgramWord(Code, 0x6262);
			Words.Awesome = ReadProgramWord(Code, 0x6269);
			Words.Abracadabra = ReadProgramWord(Code, 0x6256);
			Words.Demo = ReadProgramWord(Code, 0x56db);
			Words.Pause = ReadProgramWord(Code, 0x56e0);
			Words.Time = ReadProgramWord(Code, 0x5838);
			Words.Enemies = ReadProgramWord(Code, 0x583e);
			Words.Items = ReadProgramWord(Code, 0x5846);
			Words.Perfect = ReadProgramWord(Code, 0x584c);
			Words.Score = ReadProgramWord(Code, 0x5854);
			return Words;
		}

		FBonusWords ReadBonusWords(std::span<const uint8> Data, std::span<const uint8> Code)
		{
			FBonusWords Words;
			Words.Get = ReadProgramWord(Code, 0x44da);
			Words.Gems = ReadProgramWord(Code, 0x44df);
			Words.TimeUp = ReadProgramWord(Code, 0x44eb);
			Words.Pause = ReadProgramWord(Code, 0x44e5);
			Words.Leave = ReadProgramWord(Data, 0x184);
			Words.Demo = ReadProgramWord(Code, 0x44d5);
			return Words;
		}
	}

	TResult<FProgramTables> ReadProgramTables(std::span<const uint8> Program)
	{
		const std::span<const uint8> Data = FindProgramSegment(Program, ProgramSegment::Data);
		const std::span<const uint8> Code = FindProgramSegment(Program, ProgramSegment::Play);
		const std::span<const uint8> BonusCode = FindProgramSegment(Program, ProgramSegment::Bonus);
		if (Data.size() < BlastAnimationOffset + 2 || Code.size() < WordsEnd || BonusCode.size() < BonusWordsEnd)
		{
			return MakeError("the game's program is not one this reader knows");
		}
		FProgramTables Tables;
		ReadSigned(Data, SparkRowsOffset, Tables.SparkRows);
		ReadSigned(Data, SparkColumnsOffset, Tables.SparkColumns);
		ReadSigned(Data, SparkShiftsOffset, Tables.SparkShifts);
		ReadSigned(Data, CircleOffset, Tables.Circle);
		for (std::size_t Index = 0; Index < Tables.FrameSteps.size(); ++Index)
		{
			Tables.FrameSteps[Index] = LittleEndian::ReadU16(Data, FrameStepsOffset + Index * 2);
			// Past the table lie other numbers, and no step can last none.
			if (Tables.FrameSteps[Index] == 0)
			{
				Tables.FrameSteps[Index] = 1;
			}
		}
		Tables.BlastAnimation = LittleEndian::ReadS16(Data, BlastAnimationOffset);
		for (std::size_t Index = 0; Index < Tables.Cheats.size(); ++Index)
		{
			Tables.Cheats[Index] = ReadCheat(Data, CheatsOffset + Index * CheatSize);
		}
		Tables.Words = ReadWords(Code);
		Tables.BonusWords = ReadBonusWords(Data, BonusCode);
		return Tables;
	}
}
