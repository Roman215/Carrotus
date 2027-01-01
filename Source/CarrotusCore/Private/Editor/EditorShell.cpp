#include "Editor/EditorShell.h"

#include "Editor/EpisodePage.h"
#include "Editor/LevelPage.h"
#include "Editor/ShelfPage.h"
#include "Episodes/EpisodeWays.h"

#include <algorithm>

namespace Carrotus::Editor
{
	struct FEditorShell::FParts
	{
		FParts(IShellHost& InHost, std::shared_ptr<FDesk> InDesk) : Host(InHost), Desk(std::move(InDesk)) {}

		IShellHost& Host;
		std::shared_ptr<FDesk> Desk;
		FDisplaySize Area{1280, 720};
		FFrame Frame;
		FUiInput Input;
		FLevelSketcher Sketcher;
		/** The one of them that is shown. */
		std::unique_ptr<FShelfPage> Shelf;
		std::unique_ptr<FEpisodePage> Episode;
		std::unique_ptr<FLevelPage> Level;
		std::optional<std::string> News;
		uint32 Sheets = 0;
		std::optional<FError> Failure;
		int32 StepsUnwritten = 0;

		FEditorPage* Page() const
		{
			return Level ? static_cast<FEditorPage*>(Level.get()) : Episode ? static_cast<FEditorPage*>(Episode.get()) : Shelf.get();
		}

		/** Opens the page the desk is at. */
		void OpenPage();
		bool OpenLevel();
		void GoTo(FDesk::EPage Wanted);
		/** False where it could not be written, which the player is told. */
		bool Write(bool bAll = false);
		void Leave();
		/** Plays a level, or the episode from its beginning. */
		void Play(const std::string& Key);
		void StepPage(const FStepInput& Now);
		/** Paints the page without anything being done to it. */
		void Repaint();

		std::optional<FPointerPlace> Pointer;
	};

	void FEditorShell::FParts::OpenPage()
	{
		Shelf.reset();
		Episode.reset();
		Level.reset();
		++Sheets;
		if (Desk->Page == FDesk::EPage::Level && !OpenLevel())
		{
			Desk->Page = FDesk::EPage::Episode;
		}
		if (Desk->Page == FDesk::EPage::Episode)
		{
			Episode = std::make_unique<FEpisodePage>(Frame, Input, *Desk, Host, Sketcher);
		}
		else if (Desk->Page == FDesk::EPage::Shelf)
		{
			Shelf = std::make_unique<FShelfPage>(Frame, Input, *Desk, Host);
		}
		if (News)
		{
			Page()->Tell(*std::exchange(News, std::nullopt), true);
		}
	}

	bool FEditorShell::FParts::OpenLevel()
	{
		TResult<FOpenLevel*> Open = Desk->OpenLevel(Host, Desk->Level);
		if (!Open)
		{
			News = "This level cannot be opened: " + Open.Error().Message;
			return false;
		}
		FSurroundings Around;
		Around.Episode = Desk->Episode->Is().Name;
		for (const Episodes::FOwnWorld& World : Desk->Episode->Is().Worlds)
		{
			for (const std::string& Key : World.Levels)
			{
				const std::optional<Episodes::FLevelHead> Head = Desk->HeadOf(Key);
				Around.Levels.push_back({Key, Head ? Head->Name : std::string()});
			}
		}
		const EEdition Edition = Open.Value()->Model.Model().Edition;
		if (const TResult<std::shared_ptr<const FEditionStock>> Stock = Desk->StockOf(Host, Edition))
		{
			Around.Songs = AllSongs(Stock.Value()->Folder(), EditionOf(Edition).Game);
		}
		Level = std::make_unique<FLevelPage>(Frame, Input, *Open.Value(), std::move(Around), FThingLender(Host, *Desk));
		return true;
	}

	void FEditorShell::FParts::GoTo(FDesk::EPage Wanted)
	{
		Desk->Page = Wanted;
		OpenPage();
	}

	bool FEditorShell::FParts::Write(bool bAll)
	{
		StepsUnwritten = 0;
		if (const std::optional<FError> Failed = Desk->Write(Host, bAll))
		{
			Page()->Tell("It could not be written: " + Failed->Message, true);
			return false;
		}
		return true;
	}

	void FEditorShell::FParts::Leave()
	{
		Host.GoTo({Desk->Home, true});
	}

