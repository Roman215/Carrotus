#include "Jazz1/Formats/Recording.h"

#include "Foundation/LittleEndian.h"

namespace Carrotus::Jazz1
{
	std::string RecordingFile(int32 Number)
	{
		return "MACRO." + std::to_string(Number);
	}

	TResult<FRecording> ReadRecording(std::span<const uint8> Bytes)
	{
		// The fourth number is a difficulty, which the game reads and then plays its own.
		constexpr std::size_t HeaderSize = 8;
		constexpr std::size_t KeyCount = 0x400;
		if (Bytes.size() < HeaderSize + KeyCount)
		{
			return MakeError("a recorded game is shorter than it should be");
		}
		FRecording Recording;
		Recording.BonusStage = LittleEndian::ReadS16(Bytes, 0);
		Recording.Level = LittleEndian::ReadS16(Bytes, 2);
		Recording.World = LittleEndian::ReadS16(Bytes, 4);
		const std::span<const uint8> Keys = Bytes.subspan(HeaderSize, KeyCount);
		Recording.Keys.assign(Keys.begin(), Keys.end());
		return Recording;
	}
}
