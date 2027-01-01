#include "Jazz1/Formats/ProgramSegments.h"

#include "Foundation/LittleEndian.h"

namespace Carrotus::Jazz1
{
	std::span<const uint8> FindProgramSegment(std::span<const uint8> Program, std::size_t Number)
	{
		constexpr std::size_t NewHeaderOffset = 0x3c;
		constexpr uint16 NewHeaderMagic = 0x454e;
		constexpr std::size_t DataSegmentField = 0x0e;
		constexpr std::size_t SegmentTableField = 0x22;
		constexpr std::size_t ShiftField = 0x32;
		constexpr std::size_t SegmentEntrySize = 8;

		if (Program.size() < NewHeaderOffset + 4)
		{
			return {};
		}
		const std::size_t Header = LittleEndian::ReadU32(Program, NewHeaderOffset);
		if (Header > Program.size() || Program.size() - Header < ShiftField + 2
			|| LittleEndian::ReadU16(Program, Header) != NewHeaderMagic)
		{
			return {};
		}
		if (Number == ProgramSegment::Data)
		{
			Number = LittleEndian::ReadU16(Program, Header + DataSegmentField);
		}
		const std::size_t Table = Header + LittleEndian::ReadU16(Program, Header + SegmentTableField);
		const std::size_t Entry = Table + (Number - 1) * SegmentEntrySize;
		const int32 Shift = LittleEndian::ReadU16(Program, Header + ShiftField);
		if (Number == 0 || Shift > 16 || Entry + SegmentEntrySize > Program.size())
		{
			return {};
		}
		const std::size_t Start = std::size_t{LittleEndian::ReadU16(Program, Entry)} << Shift;
		const std::size_t Size = LittleEndian::ReadU16(Program, Entry + 2);
		return Start <= Program.size() && Program.size() - Start >= Size ? Program.subspan(Start, Size) : std::span<const uint8>();
	}

	std::string ReadProgramWord(std::span<const uint8> Segment, std::size_t Offset)
	{
		if (Offset >= Segment.size() || Segment.size() - Offset <= Segment[Offset])
		{
			return {};
		}
		const std::span<const uint8> Letters = Segment.subspan(Offset + 1, Segment[Offset]);
		return std::string(Letters.begin(), Letters.end());
	}
}
