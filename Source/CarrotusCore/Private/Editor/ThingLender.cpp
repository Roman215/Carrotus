#include "Editor/ThingLender.h"

#include "Editor/Desk.h"
#include "Editor/GameEpisodes.h"
#include "Episodes/LevelBuild.h"
#include "Episodes/ThingCarrier.h"

#include <algorithm>
#include <iterator>
#include <set>

namespace Carrotus::Editor
{
	using Episodes::FGameLevel;
	using Episodes::FThingSources;

	namespace
	{
		/** The same kind of thing by the number a level has for it. */
		std::shared_ptr<const FThingKind> Numbered(FThingKind Kind, uint32 Number)
		{
			Kind.Number = Number;
			return std::make_shared<const FThingKind>(std::move(Kind));
		}
	}

	std::optional<FGameLevel> FThingLender::SecondGamesLevel() const
	{
		for (const EEdition Edition : {EEdition::Jazz2, EEdition::ChristmasChronicles})
		{
			const std::optional<FInstalledEdition> Installed = Host.Installed(Edition);
			const std::vector<FGameEpisode> There = Installed ? ListEpisodes(*Installed) : std::vector<FGameEpisode>();
			if (!There.empty())
			{
				return FGameLevel{Edition, There.front().FirstLevel};
			}
		}
		return std::nullopt;
	}

	bool FThingLender::HasFirstGame() const
	{
		return std::ranges::any_of(KnownEditions(), [this](const FEdition& Edition) { return Edition.Game == EGame::Jazz1 && Host.Installed(Edition.Id); });
	}

	std::span<const FLendingWorld> FThingLender::Worlds(EGame Goal) const
	{
		const std::span<const FLendingWorld> All = AllWorlds();
		// All begin with a title but the second game.
		const bool bHasSecondGame = !All.empty() && !All.front().Levels.empty();
		return All.subspan(Goal == EGame::Jazz2 && bHasSecondGame ? 1 : 0);
	}

	const std::vector<FLendingWorld>& FThingLender::AllWorlds() const
	{
		std::vector<FLendingWorld>& All = Desk.Lent.Worlds;
		if (!All.empty())
		{
			return All;
		}
		if (const std::optional<FGameLevel> Stage = SecondGamesLevel())
		{
			All.push_back({std::string(EditionOf(EEdition::Jazz2).Title), "All of its things", {*Stage}});
		}
		const FPlanets Planets = FDesk::PlanetsOf(Host);
		for (const FEdition& Edition : KnownEditions())
		{
			const std::optional<FInstalledEdition> Installed = Edition.Game == EGame::Jazz1 ? Host.Installed(Edition.Id) : std::nullopt;
			if (!Installed)
			{
				continue;
			}
			All.push_back({std::string(Edition.Title), {}, {}});
			for (const FGameEpisode& Episode : ListEpisodes(*Installed))
			{
				for (const FGameWorld& World : ReadWorlds(*Installed, Episode, Planets))
				{
					FLendingWorld& Each = All.emplace_back(FLendingWorld{World.Name, Episode.Name, {}});
					std::ranges::transform(World.Stages, std::back_inserter(Each.Levels), [](const FGameStage& Stage) { return Stage.Head.Model; });
				}
			}
		}
		return All;
	}

	std::shared_ptr<const FThingShelf> FThingLender::ShelfOf(const FLendingWorld& World, const FModelLevel& Goal) const
	{
		const TResult<std::shared_ptr<const FEditionStock>> Stock = Desk.StockOf(Host, World.Levels.front().Edition);
		if (!Stock)
		{
			return nullptr;
		}
		const auto [All, bIsNew] = Desk.Lent.Shelves.try_emplace(Episodes::WriteGameLevel(World.Levels.front()));
		if (bIsNew)
		{
			All->second = Stock.Value()->EntriesOf(World.Levels);
		}
		const auto* const First = std::get_if<FModelLevel::FFirst>(&Goal.Beginning());
		const auto CanGo = [&Goal, First](const FThingShelf::FEntry& Entry)
		{
			if (First == nullptr)
			{
				return Episodes::CanGoToSecondGame(Entry.Event);
			}
			// What is from the level that this one takes after it has already.
			return Entry.IsOfSecondGame() || (Entry.Source.Level != Goal.Model() && Episodes::CanTravel(Entry.Event, **First));
		};
		FThingShelf Shelf{World.Name, {}};
		std::ranges::copy_if(All->second, std::back_inserter(Shelf.Entries), CanGo);
		return std::make_shared<const FThingShelf>(std::move(Shelf));
	}

