#include "Editor/EpisodePage.h"
#include "Editor/PlayerNames.h"

#include <algorithm>

namespace Carrotus::Editor
{
	using Episodes::FLevelHead;

	void FEpisodePage::AskSource(int32 World)
	{
		AboutWorld = World;
		Sources.clear();
		std::vector<FListDialog::FLine> Lines;
		// A game plays an episode from its first level to its last: all of them are built from the same.
		const std::optional<EEdition> Only = Desk.Episode->BuiltFrom();
		const std::vector<std::string>& Levels = Episode().Worlds[static_cast<std::size_t>(World)].Levels;
		if (const std::optional<FLevelHead> Last = Levels.empty() ? std::nullopt : Desk.HeadOf(Levels.back()))
		{
			Sources.push_back({Last->Model.Edition, {}, {}, Last->Model.File});
			Lines.push_back({.Text = "Another with the tiles of " + NameOf(Levels.back()), .Beside = "empty"});
		}
		// Those of the game it is for come first.
		std::vector<FEdition> Editions(KnownEditions().begin(), KnownEditions().end());
		std::ranges::stable_partition(Editions, [this](const FEdition& Edition) { return Edition.Game == Episode().Game; });
		for (const FEdition& Edition : Editions)
		{
			const std::optional<FInstalledEdition> Installed = !Only || *Only == Edition.Id ? Host.Installed(Edition.Id) : std::nullopt;
			if (!Installed)
			{
				continue;
			}
			Sources.push_back({});
			Lines.push_back({.Text = std::string(Edition.Title), .bIsHead = true});
			for (FGameEpisode& From : ListEpisodes(*Installed))
			{
				Lines.push_back({.Text = From.Name});
				Sources.push_back(std::move(From));
			}
			Lines.push_back({.Text = "Every level there is", .Beside = "by their files"});
			Sources.push_back({Edition.Id, {}, {}, {}});
		}
		List.Open(Source, "A New Level Takes After One Of ...", std::move(Lines));
	}

	void FEpisodePage::AskStage(const FGameEpisode& From)
	{
		const std::optional<FInstalledEdition> Installed = Host.Installed(From.Edition);
		if (!Installed)
		{
			return;
		}
		Stages.clear();
		std::vector<FListDialog::FLine> Lines;
		if (From.Key.empty())
		{
			for (const Episodes::FGameLevel& Level : AllLevels(*Installed))
			{
				Lines.push_back({.Text = Level.File});
				Stages.push_back({Level.File.substr(0, Level.File.find('.')), {.Model = Level, .bBeginsEmpty = false}});
			}
		}
		for (const FGameWorld& World : From.Key.empty() ? std::vector<FGameWorld>() : ReadWorlds(*Installed, From, FDesk::PlanetsOf(Host)))
		{
			Lines.push_back({.Text = World.Name, .bIsHead = true});
			Stages.emplace_back();
			for (const FGameStage& Each : World.Stages)
			{
				Lines.push_back({.Text = Each.Head.Name, .Beside = Each.Head.Model.File});
				Stages.push_back(Each);
			}
		}
		List.Open(Stage, From.Name.empty() ? "Every Level There Is" : From.Name, std::move(Lines));
	}

	void FEpisodePage::AskBeginning()
	{
		List.Open(Beginning, "How It Begins",
			{{.Text = "Empty, with its tiles, things and music", .Beside = "to build your own"}, {.Text = "As it is in the game", .Beside = "to play or to change"}});
	}

	void FEpisodePage::AddLevel(bool bIsEmpty)
	{
		std::size_t Count = 1;
		std::ranges::for_each(Episode().Worlds, [&Count](const Episodes::FOwnWorld& World) { Count += World.Levels.size(); });
		FLevelHead Head{.Model = Chosen.Head.Model, .bBeginsEmpty = bIsEmpty, .Name = bIsEmpty ? "Level " + std::to_string(Count) : Chosen.Head.Name};
		Episodes::FLevelText Text;
		Episodes::WriteHead(Head, Text);
		constexpr int32 Last = 1 << 20;
		Desk.Episode->Add({AboutWorld, Last}, bIsEmpty ? "level" + std::to_string(Count) : Chosen.Key, std::move(Text));
	}

