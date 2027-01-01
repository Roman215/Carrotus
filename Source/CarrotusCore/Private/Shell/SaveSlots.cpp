#include "Shell/SaveSlots.h"

#include "Shell/KeptLines.h"

#include <algorithm>
#include <array>
#include <charconv>
#include <utility>

namespace Carrotus
{
	namespace
	{
		/** Counted from 1 on, as the player sees them. */
		int32 ReadLatest(const std::vector<std::string>& Lines)
		{
			int32 Number = 1;
			if (!Lines.empty())
			{
				std::from_chars(Lines.front().data(), Lines.front().data() + Lines.front().size(), Number);
			}
			return std::clamp(Number, 1, FSaveSlots::Count) - 1;
		}
	}

	FSaveSlots::FSaveSlots(IShellHost& InHost, FFileOf InFileOf) : Host(InHost), FileOf(InFileOf), LatestSlot(ReadLatest(ReadKeptLines(InHost.Kept(LatestFile)))) {}

	void FSaveSlots::Remember(int32 Slot)
	{
		if (std::exchange(LatestSlot, Slot) != Slot)
		{
			Host.Keep(LatestFile, WriteKeptLines(std::array{std::to_string(Slot + 1)}));
		}
	}

	int32 FSaveSlots::InUse(const std::vector<std::string>& Names, FFileOf FileOf)
	{
		int32 Used = Count;
		while (Used > 0 && std::ranges::find(Names, FileOf(Used - 1)) == Names.end())
		{
			--Used;
		}
		return Used;
	}
}
