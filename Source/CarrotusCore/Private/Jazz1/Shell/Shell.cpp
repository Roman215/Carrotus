#include "Jazz1/Shell/Shell.h"

#include "Jazz1/Bonus/FineStage.h"
#include "Jazz1/Menus/MenuColours.h"
#include "Jazz1/Menus/MenuMark.h"
#include "Jazz1/Mods/GameArt.h"
#include "Scripts.h"
#include "Shell/PartyInput.h"
#include "Shell/UpdateCheck.h"
#include "Shell/VisitHost.h"
#include "Shell/WayBack.h"

namespace Carrotus::Jazz1
{
	namespace
	{
		TScript<> RunFrom(FShellParts& Shell, FStartAt StartAt)
		{
			StartGame(Shell.Play, StartAt.Difficulty, Shell.Tables.BlastAnimation, StartAt.Party.Count);
			Shell.Game.World = StartAt.World;
			Shell.Game.Level = StartAt.Level;
			Shell.Game.WorldBefore = StartAt.World;
			co_await Shell.TakeParty(StartAt.Party);
			Shell.TakeControls();
			co_await RunLevels(Shell);
			co_await RunProgram(Shell);
		}

		TResult<std::unique_ptr<FShellParts>> ReadParts(const FInstalledEdition& Installed, IShellHost& Host)
		{
			FGameFolder Folder = Installed.Files();
			const TResult<std::vector<uint8>> Program = Folder.Read(Installed.Program.filename().string());
			if (!Program)
			{
				return Program.Error();
			}
			TResult<FProgramTables> Tables = ReadProgramTables(Program.Value());
			if (!Tables)
			{
				return Tables.Error();
			}
			PutWordsOver(Folder, Tables.Value());
			TResult<FMenuArt> Art = LoadMenuArt(Folder, Program.Value());
			if (!Art)
			{
				return Art.Error();
			}
			TResult<FSoundSet> MenuSounds = LoadMenuSounds(Folder);
			if (!MenuSounds)
			{
				return MenuSounds.Error();
			}
			return std::make_unique<FShellParts>(Installed.Edition, std::move(Folder), std::move(Tables.Value()), std::move(Art.Value()), std::move(MenuSounds.Value()), Host);
		}
	}

	FShell::FShell(std::unique_ptr<FVisitHost> InVisitor, std::unique_ptr<FShellParts> InParts, TScript<> Program, const FGameEntry& Entry)
		: Visitor(std::move(InVisitor)), Parts(std::move(InParts))
	{
		if (std::optional<FWayBack> Way = FWayBack::Of(Entry))
		{
			ToEditor = std::make_unique<FWayBack>(std::move(*Way));
		}
		Script.Begin(std::move(Program));
		ShowCanvas();
	}

	FShell::~FShell() = default;

	TResult<std::unique_ptr<IGameShell>> FShell::Open(const FInstalledEdition& Installed, IShellHost& Host, std::optional<FStartAt> StartAt)
	{
		TResult<std::unique_ptr<FShellParts>> Read = ReadParts(Installed, Host);
		if (!Read)
		{
			return Read.Error();
		}
		FShellParts& Shell = *Read.Value();
		return std::unique_ptr<IGameShell>(new FShell(nullptr, std::move(Read.Value()), StartAt ? RunFrom(Shell, *StartAt) : RunProgram(Shell)));
	}

	TResult<std::unique_ptr<IGameShell>> FShell::Open(const FInstalledEdition& Installed, IShellHost& Host, const FGameEntry& Entry)
	{
		std::unique_ptr<FVisitHost> Visitor = FVisitHost::For(Host, Entry);
		TResult<std::unique_ptr<FShellParts>> Read = ReadParts(Installed, Visitor ? static_cast<IShellHost&>(*Visitor) : Host);
		if (!Read)
		{
			return Read.Error();
		}
		FShellParts& Shell = *Read.Value();
		return std::unique_ptr<IGameShell>(new FShell(std::move(Visitor), std::move(Read.Value()), Entry.Visit ? RunVisit(Shell, *Entry.Visit) : RunProgram(Shell, !Entry.bToMenus), Entry));
	}

	FStepRate FShell::Rate() const
	{
		const bool bMoves = Parts->Shown == EShown::BonusStage || (ShowsLevel() && Parts->Level->bMoved);
		return bMoves && Parts->bSlowMotion ? FStepRate{VgaRate.Steps, VgaRate.Seconds * 2} : VgaRate;
	}

	void FShell::SetArea(FDisplaySize Area) { Parts->Area = Area; }
	FPixelScale FShell::Scale() const { return ShowsLevel() ? Parts->Level->Picture.Scale() : Parts->Scale; }

	void FShell::Step(const FStepInput& Input)
	{
		if (IsOver() || Failure())
		{
			return;
		}
		if (ShowsLevel())
		{
			Parts->Level->bMoved = false;
		}
		if (const std::optional<FGameEntry> Back = ToEditor ? ToEditor->Step(Input) : std::nullopt)
		{
			Parts->Host.GoTo(*Back);
			return;
		}
		if (Visitor)
		{
			Visitor->Follow();
		}
		Parts->FitToArea();
		FitMenus();
		const FPlayerSettings& Settings = Parts->Host.Settings();
		Parts->Input = FShellInput(Input, Settings.Controls);
		if (IsPlaying() && ShareKeyboard(Parts->ControlsOfParty))
		{
			Parts->Input.KeepFor(Settings.SecondGame.SecondKeyboard);
		}
		Parts->Menus.Keys.Step(Parts->Input.ForMenus(Parts->Menus.Keys.LetterUse));
		Parts->Shakes.Step();
		Script.Step();
		// A page that a menu has kept and brought back is as wide as it was then.
		FitMenus();
		Parts->Sound.Step();
		if (ShowsLevel())
		{
			FLevelInPlay& Level = *Parts->Level;
			if (Level.Picture.IsOutdated())
			{
				Level.Picture.DrawAgain(Parts->Play, Level.Output);
			}
			Level.CoverPicture();
		}
		else
		{
			ShowCanvas();
		}
	}