	void FEpisodePage::AskWay(EList Way, const std::string& Level)
	{
		About = Level;
		const std::optional<FLevelHead> Head = Desk.HeadOf(Level);
		const std::string Is = !Head ? std::string() : Way == Next ? Head->Next : Head->Secret;
		std::vector<FListDialog::FLine> Lines{{.Text = Way == Next ? "The one after it in the list" : "It has no secret way"}};
		Stages.assign(1, {});
		int32 Now = 0;
		for (const Episodes::FOwnWorld& World : Episode().Worlds)
		{
			Lines.push_back({.Text = World.Name, .bIsHead = true});
			Stages.emplace_back();
			for (const std::string& Each : World.Levels)
			{
				Now = Each == Is ? static_cast<int32>(Lines.size()) : Now;
				Lines.push_back({.Text = NameOf(Each), .Beside = Each});
				Stages.push_back({Each, {}});
			}
		}
		if (Way == Next)
		{
			Now = Is == Episodes::EndOfEpisode ? static_cast<int32>(Lines.size()) : Now;
			Lines.push_back({.Text = "The end of the episode"});
			Stages.push_back({std::string(Episodes::EndOfEpisode), {}});
		}
		List.Open(Way, Way == Next ? "Where the End Leads" : "Where the Secret Way Leads", std::move(Lines), Now);
	}

	void FEpisodePage::AskPlanet(int32 World)
	{
		AboutWorld = World;
		Where.assign(1, {});
		std::vector<FListDialog::FLine> Lines{{.Text = "The one its first level takes after"}};
		const std::optional<Episodes::FGameLevel>& Is = Episode().Worlds[static_cast<std::size_t>(World)].Planet;
		int32 Now = Is ? FListDialog::None : 0;
		const std::optional<EEdition> Only = Desk.Episode->BuiltFrom();
		for (const FEdition& Edition : KnownEditions())
		{
			const std::optional<FInstalledEdition> Installed = !Only || EditionOf(*Only).Game == Edition.Game ? Host.Installed(Edition.Id) : std::nullopt;
			if (!Installed)
			{
				continue;
			}
			Where.emplace_back();
			Lines.push_back({.Text = std::string(Edition.Title), .bIsHead = true});
			const FPlanets There = FDesk::PlanetsOf(Host);
			for (const FGameEpisode& From : ListEpisodes(*Installed))
			{
				for (const FGameWorld& Each : ReadWorlds(*Installed, From, There))
				{
					const Episodes::FGameLevel& Level = Each.Stages.front().Head.Model;
					Now = Is == Level ? static_cast<int32>(Lines.size()) : Now;
					Lines.push_back({.Text = Each.Name, .Beside = From.Name});
					Where.push_back(Level);
				}
			}
		}
		List.Open(Planet, "The Planet of This World", std::move(Lines), Now);
	}

	void FEpisodePage::AskWho()
	{
		Players = AllPlayers(Host);
		std::vector<FListDialog::FLine> Lines;
		std::ranges::transform(Players, std::back_inserter(Lines), [this](const FVisitor& Each) { return FListDialog::FLine{.Text = NameOfPlayer(Host, Each)}; });
		const auto Is = std::ranges::find(Players, Desk.Who);
		List.Open(Who, "Who You Are", std::move(Lines), Is != Players.end() ? static_cast<int32>(Is - Players.begin()) : FListDialog::None);
	}

	void FEpisodePage::Take(EList What, std::size_t Answer)
	{
		switch (What)
		{
		case Source:
			if (Sources[Answer].Key.empty() && !Sources[Answer].FirstLevel.empty())
			{
				Chosen = {{}, {.Model = {Sources[Answer].Edition, Sources[Answer].FirstLevel}}};
				AddLevel(true);
			}
			else
			{
				AskStage(FGameEpisode(Sources[Answer]));
			}
			break;
		case Stage:
			Chosen = Stages[Answer];
			AskBeginning();
			break;
		case Beginning:
			AddLevel(Answer == 0);
			break;
		case Next:
		case Secret:
			if (std::optional<FLevelHead> Head = Desk.HeadOf(About))
			{
				(What == Next ? Head->Next : Head->Secret) = Stages[Answer].Key;
				Desk.SetHead(About, *Head);
			}
			break;
		case Planet:
			Desk.Episode->Change().Worlds[static_cast<std::size_t>(AboutWorld)].Planet = Answer == 0 ? std::nullopt : std::optional(Where[Answer]);
			break;
		case Who:
			Desk.Who = Players[Answer];
			break;
		case Difficulty:
			Desk.Difficulty = static_cast<int32>(Answer);
			break;
		}
	}

	void FEpisodePage::StepLists()
	{
		if (const std::optional<int32> Answer = List.Step(Ui))
		{
			Take(static_cast<EList>(List.Purpose()), static_cast<std::size_t>(*Answer));
		}
	}

	void FEpisodePage::StepQuestion()
	{
		if (!Question.Step(Ui))
		{
			return;
		}
		if (Question.Purpose() == DropLevel)
		{
			Desk.RemoveLevel(About);
			return;
		}
		const std::vector<std::string> Levels = Episode().Worlds[static_cast<std::size_t>(AboutWorld)].Levels;
		std::ranges::for_each(Levels, [this](const std::string& Level) { Desk.RemoveLevel(Level); });
		std::vector<Episodes::FOwnWorld>& Worlds = Desk.Episode->Change().Worlds;
		Worlds.erase(Worlds.begin() + AboutWorld);
	}
}
