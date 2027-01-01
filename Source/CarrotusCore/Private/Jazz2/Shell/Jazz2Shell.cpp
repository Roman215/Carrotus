#include "Jazz2/Shell/Shell.h"

#include "GameScripts.h"
#include "Guests/FirstTravel.h"
#include "Guests/OpenFirstJazz.h"
#include "Guests/OpenFirstPanel.h"
#include "Shell/VisitHost.h"
#include "Shell/WayBack.h"

namespace Carrotus::Jazz2
{
	namespace
	{
		/** Nothing where the player does not have the first game, or it cannot be read: this one goes on without him. */
		std::shared_ptr<const FFirstJazz> InviteFirstJazz(const IShellHost& Host, const FAnimationLibrary& Animations)
		{
			const std::optional<FInstalledEdition> FirstGame = Host.Installed(EEdition::Jazz1);
			if (!FirstGame)
			{
				return nullptr;
			}
			TResult<FFirstJazz> Jazz = OpenFirstJazz(*FirstGame, Animations);
			return Jazz ? std::make_shared<const FFirstJazz>(std::move(Jazz.Value())) : nullptr;
		}

		std::unique_ptr<IPlayPanel> BorrowPanel(const IShellHost& Host, const FGameFiles& Files)
		{
			const std::optional<FInstalledEdition> FirstGame = Host.Installed(EEdition::Jazz1);
			if (!FirstGame)
			{
				return nullptr;
			}
			TResult<std::unique_ptr<IPlayPanel>> Panel = OpenFirstPanel(*FirstGame, Files.Folder, Files.Animations);
			return Panel ? std::move(Panel.Value()) : nullptr;
		}

		std::unique_ptr<ILevelWay> BorrowWay(const IShellHost& Host, const FGameFiles& Files)
		{
			const std::optional<FInstalledEdition> FirstGame = Host.Installed(EEdition::Jazz1);
			if (!FirstGame || Files.FirstJazz == nullptr)
			{
				return nullptr;
			}
			TResult<std::unique_ptr<ILevelWay>> Way = OpenFirstTravel(*FirstGame, Host.Installed(EEdition::HolidayHare95), *Files.FirstJazz, Host.Seed());
			return Way ? std::move(Way.Value()) : nullptr;
		}

		TResult<std::unique_ptr<FGameParts>> ReadParts(const FInstalledEdition& Installed, IShellHost& Host)
		{
			const std::string& Language = Host.Settings().SecondGame.Language;
			TResult<FGameFiles> Files = FGameFiles::Open(Installed, Language.empty() ? FGameFiles::English : std::string_view(Language));
			if (!Files)
			{
				return Files.Error();
			}
			TResult<FMenuArt> Art = FMenuArt::Read(Files.Value().Animations, Files.Value().Data, Files.Value().Tables);
			if (!Art)
			{
				return Art.Error();
			}
			Files.Value().FirstJazz = InviteFirstJazz(Host, Files.Value().Animations);
			Files.Value().OwnEpisodes = [&Host] { return Episodes::FindEpisodes(Host.PlayersFolder(), Host.Settings().ModOptions); };
			Files.Value().Others = [&Host](EEdition Edition) { return Host.Installed(Edition); };
			Art.Value().Add(Files.Value().FirstJazz);
			std::unique_ptr<IPlayPanel> Panel = BorrowPanel(Host, Files.Value());
			std::unique_ptr<ILevelWay> Way = BorrowWay(Host, Files.Value());
			auto Game = std::make_unique<FGameParts>(std::move(Files.Value()), std::move(Art.Value()), Host);
			Game->Panel = std::move(Panel);
			Game->Way = std::move(Way);
			return Game;
		}
	}

	FShell::FShell(std::unique_ptr<FVisitHost> InVisitor, std::unique_ptr<FGameParts> InGame, TScript<> Program, const FGameEntry& Entry)
		: Visitor(std::move(InVisitor)), Game(std::move(InGame)), SettingsBefore(Game->Settings())
	{
		if (std::optional<FWayBack> Way = FWayBack::Of(Entry))
		{
			ToEditor = std::make_unique<FWayBack>(std::move(*Way));
		}
		Game->Menus.Stage.ShowNothing();
		Script.Begin(std::move(Program));
	}

	FShell::~FShell() = default;

	TResult<std::unique_ptr<IGameShell>> FShell::Open(const FInstalledEdition& Installed, IShellHost& Host, std::optional<FStartAt> StartAt)
	{
		TResult<std::unique_ptr<FGameParts>> Read = ReadParts(Installed, Host);
		if (!Read)
		{
			return Read.Error();
		}
		FGameParts& Parts = *Read.Value();
		return std::unique_ptr<IGameShell>(new FShell(nullptr, std::move(Read.Value()), RunProgram(Parts, std::move(StartAt))));
	}

