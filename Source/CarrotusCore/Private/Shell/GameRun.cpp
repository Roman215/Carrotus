#include "Shell/GameRun.h"

#include "Editor/EditorShell.h"
#include "RunHost.h"
#include "Shell/GameProgram.h"
#include "Shell/PlayersGames.h"

#include <utility>

namespace Carrotus
{
	namespace
	{
		TResult<std::unique_ptr<IGameShell>> Open(const FInstalledEdition& Found, IShellHost& Host, const FGameStart& Start)
		{
			const bool bIsFirstGame = EditionOf(Found.Edition).Game == EGame::Jazz1;
			if (Start.From && Start.From->Editor)
			{
				return Editor::FEditorShell::Open(Host, *Start.From->Editor);
			}
			if (Start.From)
			{
				return bIsFirstGame ? Jazz1::FShell::Open(Found, Host, *Start.From) : Jazz2::FShell::Open(Found, Host, *Start.From);
			}
			return bIsFirstGame ? Jazz1::FShell::Open(Found, Host, Start.Jazz1Level) : Jazz2::FShell::Open(Found, Host, Start.Jazz2Level);
		}
	}

	FGameRun::FGameRun(IGameProgram& InProgram, FPlayersGames& InGames, std::filesystem::path InSavesFolder, std::filesystem::path InModsFolder)
		: Program(InProgram), Games(InGames), SavesFolder(std::move(InSavesFolder)), ModsFolder(std::move(InModsFolder))
	{
	}

	FGameRun::~FGameRun() { End(); }

	bool FGameRun::Refuse(std::string Why)
	{
		Trouble = std::move(Why);
		Program.Tell(ETold::Trouble, Trouble);
		return false;
	}

	std::optional<EEdition> FGameRun::Choose() const
	{
		const FGameLibrary& Library = Games.Library();
		const FEdition* const Last = FindEdition(Program.Settings().LastEdition);
		if (Last != nullptr && Library.Find(Last->Id) != nullptr)
		{
			return Last->Id;
		}
		return Library.Editions.empty() ? std::nullopt : std::optional(Library.Editions.front().Edition);
	}

	bool FGameRun::Begin(const FGameStart& Start)
	{
		const std::optional<EEdition> Edition = Start.Edition ? Start.Edition : Choose();
		if (!Edition || Games.Library().Find(*Edition) == nullptr)
		{
			return Refuse("The game that is to begin is not among those found.");
		}
		return Begin(*Edition, Start);
	}

	bool FGameRun::Begin(EEdition Edition, const FGameStart& Start)
	{
		End();
		const FEdition& Known = EditionOf(Edition);
		Games.TakeMods(ModsFolder);
		Host = std::make_unique<FRunHost>(Program, Games, Edition, SavesFolder, ModsFolder);
		TResult<std::unique_ptr<IGameShell>> Opened = Open(*Games.Library().Find(Edition), *Host, Start);
		if (!Opened)
		{
			return Refuse(std::string(Known.Title) + " could not be read: " + Opened.Error().Message);
		}
		Shell = std::move(*Opened);
		SheetOfGame.reset();
		if (Area.IsSet())
		{
			Shell->SetArea(Area);
		}
		Clock = FStepClock(Shell->Rate());
		KeptUp = std::chrono::steady_clock::now();
		const bool bIsVisit = Start.From && (Start.From->Visit || Start.From->Editor);
		if (!bIsVisit && Program.Settings().LastEdition != Known.Key)
		{
			FPlayerSettings Changed = Program.Settings();
			Changed.LastEdition = Known.Key;
			Program.ChangeSettings(Changed);
		}
		Program.Hear(Shell.get());
		return true;
	}

	void FGameRun::End()
	{
		if (Shell != nullptr)
		{
			Program.Hear(nullptr);
		}
		Shell.reset();
		Host.reset();
	}

	FGameRun::EOutcome FGameRun::Advance(double Seconds)
	{
		Clock.SetRate(Shell->Rate());
		const int32 Steps = Clock.Advance(static_cast<int64>(Seconds * FStepClock::NanosecondsPerSecond));
		for (int32 Step = 0; Step < Steps; ++Step)
		{
			Shell->Step(Keys.Take(Program.Settings().Controls, Shell->IsPlaying()));
		}
		Games.TellOfMods();
		if (Shell->Failure())
		{
			Refuse("The game cannot go on: " + Shell->Failure()->Message);
			End();
			return EOutcome::Failed;
		}
		if (Host->NextGame())
		{
			FGameStart Next;
			Next.From = Host->NextGame();
			return Begin(Next.From->Game, Next) ? EOutcome::GoesOn : EOutcome::Failed;
		}
		if (Shell->IsOver())
		{
			End();
			return EOutcome::Over;
		}
		return EOutcome::GoesOn;
	}

	FGameRun::EOutcome FGameRun::KeepUp(bool bHeld)
	{
		using FClock = std::chrono::steady_clock;
		// A step that read files took longer than any of play. That time does not count, or what comes next would begin with steps nobody has seen.
		constexpr std::chrono::milliseconds LongestOfPlay(8);
		const FClock::time_point Now = FClock::now();
		const double Seconds = std::chrono::duration<double>(Now - std::exchange(KeptUp, Now)).count();
		if (bHeld)
		{
			return EOutcome::GoesOn;
		}
		const EOutcome Outcome = Advance(Seconds);
		if (const FClock::time_point Then = FClock::now(); Then - Now > LongestOfPlay)
		{
			KeptUp = Then;
		}
		return Outcome;
	}

	FFrameShown FGameRun::Show(FDisplaySize InArea)
	{
		Area = InArea;
		Shell->SetArea(Area);
		const double Alpha = Clock.FractionToNext();
		Shell->Prepare(Alpha);
		const FDisplayOptions& Display = Program.Settings().Display;
		const FPictureLook Look = Shell->Pointer() != IGameShell::EPointer::None
			? FPictureLook{}
			: FPictureLook{Display.Art == EPictureArt::Smooth, Display.bGlow, Display.Screen == EScreenKind::Tube, Display.bLights};
		if (SheetOfGame != Shell->SheetNumber())
		{
			SheetOfGame = Shell->SheetNumber();
			++SheetsShown;
		}
		return {Shell->Latest(), Shell->Previous(), Alpha, Shell->Sheet(), SheetsShown, Look};
	}
}