	void FEditorShell::FParts::Play(const std::string& Key)
	{
		const std::optional<Episodes::FLevelHead> Head = Desk->HeadOf(Key.empty() ? Desk->FirstLevel() : Key);
		if (!Write(true) || !Head)
		{
			return;
		}
		// As in the menus of the game the episode is for, whichever the player came from.
		EEdition Home = Desk->Home;
		for (const FEdition& Edition : KnownEditions())
		{
			const EGame Game = Desk->Episode->Is().Game;
			Home = EditionOf(Home).Game != Game && Edition.Game == Game && Host.Installed(Edition.Id) ? Edition.Id : Home;
		}
		FVisit Visit{.Home = Home, .Episode = Episodes::NameOf(Desk->Episode->Is(), Key), .Difficulty = Desk->Difficulty, .Who = {Desk->Who}, .Desk = Desk};
		Host.GoTo({.Game = Head->Model.Edition, .Visit = std::move(Visit)});
	}

	void FEditorShell::FParts::StepPage(const FStepInput& Now)
	{
		if (Shelf)
		{
			if (!Shelf->Step(Area, Now))
			{
				Leave();
			}
			else if (Desk->Episode)
			{
				GoTo(FDesk::EPage::Episode);
			}
			return;
		}
		if (Episode)
		{
			switch (Episode->Step(Area, Now))
			{
			case FEpisodePage::EWish::Leave:
				if (Write())
				{
					Desk->CloseEpisode();
					GoTo(FDesk::EPage::Shelf);
				}
				break;
			case FEpisodePage::EWish::Open:
				GoTo(FDesk::EPage::Level);
				break;
			case FEpisodePage::EWish::Try:
				Play(Desk->Level);
				break;
			case FEpisodePage::EWish::Play:
				Play({});
				break;
			default:
				break;
			}
			return;
		}
		switch (Level->Step(Area, Now))
		{
		case FLevelPage::EWish::Leave:
			if (Write())
			{
				GoTo(FDesk::EPage::Episode);
			}
			break;
		case FLevelPage::EWish::Try:
			Play(Desk->Level);
			break;
		default:
			break;
		}
	}

	void FEditorShell::FParts::Repaint()
	{
		// What can be scrolled has its bar only once it is known how high it is.
		constexpr int32 Times = 2;
		FStepInput Still;
		Still.Pointer = Pointer;
		for (int32 Time = 0; Time < Times; ++Time)
		{
			StepPage(Still);
		}
	}

	FEditorShell::FEditorShell(std::unique_ptr<FParts> InParts) : Parts(std::move(InParts)) {}
	FEditorShell::~FEditorShell() = default;

	std::unique_ptr<IGameShell> FEditorShell::Open(IShellHost& Host, const FEditorEntry& Entry)
	{
		auto Parts = std::make_unique<FParts>(Host, Entry.Desk != nullptr ? Entry.Desk : std::make_shared<FDesk>(Entry.Home));
		Parts->Frame.Colours.resize(1);
		Parts->OpenPage();
		return std::unique_ptr<IGameShell>(new FEditorShell(std::move(Parts)));
	}

	void FEditorShell::SetArea(FDisplaySize Area)
	{
		if (Parts->Area != Area || Parts->Frame.Items.empty())
		{
			Parts->Area = Area;
			Parts->Repaint();
		}
	}

	void FEditorShell::Step(const FStepInput& Input)
	{
		// Work of so long is not lost, whatever becomes of the program.
		constexpr int32 WrittenAfter = 60 * static_cast<int32>(StepsPerSecond);
		const uint32 Shown = Parts->Sheets;
		Parts->Pointer = Input.Pointer;
		Parts->StepPage(Input);
		if (Parts->Sheets != Shown)
		{
			// Nothing of the page before can be shown with the pictures of this one.
			Parts->Repaint();
		}
		Parts->StepsUnwritten = Parts->Desk->IsUnwritten() ? Parts->StepsUnwritten + 1 : 0;
		if (Parts->StepsUnwritten > WrittenAfter && Input.KeysHeld.empty())
		{
			Parts->Write();
		}
	}

	IGameShell::EPointer FEditorShell::Pointer() const { return Parts->Input.IsByController() ? EPointer::Own : EPointer::Mouse; }
	bool FEditorShell::IsWriting() const { return Parts->Page()->IsWriting(); }
	const FFrame& FEditorShell::Latest() const { return Parts->Frame; }
	const FImageSheet& FEditorShell::Sheet() const { return Parts->Page()->Sheet(); }
	uint32 FEditorShell::SheetNumber() const { return Parts->Sheets; }
	void FEditorShell::RenderSound(std::span<int16> Out) { std::ranges::fill(Out, int16{0}); }
	const std::optional<FError>& FEditorShell::Failure() const { return Parts->Failure; }
}
