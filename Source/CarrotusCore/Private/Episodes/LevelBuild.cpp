#include "Episodes/LevelBuild.h"

#include "CellWords.h"
#include "Episodes/FirstLevel.h"
#include "Episodes/SecondLevel.h"
#include "Guests/LentThings.h"
#include "LentStage.h"
#include "Library/GameFolder.h"
#include "Mods/OwnFolders.h"
#include "ThingHomes.h"

#include <algorithm>
#include <iterator>
#include <map>
#include <memory>
#include <utility>

namespace Carrotus::Episodes
{
	namespace
	{
		FError OfAnotherGame() { return MakeError("the level does not say which level of this game it takes after"); }

		bool IsOf(EGame Game, const FLevelHead& Head) { return EditionOf(Head.Model.Edition).Game == Game; }

		/** Brings a level all it can have of these, and says by what numbers it has them. */
		std::map<uint32, uint8> BringThings(const FGameFolder& Folder, const FOtherEditions& Others, const FLevelHead& Head, const FThingSources& Sources, Jazz1::FLevel& Level)
		{
			std::map<uint32, uint8> Numbers;
			auto Goal = std::make_unique<FWorldlyLevel>();
			Goal->Level = std::move(Level);
			if (FindArt(Folder, FirstPlaceOf(Head.Model.File)->World, *Goal))
			{
				FThingHomes Homes(
					[&](EEdition Edition) -> std::optional<FGameFolder>
					{
						if (Edition == Head.Model.Edition)
						{
							return Folder;
						}
						const std::optional<FInstalledEdition> Other = Others ? Others(Edition) : std::nullopt;
						return Other ? std::optional(Other->Files()) : std::nullopt;
					});
				FThingCarrier Carrier(*Goal);
				for (const auto& [Number, Source] : Sources)
				{
					const FWorldlyLevel* const Home = Homes.Find(Source.Level);
					if (const std::optional<uint8> There = Home != nullptr ? Carrier.Bring(*Home, Source.Number) : std::nullopt)
					{
						Numbers.emplace(Number, *There);
					}
				}
				Carrier.Finish();
			}
			Level = std::move(Goal->Level);
			return Numbers;
		}

		/** Takes what is of the second game out of the cells. How many of these are nothing that can be there. */
		int32 LendThings(FBroughtCells& Cells, Jazz1::FLevel& Level)
		{
			std::vector<uint32> Words(Level.Grid.size());
			int32 Unfit = 0;
			const std::size_t Lent = std::erase_if(Cells, [&](const auto& Cell) {
				const uint32 Word = Cell.second & ~OtherGameMark;
				const bool bIsLent = IsOfSecondGame(Cell.second);
				const bool bFits = bIsLent && Guests::CanBeLent(Word);
				Words[Cell.first] = bFits ? Word : 0;
				Unfit += bIsLent && !bFits ? 1 : 0;
				return bIsLent;
			});
			Level.Lent = Lent > static_cast<std::size_t>(Unfit) ? std::make_shared<const std::vector<uint32>>(std::move(Words)) : nullptr;
			return Unfit;
		}

		/** Puts what a level was brought from others onto its tiles. How many of these stay empty. */
		int32 PutThings(const std::map<uint32, uint8>& Numbers, const FBroughtCells& Cells, Jazz1::FLevel& Level)
		{
			int32 Empty = 0;
			for (const auto& [Place, Thing] : Cells)
			{
				const auto Number = Numbers.find(Thing);
				if (Number == Numbers.end())
				{
					++Empty;
					continue;
				}
				Level.Grid[Place % Jazz1::LevelColumns * Jazz1::LevelRows + Place / Jazz1::LevelColumns] |= static_cast<uint16>(Number->second << 8);
			}
			CountThings(Level);
			return Empty;
		}
	}

	std::optional<FFirstPlace> FirstPlaceOf(std::string_view File)
	{
		constexpr std::string_view Name = "level";
		constexpr uint32 MostWorlds = 999;
		constexpr uint32 MostLevels = 9;
		const std::string Small = Mods::InSmall(File);
		const std::size_t Dot = Small.find('.');
		if (!Small.starts_with(Name) || Dot == std::string::npos)
		{
			return std::nullopt;
		}
		const std::optional<uint32> Level = NumberUpTo(std::string_view(Small).substr(Name.size(), Dot - Name.size()), MostLevels);
		const std::optional<uint32> World = NumberUpTo(std::string_view(Small).substr(Dot + 1), MostWorlds);
		return Level && World ? std::optional(FFirstPlace{static_cast<int32>(*World), static_cast<int32>(*Level)}) : std::nullopt;
	}

