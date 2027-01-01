#include "Jazz1/Formats/Sounds.h"

#include "Foundation/LittleEndian.h"

#include <algorithm>

namespace Carrotus::Jazz1
{
	TResult<std::vector<FStoredSound>> ReadSoundList(std::span<const uint8> Bytes)
	{
		constexpr std::size_t NameSize = 12;
		constexpr std::size_t EntrySize = 18;
		constexpr std::size_t FooterSize = 4;

		const std::size_t End = Bytes.size() - std::min(Bytes.size(), FooterSize);
		const std::size_t ListStart = End == 0 ? 0 : LittleEndian::ReadU32(Bytes, End);
		if (End == 0 || ListStart > End || (End - ListStart) % EntrySize != 0)
		{
			return MakeError("not a file of sounds");
		}
		std::vector<FStoredSound> Sounds;
		for (std::span<const uint8> Rest = Bytes.subspan(ListStart, End - ListStart); !Rest.empty(); Rest = Rest.subspan(EntrySize))
		{
			const std::span<const uint8> Name = Rest.first(NameSize);
			const int32 Start = LittleEndian::ReadS32(Rest, NameSize);
			const int64 Distance = Start;
			Sounds.push_back({std::string(Name.begin(), std::find(Name.begin(), Name.end(), uint8{0})),
				static_cast<std::size_t>(Start < 0 ? -Distance : Distance), LittleEndian::ReadU16(Rest, NameSize + 4), Start < 0});
		}
		return Sounds;
	}
}
