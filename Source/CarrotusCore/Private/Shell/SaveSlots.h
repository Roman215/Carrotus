#pragma once

#include "Shell/ShellHost.h"

#include <string>
#include <string_view>
#include <vector>

namespace Carrotus
{
	/** The places a game's saves are kept in, a file each: many more than the originals had. The one that was used last is remembered. */
	class FSaveSlots
	{
	public:
		static constexpr int32 Count = 99;
		static constexpr std::string_view LatestFile = "LatestSave.txt";
		/** Tells the file of a slot. */
		using FFileOf = std::string (*)(int32 Slot);

		FSaveSlots(IShellHost& InHost, FFileOf InFileOf);

		/** Where the player saved or loaded the last time; the first where they never did. */
		int32 Latest() const { return LatestSlot; }
		void Remember(int32 Slot);

		/** So many of the first slots hold all that the port has saved. */
		int32 InUse() const { return InUse(Host.NamesKept(), FileOf); }
		static int32 InUse(const std::vector<std::string>& Names, FFileOf FileOf);

	private:
		IShellHost& Host;
		FFileOf FileOf;
		int32 LatestSlot = 0;
	};
}