	bool FShell::ShowsLevel() const { return Parts->Shown == EShown::Level; }
	const FFineStage* FShell::FineStage() const { return Parts->Shown == EShown::BonusStage ? Parts->Bonus->Picture.FineStage() : nullptr; }

	void FShell::FitMenus()
	{
		Parts->Menus.Screen.SetMargin(FMenuScreen::MarginFor(Parts->Width));
	}

	void FShell::ShowCanvas()
	{
		if (Parts->Shown == EShown::Menus)
		{
			const FMenuScreen& Screen = Parts->Menus.Screen;
			Canvas.Show(Screen.Pixels(), Screen.Width(), Screen.Height(), Parts->Width);
			Canvas.SetColours(Screen.Colours());
			if (const FPicturePutOn& Over = Screen.Shown.Over; Over.Picture != nullptr)
			{
				Canvas.PutOver(*Over.Picture, Screen.Margin() + Over.X, Over.Y, Screen.Light());
			}
			if (Screen.bIsMainMenu && Parts->Menus.bIsMenuDrawn)
			{
				ShowMark();
			}
		}
		else if (Parts->Shown == EShown::Scene)
		{
			Canvas.Show(Parts->Scene->Pixels(), FScenePlayer::Width, FScenePlayer::Height, Parts->Width);
			Canvas.SetColours(Parts->Scene->Colours());
		}
	}

	void FShell::ShowMark()
	{
		constexpr int32 FromEdge = 3;
		FUpdateCheck* const Updates = Parts->Host.Updates();
		if (Updates == nullptr)
		{
			return;
		}
		if (Mark == nullptr)
		{
			Mark = std::make_unique<FMenuMark>();
		}
		const FMenuScreen& Screen = Parts->Menus.Screen;
		Mark->Step(*Updates, Parts->Menus.Art.Font, MainMenuPictures(Parts->Menus).Colours);
		const FColouredPicture& Picture = Mark->Picture();
		// The pad for the fingers has the lower corners.
		const bool bAbove = Parts->Host.IsTouched();
		const int32 FromMiddle = Parts->Width / 2 - FromEdge - (bAbove ? Picture.Width : 0);
		Canvas.PutOver(Picture, Screen.Width() / 2 + (bAbove ? FromMiddle : -FromMiddle), bAbove ? FromEdge : Screen.Height() - FromEdge - Picture.Height, Screen.Light(), FInk::Clearing(0));
	}

	bool FShell::IsWriting() const { return Parts->Menus.Keys.LetterUse == ELetterUse::Text; }
	bool FShell::HasRun() const { return ShowsLevel() && Parts->Level->Guests.front() != nullptr && Parts->Host.Settings().Styles.InFirstGame == EPlayStyle::SecondGame; }
	bool FShell::FiresWhileHeld() const { return ShowsLevel() && Jazz1::FiresWhileHeld(Parts->Level->World, Parts->Play, Parts->Level->Guests.front().get()); }

	bool FShell::IsPlaying() const
	{
		return Parts->Shown == EShown::BonusStage || (ShowsLevel() && !Parts->Level->HasWindow());
	}

	bool FShell::IsOver() const { return Parts->bIsOver; }

	void FShell::Prepare(double Alpha)
	{
		if (FineStage() != nullptr)
		{
			Parts->Bonus->Picture.DrawFinely(Alpha);
		}
		else if (Parts->Shown == EShown::BonusStage)
		{
			Parts->Bonus->Picture.Draw(Alpha, Stage);
			Canvas.Show(Stage.Numbers, Stage.Width, Stage.Height, Parts->Width);
			Canvas.SetColours(Parts->Bonus->Picture.Colours());
		}
	}

	const FFrame& FShell::Latest() const { return ShowsLevel() ? Parts->Level->Picture.Latest() : FineStage() != nullptr ? FineStage()->Frame() : Canvas.Frame(); }

	const FFrame* FShell::Previous() const
	{
		return ShowsLevel() && Parts->Level->bMoved ? Parts->Level->Picture.Previous() : nullptr;
	}

	const FImageSheet& FShell::Sheet() const { return ShowsLevel() ? Parts->Level->Picture.Sheet() : FineStage() != nullptr ? FineStage()->Sheet() : Canvas.Sheet(); }

	uint32 FShell::SheetNumber() const
	{
		// Levels and what is shown as finely as they are have the odd numbers, everything else the even ones.
		return ShowsLevel() || FineStage() != nullptr ? 2 * Parts->SheetsMade + 1 : 2 * Canvas.SheetCount();
	}

	void FShell::RenderSound(std::span<int16> Out) { Parts->Sound.Render(Out); }
	FRumbles FShell::Shaking() const { return Parts->Host.Settings().bVibration ? Parts->Shakes.Now() : FRumbles{}; }
	const std::optional<FError>& FShell::Failure() const { return Parts->Failure; }
}
