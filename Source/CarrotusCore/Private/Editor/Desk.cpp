#include "Editor/Desk.h"

#include "Episodes/LevelBuild.h"
#include "Jazz2/Formats/LevelFile.h"

#include <algorithm>

namespace Carrotus::Editor
{
	using Episodes::FLevelHead;

	namespace
	{
		FVisitor JazzOf(EGame Game) { return Game == EGame::Jazz1 ? EVisitor::FirstJazz : EVisitor::SecondJazz; }
	}

	void FDesk::Open(FOpenEpisode InEpisode)
	{
		CloseEpisode();
		Episode.emplace(std::move(InEpisode));
		Who = JazzOf(Episode->Is().Game);
		EpisodeScroll = {};
		Page = EPage::Episode;
	}

	void FDesk::CloseEpisode()
	{
		Levels.clear();
		Level.clear();
		Kits.clear();
		Lent = {};
		Episode.reset();
		Page = EPage::Shelf;
	}

	TResult<std::shared_ptr<const FEditionStock>> FDesk::StockOf(const IShellHost& Host, EEdition Edition)
	{
		std::shared_ptr<const FEditionStock>& Kept = Stocks[Edition];
		if (Kept == nullptr)
		{
			const std::optional<FInstalledEdition> Installed = Host.Installed(Edition);
			TResult<std::shared_ptr<const FEditionStock>> Read = Installed ? FEditionStock::Open(*Installed)
																		   : TResult<std::shared_ptr<const FEditionStock>>(MakeError(std::string(EditionOf(Edition).Title) + " is not there"));
			if (!Read)
			{
				return Read.Error();
			}
			Kept = std::move(Read.Value());
		}
		return Kept;
	}

	FOpenLevel* FDesk::FindOpen(std::string_view Key) const
	{
		const auto Found = std::ranges::find_if(Levels, [Key](const std::unique_ptr<FOpenLevel>& Each) { return Each->Key == Key; });
		return Found != Levels.end() ? Found->get() : nullptr;
	}

	TResult<FOpenLevel*> FDesk::OpenLevel(const IShellHost& Host, const std::string& Key)
	{
		if (FOpenLevel* const Open = FindOpen(Key))
		{
			return Open;
		}
		const std::optional<FLevelHead> Head = Episode ? Episode->HeadOf(Key) : std::nullopt;
		if (!Head)
		{
			return MakeError("the level's file makes no sense");
		}
		const TResult<std::shared_ptr<const FEditionStock>> Stock = StockOf(Host, Head->Model.Edition);
		if (!Stock)
		{
			return Stock.Error();
		}
		TResult<FModelLevel> Model = FModelLevel::Read(Stock.Value()->Folder(), *Head);
		if (!Model)
		{
			return Model.Error();
		}
		std::shared_ptr<const FKit>& Kit = Kits[Episodes::WriteGameLevel(Head->Model)];
		if (Kit == nullptr)
		{
			TResult<FKit> Made = Stock.Value()->KitFor(Model.Value());
			if (!Made)
			{
				return Made.Error();
			}
			Kit = std::make_shared<const FKit>(std::move(Made.Value()));
		}
		FDrawing Drawing = Model.Value().Draw(Episode->TextOf(Key));
		auto Own = std::make_shared<FKit>(*Kit);
		FThingLender(Host, *this).AddNamed(Drawing, *Own);
		return Levels.emplace_back(new FOpenLevel{Key, std::move(Model.Value()), std::move(Own), FLevelWork(std::move(Drawing)), {}}).get();
	}

	const FDrawing* FDesk::DrawingOf(std::string_view Key) const
	{
		const FOpenLevel* const Open = FindOpen(Key);
		return Open != nullptr ? &Open->Work.Drawing() : nullptr;
	}

	std::optional<FLevelHead> FDesk::HeadOf(std::string_view Key) const
	{
		const FOpenLevel* const Open = FindOpen(Key);
		return Open != nullptr ? std::optional(Open->Work.Drawing().Settings.Head) : Episode ? Episode->HeadOf(Key) : std::nullopt;
	}

	void FDesk::SetHead(const std::string& Key, const FLevelHead& Head)
	{
		if (FOpenLevel* const Open = FindOpen(Key))
		{
			FLevelSettings Settings = Open->Work.Drawing().Settings;
			Settings.Head = Head;
			Open->Work.SetSettings(std::move(Settings));
			return;
		}
		Episode->SetHead(Key, Head);
	}

	std::string FDesk::FirstLevel() const
	{
		return Episode->Is().FirstLevel([this](std::string_view Level) { return HeadOf(Level); });
	}