	TResult<Jazz1::FLevel> BeginFirst(const FGameFolder& Folder, const FLevelHead& Head)
	{
		const std::optional<FFirstPlace> Place = IsOf(EGame::Jazz1, Head) ? FirstPlaceOf(Head.Model.File) : std::nullopt;
		if (!Place)
		{
			return OfAnotherGame();
		}
		const TResult<std::vector<uint8>> File = Folder.Read(Head.Model.File);
		TResult<Jazz1::FLevel> Model = File ? Jazz1::ReadLevel(File.Value(), Place->Level, Place->World) : TResult<Jazz1::FLevel>(File.Error());
		return Model && Head.bBeginsEmpty ? TResult<Jazz1::FLevel>(WithoutCells(Model.Value())) : std::move(Model);
	}

	TResult<Jazz2::FLevelFile> BeginSecond(const FGameFolder& Folder, const FLevelHead& Head, const FPrepare& Prepare)
	{
		if (!IsOf(EGame::Jazz2, Head))
		{
			return OfAnotherGame();
		}
		const TResult<std::vector<uint8>> File = Folder.Read(Head.Model.File);
		TResult<Jazz2::FLevelFile> Model = File ? Jazz2::ReadLevelFile(File.Value()) : TResult<Jazz2::FLevelFile>(File.Error());
		if (Model && Prepare)
		{
			Prepare(Head.Model.File, Model.Value());
		}
		return Model && Head.bBeginsEmpty ? TResult<Jazz2::FLevelFile>(WithoutCells(Model.Value())) : std::move(Model);
	}

	TResult<FFirstBuild> BuildFirst(const FGameFolder& Folder, const FLevelText& Text, const FOtherEditions& Others)
	{
		const std::optional<FLevelHead> Head = ReadHead(Text);
		TResult<Jazz1::FLevel> Beginning = Head ? BeginFirst(Folder, *Head) : TResult<Jazz1::FLevel>(OfAnotherGame());
		if (!Beginning)
		{
			return Beginning.Error();
		}
		FFirstBuild Build;
		Build.Model = *FirstPlaceOf(Head->Model.File);
		FBroughtCells Brought;
		Build.Level = LayOver(Text, std::move(Beginning.Value()), Build.Unread, &Brought);
		Build.Unread += LendThings(Brought, Build.Level);
		if (!Brought.empty())
		{
			const std::map<uint32, uint8> Numbers = BringThings(Folder, Others, *Head, ReadSources(Text), Build.Level);
			Build.Unread += PutThings(Numbers, Brought, Build.Level);
		}
		return Build;
	}

	std::set<uint32> FindRoom(const FGameFolder& Folder, const FLevelHead& Head, const FThingSources& Sources, const FOtherEditions& Others)
	{
		if (EditionOf(Head.Model.Edition).Game == EGame::Jazz2)
		{
			return FindRoomForFirstThings(Sources, Others);
		}
		TResult<Jazz1::FLevel> Level = BeginFirst(Folder, Head);
		std::set<uint32> Found;
		if (Level)
		{
			std::ranges::transform(BringThings(Folder, Others, Head, Sources, Level.Value()), std::inserter(Found, Found.end()), [](const auto& Each) { return Each.first; });
		}
		return Found;
	}

	TResult<FSecondBuild> BuildSecond(const FGameFolder& Folder, const FLevelText& Text, const FPrepare& Prepare, const FOtherEditions& Others)
	{
		const std::optional<FLevelHead> Head = ReadHead(Text);
		TResult<Jazz2::FLevelFile> Beginning = Head ? BeginSecond(Folder, *Head, Prepare) : TResult<Jazz2::FLevelFile>(OfAnotherGame());
		if (!Beginning)
		{
			return Beginning.Error();
		}
		FSecondBuild Build;
		Build.Level = LayOver(Text, std::move(Beginning.Value()), Build.Unread);
		Build.Unread += LendFirstThings(ReadSources(Text), Others, Build.Level);
		return Build;
	}
}
