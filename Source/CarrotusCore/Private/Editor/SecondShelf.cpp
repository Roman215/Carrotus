#include "Editor/SecondShelf.h"

#include "Editor/SecondKit.h"
#include "Editor/SecondStage.h"
#include "Editor/SecondThings.h"
#include "Guests/LentThings.h"
#include "Jazz2/Mods/GameArt.h"
#include "Jazz2/Shell/GameFiles.h"

#include <algorithm>

namespace Carrotus::Editor
{
	namespace
	{
		/** Light is as the first game has it, nobody has coins, and what is for those who play against each other is never there. */
		void KeepWhatApplies(FThingKind& Kind)
		{
			constexpr std::size_t Difficulties = 3;
			std::erase_if(Kind.Numbers, [&Kind](const FThingNumber& Number) { return Number.Name == CommonNumbers[1] || !Guests::CanBeLent(Number.Put(Kind.Number, Number.Most())); });
			const auto IsThere = std::ranges::find(Kind.Numbers, CommonNumbers[0], &FThingNumber::Name);
			if (IsThere != Kind.Numbers.end())
			{
				IsThere->Meanings.resize(Difficulties);
			}
		}
	}

	std::vector<FThingShelf::FEntry> EntriesOf(const Jazz2::FGameFiles& Stock, const Episodes::FGameLevel& Stage, std::span<const int32> Only)
	{
		std::vector<FThingKind> Kinds = ReadThings(Stock);
		std::erase_if(Kinds, [Only](const FThingKind& Kind)
			{ return !Guests::CanBeLent(Kind.Number) || (!Only.empty() && std::ranges::find(Only, static_cast<int32>(Kind.Number)) == Only.end()); });
		const TResult<Jazz2::FLevelFile> Level = Stock.ReadLevel(Stage.File);
		const TResult<std::unique_ptr<FSecondStage>> Opened = Level ? FSecondStage::Open(Stock, Level.Value(), Kinds) : TResult<std::unique_ptr<FSecondStage>>(Level.Error());
		const TResult<FColourSet> Colours = Jazz2::ReadFigureColours(Stock.Folder);
		std::vector<FThingShelf::FEntry> Entries;
		if (!Opened || !Colours)
		{
			return Entries;
		}
		const auto Shared = std::make_shared<const FColourSet>(Colours.Value());
		Opened.Value()->LookAt(Kinds);
		for (FThingKind& Kind : Kinds)
		{
			const auto Number = static_cast<int32>(Kind.Number);
			KeepWhatApplies(Kind);
			Kind.Colours = Shared;
			Kind.Number |= Episodes::OtherGameMark;
			Entries.push_back({std::make_shared<const FThingKind>(std::move(Kind)), {Stage, Number}, {}});
		}
		std::ranges::stable_sort(Entries, {}, [](const FThingShelf::FEntry& Entry) { return std::pair(Entry.Kind->Group, !Entry.Kind->Picture.IsThere()); });
		return Entries;
	}
}
