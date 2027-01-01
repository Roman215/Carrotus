#include "Jazz2/Formats/SampleReader.h"

#include "Foundation/LittleEndian.h"
#include "Jazz2/Formats/ByteReader.h"

namespace Carrotus::Jazz2
{
	namespace
	{
		bool ReadSample(std::span<const uint8> Bytes, FSample& Sample)
		{
			constexpr uint16 HasSixteenBits = 4;
			constexpr uint16 Loops = 8;

			FByteReader Reader(Bytes);
			if (Reader.Text(4) != "RIFF")
			{
				return false;
			}
			// Sizes, marks, room for a name, and a place and volume that are the same in all.
			Reader.Skip(0x34);
			Reader.Skip(sizeof(uint32));
			const uint16 Flags = Reader.U16();
			Reader.Skip(sizeof(uint16));
			const std::size_t Count = Reader.U32();
			Sample.bLoops = (Flags & Loops) != 0;
			Sample.LoopStart = Reader.U32();
			Sample.LoopEnd = Reader.U32();
			Sample.Rate = Reader.U32();
			// What was left in memory when the file was made.
			Reader.Skip(2 * sizeof(uint32));

			const std::size_t Width = (Flags & HasSixteenBits) != 0 ? 2 : 1;
			const std::span<const uint8> Values = Reader.Take(Count * Width);
			if (!Reader.Ok() || (Sample.bLoops && (Sample.LoopEnd >= Count || Sample.LoopStart >= Sample.LoopEnd)))
			{
				return false;
			}
			Sample.Values.resize(Count);
			for (std::size_t Index = 0; Index < Count; ++Index)
			{
				Sample.Values[Index] = Width == 2 ? LittleEndian::ReadS16(Values, Index * 2) : static_cast<int16>(static_cast<int8>(Values[Index]) * 256);
			}
			return true;
		}
	}

	bool ReadSamples(std::span<const uint8> Bytes, std::vector<FSample>& Samples)
	{
		FByteReader Reader(Bytes);
		for (FSample& Sample : Samples)
		{
			const std::size_t Size = Reader.U32();
			if (Size < sizeof(uint32) || !ReadSample(Reader.Take(Size - sizeof(uint32)), Sample))
			{
				return false;
			}
		}
		return true;
	}
}
