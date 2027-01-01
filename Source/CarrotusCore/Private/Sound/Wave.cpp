#include "Sound/Wave.h"

#include "Foundation/LittleEndian.h"

#include <algorithm>
#include <bit>
#include <cmath>
#include <string_view>

namespace Carrotus::Sound
{
	namespace
	{
		constexpr uint16 WholeSamples = 1;
		constexpr uint16 FloatingSamples = 3;
		/** The format is named by what follows the chunk's first fields. */
		constexpr uint16 Extended = 0xfffe;
		constexpr std::size_t ExtendedFormatAt = 24;
		constexpr std::size_t FormatSize = 16;
		constexpr std::size_t LoopHeading = 36;
		constexpr std::size_t LoopSize = 24;
		constexpr uint32 HighestRate = 192000;
		constexpr int32 MostSides = 2;

		void PutShort(std::vector<uint8>& Bytes, uint32 Value) { Bytes.insert(Bytes.end(), {static_cast<uint8>(Value), static_cast<uint8>(Value >> 8)}); }

		void PutLong(std::vector<uint8>& Bytes, uint32 Value)
		{
			PutShort(Bytes, Value & 0xffff);
			PutShort(Bytes, Value >> 16);
		}

		void PutTag(std::vector<uint8>& Bytes, std::string_view Tag) { Bytes.insert(Bytes.end(), Tag.begin(), Tag.end()); }

		void PutLoop(std::vector<uint8>& File, const FWave& Wave)
		{
			constexpr uint32 MiddleC = 60;
			constexpr uint32 LoopCount = 1;
			PutTag(File, "smpl");
			PutLong(File, LoopHeading + LoopSize);
			for (const uint32 Field : {0u, 0u, 1000000000u / Wave.Rate, MiddleC, 0u, 0u, 0u, LoopCount, 0u})
			{
				PutLong(File, Field);
			}
			for (const uint32 Field : {0u, 0u, Wave.Loop->Start, Wave.Loop->End - 1, 0u, 0u})
			{
				PutLong(File, Field);
			}
		}

		/** A sample of the file's kind as 16 bits. */
		int16 SampleAt(std::span<const uint8> Bytes, uint16 Kind)
		{
			const std::size_t Size = Bytes.size();
			if (Kind == FloatingSamples)
			{
				const double Value = Size == sizeof(float) ? static_cast<double>(std::bit_cast<float>(LittleEndian::ReadU32(Bytes, 0)))
														   : std::bit_cast<double>(static_cast<uint64>(LittleEndian::ReadU32(Bytes, 4)) << 32 | LittleEndian::ReadU32(Bytes, 0));
				return static_cast<int16>(std::clamp(std::isfinite(Value) ? Value : 0.0, -1.0, 1.0) * 32767.0);
			}
			// Eight bits are counted from the lowest, more from the middle; the highest bytes are kept.
			return Size == 1 ? static_cast<int16>((Bytes[0] - 0x80) * 0x100) : static_cast<int16>(Bytes[Size - 2] | Bytes[Size - 1] << 8);
		}
	}

	std::vector<uint8> WriteWave(const FWave& Wave)
	{
		const auto FrameSize = static_cast<uint32>(Wave.Sides) * 2;
		std::vector<uint8> File;
		PutTag(File, "RIFF");
		PutLong(File, 0);
		PutTag(File, "WAVE");
		PutTag(File, "fmt ");
		PutLong(File, FormatSize);
		PutShort(File, WholeSamples);
		PutShort(File, static_cast<uint32>(Wave.Sides));
		PutLong(File, Wave.Rate);
		PutLong(File, Wave.Rate * FrameSize);
		PutShort(File, FrameSize);
		PutShort(File, 16);
		if (Wave.Loop)
		{
			PutLoop(File, Wave);
		}
		PutTag(File, "data");
		PutLong(File, static_cast<uint32>(Wave.Values.size() * 2));
		File.reserve(File.size() + Wave.Values.size() * 2);
		for (const int16 Value : Wave.Values)
		{
			PutShort(File, static_cast<uint16>(Value));
		}
		const auto Size = static_cast<uint32>(File.size() - 8);
		for (std::size_t Byte = 0; Byte < sizeof(uint32); ++Byte)
		{
			File[4 + Byte] = static_cast<uint8>(Size >> 8 * Byte);
		}
		return File;
	}

