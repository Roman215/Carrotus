#include "Editor/EditionStock.h"

#include "Editor/FirstShelf.h"
#include "Editor/SecondKit.h"
#include "Editor/SecondShelf.h"
#include "Jazz2/Shell/GameFiles.h"

#include <algorithm>

namespace Carrotus::Editor
{
	TResult<std::shared_ptr<const FEditionStock>> FEditionStock::Open(const FInstalledEdition& Installed)
	{
		const auto Kept = [](auto Files) { return std::shared_ptr<const FEditionStock>(new FEditionStock(std::move(Files))); };
		if (EditionOf(Installed.Edition).Game == EGame::Jazz2)
		{
			TResult<Jazz2::FGameFiles> Read = Jazz2::FGameFiles::Open(Installed, Jazz2::FGameFiles::English);
			return Read ? TResult(Kept(FSecond(std::make_shared<Jazz2::FGameFiles>(std::move(Read.Value()))))) : TResult<std::shared_ptr<const FEditionStock>>(Read.Error());
		}
		FGameFolder Folder = Installed.Files();
		const TResult<std::vector<uint8>> Program = Folder.Read(Installed.Program.filename().string());
		TResult<Jazz1::FProgramTables> Tables = Program ? Jazz1::ReadProgramTables(Program.Value()) : TResult<Jazz1::FProgramTables>(Program.Error());
		if (!Tables)
		{
			return Tables.Error();
		}
		return Kept(FFirst(std::make_shared<FFirstStock>(std::move(Folder), std::move(Tables.Value()))));
	}

	const FGameFolder& FEditionStock::Folder() const
	{
		return std::visit([](const auto& Each) -> const FGameFolder& { return Each->Folder; }, Files);
	}

	TResult<FKit> FEditionStock::KitFor(const FModelLevel& Model) const
	{
		const auto* const First = std::get_if<FFirst>(&Files);
		const auto* const FirstLevel = std::get_if<FModelLevel::FFirst>(&Model.Beginning());
		if ((First != nullptr) != (FirstLevel != nullptr))
		{
			return MakeError("the level is of the other game");
		}
		if (First != nullptr)
		{
			return MakeKit(**First, **FirstLevel, Episodes::FirstPlaceOf(Model.Model().File).value_or(Episodes::FFirstPlace{}));
		}
		return MakeKit(*std::get<FSecond>(Files), *std::get<FModelLevel::FSecond>(Model.Beginning()));
	}

	std::vector<FThingShelf::FEntry> FEditionStock::EntriesOf(const std::vector<Episodes::FGameLevel>& Levels) const
	{
		const auto* const First = std::get_if<FFirst>(&Files);
		if (First != nullptr)
		{
			return Editor::EntriesOf(**First, Levels);
		}
		return Levels.empty() ? std::vector<FThingShelf::FEntry>() : Editor::EntriesOf(*std::get<FSecond>(Files), Levels.front());
	}

	std::vector<FThingShelf::FEntry> FEditionStock::EntriesOf(const Episodes::FGameLevel& Level, const std::vector<int32>& Numbers) const
	{
		std::vector<FThingShelf::FEntry> Entries;
		if (Numbers.empty())
		{
			return Entries;
		}
		if (const auto* const Second = std::get_if<FSecond>(&Files))
		{
			return Editor::EntriesOf(**Second, Level, Numbers);
		}
		AddEntries(*std::get<FFirst>(Files), Level, [&Numbers](const Jazz1::FLevel&, int32 Number) { return std::ranges::find(Numbers, Number) != Numbers.end(); }, Entries);
		return Entries;
	}
}
