#include "LentStage.h"

#include "Episodes/FirstLevel.h"
#include "Guests/FirstSet.h"
#include "Jazz1/Formats/Program.h"
#include "Jazz1/Sound/SoundFiles.h"
#include "ThingHomes.h"

#include <algorithm>
#include <array>
#include <iterator>
#include <map>

namespace Carrotus::Episodes
{
	namespace
	{
		using FPlaced = Guests::FFirstThings::FPlaced;

		/** The cells that name something of the first game, each with the number of its source. */
		std::vector<FPlaced> TakeCells(Jazz2::FLevelFile& Level)
		{
			const int32 Width = Level.Layers[Jazz2::PlayLayer].Width;
			std::vector<FPlaced> Cells;
			for (std::size_t Place = 0; Place < Level.Events.size(); ++Place)
			{
				if (uint32& Word = Level.Events[Place]; IsOfFirstGame(Word))
				{
					const auto Cell = static_cast<int32>(Place);
					Cells.push_back({Cell % Width, Cell / Width, static_cast<uint8>(Word & Jazz2::EventWord::NumberMask)});
					Word = 0;
				}
			}
			return Cells;
		}

		/** A level of the first game that is to have only what it is brought, and what its things let go. */
		void MakeEmpty(Jazz1::FLevel& Level)
		{
			Level.Grid.fill(0);
			for (std::size_t Number = 0; Number < Level.Events.size(); ++Number)
			{
				if (std::ranges::find(LetGoByNumber, Number) == LetGoByNumber.end())
				{
					Level.Events[Number] = {};
				}
			}
			Level.WaterY = DryLevel;
			Level.View = 0;
			Level.Physics = 0;
			CountThings(Level);
		}

		TResult<Jazz1::FProgramTables> TablesOf(const FInstalledEdition& Edition)
		{
			const TResult<std::vector<uint8>> Program = Edition.Files().Read(Edition.Program.filename().string());
			return Program ? Jazz1::ReadProgramTables(Program.Value()) : TResult<Jazz1::FProgramTables>(Program.Error());
		}

		/** A level of the first game that has only things of others, by the numbers those say. */
		struct FStage
		{
			std::unique_ptr<FWorldlyLevel> Level;
			FInstalledEdition Edition;
			FFirstPlace Place;
			std::map<uint32, uint8> Numbers;
		};

		/** Nothing where the player has none of the levels they are from. */
		std::optional<FStage> Furnish(const FThingSources& Sources, const FOtherEditions& Others)
		{
			const auto InstalledOf = [&Others](EEdition Edition) { return Others ? Others(Edition) : std::nullopt; };
			FThingHomes Homes(
				[&InstalledOf](EEdition Edition)
				{
					const std::optional<FInstalledEdition> Installed = InstalledOf(Edition);
					return Installed ? std::optional(Installed->Files()) : std::nullopt;
				});
			// Any of their levels has all that they need besides themselves.
			const auto First = std::ranges::find_if(Sources, [&Homes](const auto& Each) { return Homes.Find(Each.second.Level) != nullptr; });
			if (First == Sources.end())
			{
				return std::nullopt;
			}
			const FGameLevel& Named = First->second.Level;
			FStage Stage{std::make_unique<FWorldlyLevel>(*Homes.Find(Named)), *InstalledOf(Named.Edition), *FirstPlaceOf(Named.File), {}};
			MakeEmpty(Stage.Level->Level);
			FThingCarrier Carrier(*Stage.Level, EGame::Jazz2);
			for (const auto& [Number, Source] : Sources)
			{
				const FWorldlyLevel* const Home = Homes.Find(Source.Level);
				if (const std::optional<uint8> There = Home != nullptr ? Carrier.Bring(*Home, Source.Number) : std::nullopt)
				{
					Stage.Numbers.emplace(Number, *There);
				}
			}
			Carrier.Finish();
			return Stage;
		}
	}

	int32 LendFirstThings(const FThingSources& Sources, const FOtherEditions& Others, Jazz2::FLevelFile& Level)
	{
		std::vector<FPlaced> Cells = TakeCells(Level);
		const auto NoneFits = static_cast<int32>(Cells.size());
		FThingSources Asked = Sources;
		std::erase_if(Asked, [&Cells](const auto& Each) { return std::ranges::find(Cells, Each.first, &FPlaced::Number) == Cells.end(); });
		std::optional<FStage> Stage = Furnish(Asked, Others);
		const TResult<Jazz1::FProgramTables> Tables = Stage ? TablesOf(Stage->Edition) : TResult<Jazz1::FProgramTables>(MakeError("nothing can be there"));
		if (!Tables)
		{
			return NoneFits;
		}
		const std::map<uint32, uint8>& Numbers = Stage->Numbers;
		std::erase_if(Cells, [&Numbers](const FPlaced& Cell) { return !Numbers.contains(Cell.Number); });
		std::ranges::for_each(Cells, [&Numbers](FPlaced& Cell) { Cell.Number = Numbers.at(Cell.Number); });
		const auto Unfit = NoneFits - static_cast<int32>(Cells.size());
		if (Cells.empty())
		{
			return Unfit;
		}
		FWorldlyLevel& Home = *Stage->Level;
		const TResult<Jazz1::FSoundSet> Sounds = Jazz1::LoadSounds(Stage->Edition.Files(), Home.Level, 0);
		Level.Lent = Guests::MakeFirstThings(Jazz1::MakePlayWorld(std::move(Home.Level), std::move(Home.Sprites), Tables.Value(), Stage->Place.World, Stage->Place.Level), Home.Colours,
			Sounds ? Sounds.Value() : Jazz1::FSoundSet{}, std::move(Cells));
		return Unfit;
	}

	std::set<uint32> FindRoomForFirstThings(const FThingSources& Sources, const FOtherEditions& Others)
	{
		std::set<uint32> Found;
		if (const std::optional<FStage> Stage = Furnish(Sources, Others))
		{
			std::ranges::transform(Stage->Numbers, std::inserter(Found, Found.end()), [](const auto& Each) { return Each.first; });
		}
		return Found;
	}
}
