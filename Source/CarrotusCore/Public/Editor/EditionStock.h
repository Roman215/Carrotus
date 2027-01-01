#pragma once

#include "Editor/Kit.h"
#include "Editor/ModelLevel.h"
#include "Editor/ThingShelf.h"
#include "Foundation/Result.h"
#include "Library/GameLibrary.h"

#include <memory>
#include <variant>

namespace Carrotus::Jazz2
{
	struct FGameFiles;
}

namespace Carrotus::Editor
{
	struct FFirstStock;

	/** What of an edition the player has levels are built from: read once, and kept while the editor is open. */
	class FEditionStock
	{
	public:
		CARROTUSCORE_API static TResult<std::shared_ptr<const FEditionStock>> Open(const FInstalledEdition& Installed);

		CARROTUSCORE_API const FGameFolder& Folder() const;
		/** Takes a moment: each of its things is looked at in play. */
		CARROTUSCORE_API TResult<FKit> KitFor(const FModelLevel& Model) const;
		/** What these levels of the edition have for others of the first game, each thing once. In the second game every level has all there is. Takes a moment as well. */
		CARROTUSCORE_API std::vector<FThingShelf::FEntry> EntriesOf(const std::vector<Episodes::FGameLevel>& Levels) const;
		/** Some things of one level, by their numbers in its game. */
		CARROTUSCORE_API std::vector<FThingShelf::FEntry> EntriesOf(const Episodes::FGameLevel& Level, const std::vector<int32>& Numbers) const;

	private:
		using FFirst = std::shared_ptr<const FFirstStock>;
		using FSecond = std::shared_ptr<const Jazz2::FGameFiles>;
		explicit FEditionStock(std::variant<FFirst, FSecond> InFiles) : Files(std::move(InFiles)) {}

		std::variant<FFirst, FSecond> Files;
	};
}
