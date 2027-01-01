#include "Jazz1/Formats/PackedFile.h"

#include "Foundation/LittleEndian.h"

#include <algorithm>

namespace Carrotus::Jazz1
{
	uint8 FPackedFile::U8()
	{
		uint8 Value = 0;
		Raw(std::span(&Value, 1));
		return Value;
	}

	uint16 FPackedFile::U16()
	{
		uint8 Value[2] = {};
		Raw(Value);
		return LittleEndian::ReadU16(Value, 0);
	}

	void FPackedFile::Raw(std::span<uint8> Out)
	{
		if (bFailed || Bytes.size() < Position || Bytes.size() - Position < Out.size())
		{
			bFailed = true;
			std::fill(Out.begin(), Out.end(), uint8{0});
			return;
		}
		std::copy_n(Bytes.begin() + static_cast<std::ptrdiff_t>(Position), Out.size(), Out.begin());
		Position += Out.size();
	}

	void FPackedFile::Skip(std::size_t Count)
	{
		if (bFailed || Bytes.size() < Position || Bytes.size() - Position < Count)
		{
			bFailed = true;
			return;
		}
		Position += Count;
	}

	void FPackedFile::Packed(std::span<uint8> Out)
	{
		constexpr uint8 Repeats = 0x80;

		const std::size_t PackedSize = U16();
		const std::size_t End = Position + PackedSize;
		std::size_t Filled = 0;
		while (!bFailed)
		{
			const uint8 Code = U8();
			// The end has a byte of its own: a last one behind the last run.
			const std::size_t Count = Code == 0 ? 1 : Code & (Repeats - 1);
			if (Out.size() - Filled < Count)
			{
				bFailed = true;
				break;
			}
			if (Code >= Repeats)
			{
				std::fill_n(Out.begin() + static_cast<std::ptrdiff_t>(Filled), Count, U8());
			}
			else
			{
				Raw(Out.subspan(Filled, Count));
			}
			Filled += Count;
			if (Code == 0)
			{
				break;
			}
		}
		bFailed = bFailed || Position != End;
		if (bFailed)
		{
			std::fill(Out.begin(), Out.end(), uint8{0});
		}
	}

	void FPackedFile::SkipPacked()
	{
		Skip(U16());
	}

	std::string FPackedFile::Text(std::size_t FieldSize)
	{
		const std::size_t Length = U8();
		const std::size_t Capacity = FieldSize - 1;
		if (Length > Capacity)
		{
			bFailed = true;
			return {};
		}
		std::string Letters(Length, ' ');
		Raw(std::span(reinterpret_cast<uint8*>(Letters.data()), Length));
		Skip(Capacity - Length);
		return bFailed ? std::string() : Letters;
	}
}
