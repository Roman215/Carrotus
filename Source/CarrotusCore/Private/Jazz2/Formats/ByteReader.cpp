#include "Jazz2/Formats/ByteReader.h"

#include "Foundation/Inflate.h"
#include "Foundation/LittleEndian.h"

#include <algorithm>

namespace Carrotus::Jazz2
{
	namespace
	{
		/** More than any part of the game's files unpacks to, so a damaged size cannot ask for all memory. */
		constexpr std::size_t MostUnpacked = std::size_t{1} << 28;
	}

	std::span<const uint8> FByteReader::Take(std::size_t Count)
	{
		if (bFailed || Next > Bytes.size() || Count > Bytes.size() - Next)
		{
			bFailed = true;
			return {};
		}
		const std::span<const uint8> Taken = Bytes.subspan(Next, Count);
		Next += Count;
		return Taken;
	}

	uint8 FByteReader::U8()
	{
		const std::span<const uint8> Taken = Take(1);
		return Taken.empty() ? uint8{0} : Taken[0];
	}

	uint16 FByteReader::U16()
	{
		const std::span<const uint8> Taken = Take(2);
		return Taken.empty() ? uint16{0} : LittleEndian::ReadU16(Taken, 0);
	}

	uint32 FByteReader::U32()
	{
		const std::span<const uint8> Taken = Take(4);
		return Taken.empty() ? 0 : LittleEndian::ReadU32(Taken, 0);
	}

	std::string FByteReader::Text(std::size_t Size)
	{
		const std::span<const uint8> Taken = Take(Size);
		return std::string(Taken.begin(), std::find(Taken.begin(), Taken.end(), uint8{0}));
	}

	std::vector<uint8> FByteReader::Unpack(std::size_t PackedSize, std::size_t Size)
	{
		const std::span<const uint8> Packed = Take(PackedSize);
		if (bFailed || Size > MostUnpacked)
		{
			bFailed = true;
			return {};
		}
		TResult<std::vector<uint8>> Unpacked = Inflate(Packed, Size);
		if (!Unpacked)
		{
			bFailed = true;
			return {};
		}
		return std::move(Unpacked).Value();
	}
}
