#include "Guests/OtherSaves.h"

#include "Jazz1/Formats/SavedGame.h"
#include "Jazz2/Shell/KeptFiles.h"
#include "Library/GameFolder.h"
#include "Shell/SaveSlots.h"

#include <algorithm>

namespace Carrotus
{
	namespace
	{
		/** What the original has saved counts there until the port has a file of its own. */
		bool HasOriginals(const FGameFolder& Folder, int32 Slots, FSaveSlots::FFileOf FileOf)
		{
			bool bHasOne = false;
			for (int32 Slot = 0; Slot < Slots; ++Slot)
			{
				bHasOne = bHasOne || Folder.Has(FileOf(Slot));
			}
			return bHasOne;
		}
	}

	std::vector<EEdition> GamesWithSaves(const IShellHost& Host)
	{
		std::vector<EEdition> Games = Host.OtherGames();
		std::erase_if(Games,
			[&Host](EEdition Edition)
			{
				const std::optional<FInstalledEdition> Installed = Host.Installed(Edition);
				if (!Installed)
				{
					return true;
				}
				const bool bIsFirst = EditionOf(Edition).Game == EGame::Jazz1;
				const FSaveSlots::FFileOf FileOf = bIsFirst ? Jazz1::SaveFile : Jazz2::FKeptFiles::SlotFile;
				const int32 Slots = bIsFirst ? Jazz1::FSavedGame::SlotCount : Jazz2::FKeptFiles::SlotCount;
				return FSaveSlots::InUse(Host.NamesKeptBy(Edition), FileOf) == 0 && !HasOriginals(Installed->Files(), Slots, FileOf);
			});
		return Games;
	}
}