	void FThingLender::AddNamed(const FDrawing& Drawing, FKit& Kit) const
	{
		std::set<int32> OfSecondGame;
		for (const uint32 Thing : Drawing.Things)
		{
			Kit.Game == EGame::Jazz1 && Episodes::IsOfSecondGame(Thing) ? void(OfSecondGame.insert(static_cast<int32>(Episodes::KindOfCell(Thing) & ~Episodes::OtherGameMark))) : void();
		}
		if (const std::optional<FGameLevel> Stage = OfSecondGame.empty() ? std::nullopt : SecondGamesLevel())
		{
			const TResult<std::shared_ptr<const FEditionStock>> Stock = Desk.StockOf(Host, Stage->Edition);
			for (const FThingShelf::FEntry& Entry : Stock ? Stock.Value()->EntriesOf(*Stage, {OfSecondGame.begin(), OfSecondGame.end()}) : std::vector<FThingShelf::FEntry>())
			{
				Kit.Brought.push_back(Entry.Kind);
			}
		}
		const FThingSources& Sources = Drawing.Sources;
		std::vector<FGameLevel> Levels;
		for (const auto& [Number, Source] : Sources)
		{
			if (std::ranges::find(Levels, Source.Level) == Levels.end())
			{
				Levels.push_back(Source.Level);
			}
		}
		for (const FGameLevel& Level : Levels)
		{
			const TResult<std::shared_ptr<const FEditionStock>> Stock = Desk.StockOf(Host, Level.Edition);
			if (!Stock)
			{
				continue;
			}
			std::vector<int32> Numbers;
			for (const auto& [Number, Source] : Sources)
			{
				Source.Level == Level ? Numbers.push_back(Source.Number) : void();
			}
			for (const FThingShelf::FEntry& Entry : Stock.Value()->EntriesOf(Level, Numbers))
			{
				for (const auto& [Number, Source] : Sources)
				{
					if (Source == Entry.Source)
					{
						Kit.Brought.push_back(Numbered(*Entry.Kind, Episodes::CellOfSource(Number, Kit.Game)));
					}
				}
			}
		}
	}

	std::optional<uint32> FThingLender::Bring(const FThingShelf::FEntry& Entry, FOpenLevel& Level) const
	{
		if (Entry.IsOfSecondGame())
		{
			const uint32 Number = Entry.Kind->Number;
			Level.Kit->KindOf(Number) == nullptr ? Level.Kit->Brought.push_back(Entry.Kind) : void();
			return Number;
		}
		const EGame Game = Level.Kit->Game;
		const FThingSources& Has = Level.Work.Drawing().Sources;
		if (const auto Known = std::ranges::find_if(Has, [&Entry](const auto& Each) { return Each.second == Entry.Source; }); Known != Has.end())
		{
			return Episodes::CellOfSource(Known->first, Game);
		}
		const auto HasHad = [&Level, Game](uint32 Number) { return Level.Work.HasHad(Episodes::CellOfSource(Number, Game)); };
		FThingSources Wanted = Has;
		std::erase_if(Wanted, [&HasHad](const auto& Each) { return !HasHad(Each.first); });
		uint32 Number = Episodes::FirstBroughtThing;
		while (Wanted.contains(Number) || (!Has.contains(Number) && HasHad(Number)))
		{
			++Number;
		}
		if (Number > Episodes::LastBroughtThing)
		{
			return std::nullopt;
		}
		Wanted[Number] = Entry.Source;
		const Episodes::FLevelHead& Head = Level.Work.Drawing().Settings.Head;
		const TResult<std::shared_ptr<const FEditionStock>> Stock = Desk.StockOf(Host, Head.Model.Edition);
		const auto Others = [this](EEdition Edition) { return Host.Installed(Edition); };
		if (!Stock || !Episodes::FindRoom(Stock.Value()->Folder(), Head, Wanted, Others).contains(Number))
		{
			return std::nullopt;
		}
		const uint32 Cell = Episodes::CellOfSource(Number, Game);
		Level.Kit->Brought.push_back(Numbered(*Entry.Kind, Cell));
		Level.Work.SetSource(Number, Entry.Source);
		return Cell;
	}
}
