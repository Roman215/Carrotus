#pragma once

#include "Editor/OpenLevel.h"
#include "Editor/ThingShelf.h"
#include "Shell/ShellHost.h"

#include <map>
#include <span>

namespace Carrotus::Editor
{
	class FDesk;

	/** A world by its levels, or an edition's title above its worlds. */
	struct FLendingWorld
	{
		std::string Name;
		std::string Episode;
		/** None for a title. */
		std::vector<Episodes::FGameLevel> Levels;
	};

	/** What has been read of other levels, which is kept while an episode is open. */
	struct FLentThings
	{
		std::vector<FLendingWorld> Worlds;
		/** By their first levels. */
		std::map<std::string, std::vector<FThingShelf::FEntry>> Shelves;
	};

	/** Gives levels things that others have: those of the first game all there are, and those of the second the first's. */
	class FThingLender
	{
	public:
		FThingLender(const IShellHost& InHost, FDesk& InDesk) : Host(InHost), Desk(InDesk) {}

		/** For levels of this game: every world of the first, in all editions the player has, and for the first's own before them the second game as one. */
		std::span<const FLendingWorld> Worlds(EGame Goal) const;
		bool HasFirstGame() const;
		/** What a level can have of a world's. */
		std::shared_ptr<const FThingShelf> ShelfOf(const FLendingWorld& World, const FModelLevel& Goal) const;
		/** Puts the things into a kit that its level has from elsewhere. */
		void AddNamed(const FDrawing& Drawing, FKit& Kit) const;
		/** By what number the level has a thing from now on; nothing where there is no room for it. */
		std::optional<uint32> Bring(const FThingShelf::FEntry& Entry, FOpenLevel& Level) const;

	private:
		const std::vector<FLendingWorld>& AllWorlds() const;
		/** Any will do for the second game's things to be looked at; nothing where the player does not have it. */
		std::optional<Episodes::FGameLevel> SecondGamesLevel() const;

		const IShellHost& Host;
		FDesk& Desk;
	};
}