	TResult<FWave> ReadWave(std::span<const uint8> File)
	{
		constexpr std::size_t Heading = 12;
		constexpr std::size_t ChunkHeading = 8;
		const auto TagAt = [File](std::size_t At) { return std::string_view(reinterpret_cast<const char*>(File.data()) + At, 4); };
		if (File.size() < Heading || TagAt(0) != "RIFF" || TagAt(8) != "WAVE")
		{
			return MakeError("it is no WAV file");
		}
		std::span<const uint8> Format;
		std::span<const uint8> Data;
		std::optional<FWave::FLoop> Loop;
		for (std::size_t At = Heading; At + ChunkHeading <= File.size();)
		{
			const std::string_view Tag = TagAt(At);
			const std::size_t Length = std::min<std::size_t>(LittleEndian::ReadU32(File, At + 4), File.size() - At - ChunkHeading);
			const std::span<const uint8> Chunk = File.subspan(At + ChunkHeading, Length);
			At += ChunkHeading + Length + Length % 2;
			if (Tag == "fmt ")
			{
				Format = Chunk;
			}
			else if (Tag == "data")
			{
				Data = Chunk;
			}
			else if (Tag == "smpl" && Chunk.size() >= LoopHeading + LoopSize && LittleEndian::ReadU32(Chunk, 28) != 0)
			{
				Loop = {LittleEndian::ReadU32(Chunk, LoopHeading + 8), LittleEndian::ReadU32(Chunk, LoopHeading + 12)};
			}
		}
		if (Format.size() < FormatSize || Data.empty())
		{
			return MakeError("it holds no sound");
		}
		uint16 Kind = LittleEndian::ReadU16(Format, 0);
		Kind = Kind == Extended && Format.size() >= ExtendedFormatAt + 2 ? LittleEndian::ReadU16(Format, ExtendedFormatAt) : Kind;
		const std::size_t Sides = LittleEndian::ReadU16(Format, 2);
		const uint32 Rate = LittleEndian::ReadU32(Format, 4);
		const std::size_t Bits = LittleEndian::ReadU16(Format, 14);
		const bool bWhole = Kind == WholeSamples && (Bits == 8 || Bits == 16 || Bits == 24 || Bits == 32);
		const bool bFloating = Kind == FloatingSamples && (Bits == 32 || Bits == 64);
		if ((!bWhole && !bFloating) || Sides == 0 || Rate == 0 || Rate > HighestRate)
		{
			return MakeError("it is packed or of a kind that cannot be read: it has to be saved as PCM");
		}
		FWave Wave;
		Wave.Rate = Rate;
		Wave.Sides = std::min(static_cast<int32>(Sides), MostSides);
		const std::size_t SampleSize = Bits / 8;
		const std::size_t Frames = Data.size() / (SampleSize * Sides);
		Wave.Values.reserve(Frames * static_cast<std::size_t>(Wave.Sides));
		for (std::size_t Frame = 0; Frame < Frames; ++Frame)
		{
			for (std::size_t Side = 0; Side < static_cast<std::size_t>(Wave.Sides); ++Side)
			{
				Wave.Values.push_back(SampleAt(Data.subspan((Frame * Sides + Side) * SampleSize, SampleSize), Kind));
			}
		}
		if (Loop && Loop->Start < Frames && Loop->End >= Loop->Start)
		{
			Wave.Loop = {Loop->Start, static_cast<uint32>(std::min<std::size_t>(std::size_t{Loop->End} + 1, Frames))};
		}
		return Wave;
	}

	FWave InOneSide(FWave Wave)
	{
		if (Wave.Sides == MostSides)
		{
			const std::size_t Frames = Wave.Frames();
			for (std::size_t Frame = 0; Frame < Frames; ++Frame)
			{
				Wave.Values[Frame] = static_cast<int16>((Wave.Values[Frame * 2] + Wave.Values[Frame * 2 + 1]) / 2);
			}
			Wave.Values.resize(Frames);
			Wave.Sides = 1;
		}
		return Wave;
	}
}