	TResult<std::unique_ptr<IGameShell>> FShell::Open(const FInstalledEdition& Installed, IShellHost& Host, const FGameEntry& Entry)
	{
		std::unique_ptr<FVisitHost> Visitor = FVisitHost::For(Host, Entry);
		TResult<std::unique_ptr<FGameParts>> Read = ReadParts(Installed, Visitor ? static_cast<IShellHost&>(*Visitor) : Host);
		if (!Read)
		{
			return Read.Error();
		}
		FGameParts& Parts = *Read.Value();
		// Without a level it begins at its title.
		return std::unique_ptr<IGameShell>(new FShell(std::move(Visitor), std::move(Read.Value()),
			Entry.Visit ? RunVisit(Parts, *Entry.Visit) : RunProgram(Parts, Entry.bToMenus ? std::optional(FStartAt{}) : std::nullopt), Entry));
	}

	FStepRate FShell::Rate() const { return {FMenuClock::TicksPerSecond, 1}; }

	void FShell::SetArea(FDisplaySize Area) { Game->Area = Area; }
	FPixelScale FShell::Scale() const { return Game->Shown == EShown::Way ? Game->WayFit.Scale : Game->Shown == EShown::Level ? Game->LevelFit.Scale : Game->Scale; }

	void FShell::Step(const FStepInput& Input)
	{
		if (IsOver())
		{
			return;
		}
		if (const std::optional<FGameEntry> Back = ToEditor ? ToEditor->Step(Input) : std::nullopt)
		{
			Game->Host.GoTo(*Back);
			return;
		}
		if (Visitor)
		{
			Visitor->Follow();
		}
		FMenus& Menus = Game->Menus;
		Game->FitToArea();
		Menus.Stage.Clock.Step();
		if (const FPlayerSettings& Now = Game->Settings(); Now.SecondGame != SettingsBefore.SecondGame)
		{
			SettingsBefore = Now;
			Game->Sound.SetOptions(Now.SecondGame);
		}
		Menus.Input = FControlInput(Input, Game->Settings().Controls);
		Menus.Keys.Step(Menus.Input);
		Game->Shakes.Step();
		if (Game->Way)
		{
			Game->Way->BeginStep(Input, Game->Settings().Controls, Game->WayFit.Width);
		}
		Script.Step();
		if (Game->Way)
		{
			Game->Sound.Take(Game->Way->TakeSounds());
		}
		if (Game->Shown == EShown::Way)
		{
			Game->Way->EndStep();
		}
	}

	bool FShell::IsPlaying() const { return Game->bPlays; }
	bool FShell::IsWriting() const { return Game->Menus.Keys.LetterUse == ELetterUse::Write; }
	bool FShell::HasRun() const { return Game->bPlays && Game->Settings().Styles.InSecondGame == EPlayStyle::SecondGame; }
	bool FShell::FiresWhileHeld() const { return Game->bPlays && Game->Shown == EShown::Level && Jazz2::FiresWhileHeld(Game->Level->World, Game->Level->State.Players.front()); }
	bool FShell::IsOver() const { return Game->bIsOver; }

	const FFrame& FShell::Latest() const
	{
		return Game->Shown == EShown::Level ? Game->Level->Picture.Latest() : Game->Shown == EShown::Way ? Game->Way->Screen().Frame() : Game->Menus.Stage.Latest();
	}

	const FFrame* FShell::Previous() const
	{
		return Game->Shown == EShown::Level ? Game->Level->Picture.Previous() : Game->Shown == EShown::Way ? nullptr : Game->Menus.Stage.Previous();
	}

	const FImageSheet& FShell::Sheet() const
	{
		return Game->Shown == EShown::Level ? Game->Level->Picture.Sheet() : Game->Shown == EShown::Way ? Game->Way->Screen().Sheet() : Game->Menus.Stage.Sheet();
	}

	uint32 FShell::SheetNumber() const
	{
		// Levels have the odd numbers; the menus have one sheet all along, the even ones after it are the way's.
		constexpr uint32 OfMenus = 2;
		return Game->Shown == EShown::Level ? 2 * Game->LevelsBegun + 1 : Game->Shown == EShown::Way ? OfMenus + 2 * Game->Way->Screen().SheetCount() : OfMenus;
	}

	void FShell::RenderSound(std::span<int16> Out) { Game->Sound.Render(Out); }
	FRumbles FShell::Shaking() const { return Game->Settings().bVibration ? Game->Shakes.Now() : FRumbles{}; }
}