	std::string FDesk::LevelAfter(const std::string& Key) const
	{
		const std::optional<FLevelHead> Head = HeadOf(Key);
		return Head ? Episode->Is().LevelAfter(Key, *Head, [this](std::string_view Other) { return HeadOf(Other); }) : std::string();
	}

	void FDesk::RemoveLevel(const std::string& Key)
	{
		std::erase_if(Levels, [&Key](const std::unique_ptr<FOpenLevel>& Each) { return Each->Key == Key; });
		Episode->Remove(Key);
	}

	void FDesk::SetGame(EGame Game)
	{
		if (Game != Episode->Is().Game)
		{
			Who = Who == JazzOf(Episode->Is().Game) ? JazzOf(Game) : Who;
			Episode->Change().Game = Game;
		}
	}

	void FDesk::DoubleLevel(const std::string& Key)
	{
		TakeWork();
		const std::optional<Episodes::FOwnEpisode::FPlace> Place = Episode->Is().PlaceOf(Key);
		std::optional<FLevelHead> Head = Episode->HeadOf(Key);
		if (Place && Head)
		{
			Episodes::FLevelText Text = Episode->TextOf(Key);
			Head->Name += Head->Name.empty() ? "" : " Again";
			Episodes::WriteHead(*Head, Text);
			Episode->Add({Place->World, Place->Level + 1}, Key, std::move(Text));
		}
	}

	uint32 FDesk::VersionOf(const std::string& Key) const
	{
		const FOpenLevel* const Open = FindOpen(Key);
		return Open != nullptr ? Open->Work.Version() : 0;
	}

	FPlanets FDesk::PlanetsOf(const IShellHost& Host)
	{
		const std::optional<FInstalledEdition> First = Host.Installed(EEdition::Jazz1);
		const std::optional<FInstalledEdition> Holiday = Host.Installed(EEdition::HolidayHare95);
		return {First ? First->Files() : FGameFolder(), Holiday ? std::optional(Holiday->Files()) : std::nullopt};
	}

	std::shared_ptr<const Jazz1::FPlanet> FDesk::PlanetAt(const IShellHost& Host, const Episodes::FGameLevel& Where)
	{
		const auto [Kept, bIsNew] = Planets.try_emplace(Episodes::WriteGameLevel(Where));
		if (!bIsNew)
		{
			return Kept->second;
		}
		const std::optional<FInstalledEdition> Installed = Host.Installed(Where.Edition);
		if (!Installed)
		{
			return nullptr;
		}
		const FGameFolder Folder = Installed->Files();
		std::optional<Jazz1::FPlanet> Planet;
		if (EditionOf(Where.Edition).Game == EGame::Jazz1)
		{
			const std::optional<Episodes::FFirstPlace> Place = Episodes::FirstPlaceOf(Where.File);
			Planet = Place ? Jazz1::LoadPlanet(Folder, Place->World) : std::nullopt;
		}
		else
		{
			const TResult<std::vector<uint8>> Bytes = Folder.Read(Where.File);
			const TResult<Jazz2::FLevelFile> Read = Bytes ? Jazz2::ReadLevelFile(Bytes.Value()) : TResult<Jazz2::FLevelFile>(Bytes.Error());
			Planet = Read ? std::optional(PlanetsOf(Host).Find(Read->Tileset, Read->Name).Planet) : std::nullopt;
		}
		Kept->second = Planet ? std::make_shared<const Jazz1::FPlanet>(std::move(*Planet)) : nullptr;
		return Kept->second;
	}

	bool FDesk::IsUnwritten() const
	{
		return Episode && (Episode->IsUnwritten() || std::ranges::any_of(Levels, [](const std::unique_ptr<FOpenLevel>& Each) { return Each->Work.IsChanged(); }));
	}

	void FDesk::TakeWork()
	{
		for (const std::unique_ptr<FOpenLevel>& Each : Levels)
		{
			if (Each->Work.IsChanged())
			{
				Episodes::FLevelText Text = Episode->TextOf(Each->Key);
				Each->Model.Write(Each->Work.Drawing(), Text);
				Episode->SetText(Each->Key, std::move(Text));
				Each->Work.SetKept();
			}
		}
	}

	std::optional<FError> FDesk::Write(const IShellHost& Host, bool bAll)
	{
		if (!Episode || (!IsUnwritten() && !(bAll && Episode->Is().Folder.empty())))
		{
			return std::nullopt;
		}
		TakeWork();
		return Episode->Write(Episodes::FolderOfEpisodes(Host.PlayersFolder()));
	}
}
