#include "Engine/GameInstance.h"
#include "GenericPlatform/GenericPlatformInputDeviceMapper.h"
#include "GenericPlatform/InputDeviceMappingPolicy.h"
#include "Input/GameControllersSubsystem.h"
#include "InputCoreTypes.h"
#include "Misc/AutomationTest.h"
#include "Misc/ConfigCacheIni.h"
#include "PlayedGame.h"
#include "Shell/GameRunSubsystem.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	int32 ViewLeft(const FPlayedGame& Game)
	{
		return Game.Run().Playing()->Latest().Layers.front().X;
	}

	/** How many pixels are not black in so many columns of a picture. */
	int32 Lit(const TArray<FColor>& Pixels, int32 Width, int32 FirstColumn, int32 Columns)
	{
		int32 Count = 0;
		for (int32 Index = 0; Index < Pixels.Num(); ++Index)
		{
			const FColor& Pixel = Pixels[Index];
			const int32 Column = Index % Width;
			Count += Column >= FirstColumn && Column < FirstColumn + Columns && Pixel.R + Pixel.G + Pixel.B > 0 ? 1 : 0;
		}
		return Count;
	}

	/** How far the game's sound swings in its next seconds; songs begin softly. */
	int32 Loudest(const FPlayedGame& Game)
	{
		constexpr int32 Seconds = 3;
		constexpr int32 Sides = 2;
		TArray<int16> Heard;
		Heard.SetNumZeroed(Seconds * Sides * Carrotus::IGameShell::SoundRate);
		Game.Run().Playing()->RenderSound(std::span(Heard.GetData(), Heard.Num()));
		int32 Most = 0;
		for (const int16 Sample : Heard)
		{
			Most = FMath::Max(Most, FMath::Abs(static_cast<int32>(Sample)));
		}
		return Most;
	}

	void Tap(FPlayedGame& Game, const FKey& Key, double SecondsAfter)
	{
		Game.Press(Key);
		Game.Pass(0.1);
		Game.Release(Key);
		Game.Pass(SecondsAfter);
	}

	bool RunsFirstGame(const FPlayedGame& Game)
	{
		return Game.Run().IsRunning() && Game.Run().Playing()->Rate() == Carrotus::VgaRate;
	}

	bool CheckMenus(FAutomationTestBase& Test, Carrotus::EEdition Edition)
	{
		FPlayedGame Game(FIntPoint(2560, 1080));
		if (!Game.Begin(Edition))
		{
			Test.AddWarning(FString::Printf(TEXT("Nothing was played: %s"), *Game.Run().Problem()));
			return true;
		}
		Game.Draw();
		Game.Pass(3.0);
		Test.TestTrue(TEXT("The start is seen"), Lit(Game.Draw(), 2560, 0, 2560) > 100000);
		if (Carrotus::EditionOf(Edition).Game == Carrotus::EGame::Jazz2)
		{
			// Twice, the second time at once, to leave out all of its films.
			Tap(Game, EKeys::Escape, 0.1);
			Tap(Game, EKeys::Escape, 2.0);
		}
		Test.TestTrue(TEXT("The menu's music is heard"), Loudest(Game) > 1000);
		// Enter goes on from each page and takes what is offered first: the start, a new game, the first episode, the way there.
		constexpr int32 MostTries = 80;
		int32 Tries = 0;
		for (; Tries < MostTries && !Game.Run().Playing()->IsPlaying(); ++Tries)
		{
			Tap(Game, EKeys::Enter, 0.6);
			Game.Draw();
		}
		Test.TestTrue(TEXT("A level is reached by the menus"), Tries < MostTries);
		Game.Pass(2.0);
		Test.TestTrue(TEXT("It is seen"), Lit(Game.Draw(), 2560, 0, 2560) > 1000000);
		Test.TestTrue(TEXT("and heard"), Loudest(Game) > 1000);
		return true;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameRunTest, "Carrotus.Shell.KeysPlayTheGameInItsWindow",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGameRunTest::RunTest(const FString&)
{
	const FIntPoint Size(3840, 1080);
	FPlayedGame Game(Size);
	if (!Game.BeginLevel(TEXT("0,0")))
	{
		AddWarning(FString::Printf(TEXT("Nothing was played: %s"), *Game.Run().Problem()));
		return true;
	}
	Game.Draw();
	Game.Pass(4.0);
	const TArray<FColor> Pixels = Game.Draw();
	if (!TestEqual(TEXT("The window is drawn"), Pixels.Num(), Size.X * Size.Y))
	{
		return false;
	}
	// The 200 rows of the picture stand 1000 high, at 4 by 5 pixels each.
	TestEqual(TEXT("The level fills a window of twice the width"), Game.Run().Playing()->Latest().Width, Size.X / 4);
	TestTrue(TEXT("from its left edge"), Lit(Pixels, Size.X, 0, 40) > 4000);
	TestTrue(TEXT("to its right one"), Lit(Pixels, Size.X, Size.X - 40, 40) > 4000);

	const int32 Start = ViewLeft(Game);
	Game.Press(EKeys::Right);
	// A turtle can stand in the way for a while.
	for (int32 Tries = 0; Tries < 20 && ViewLeft(Game) < Start + 100; ++Tries)
	{
		Game.Pass(0.5);
	}
	TestTrue(TEXT("The right key runs to the right"), ViewLeft(Game) >= Start + 100);
	Game.LoseFocus();
	Game.Pass(2.0);
	const int32 Stopped = ViewLeft(Game);
	Game.Pass(1.0);
	TestEqual(TEXT("The window's focus lost, the player stands"), ViewLeft(Game), Stopped);
	Game.Press(EKeys::Gamepad_DPad_Left);
	Game.Pass(2.0);
	TestTrue(TEXT("The pad's directions run back"), ViewLeft(Game) < Stopped);
	Game.Unplug(0);
	Game.Pass(0.5);
	const int32 Paused = ViewLeft(Game);
	Game.Pass(1.0);
	TestEqual(TEXT("The game waits for a controller that is pulled out"), ViewLeft(Game), Paused);
	// Any button ends the pause; it is the way to go then.
	Tap(Game, EKeys::Gamepad_FaceButton_Bottom, 0.5);
	Game.Press(EKeys::Gamepad_DPad_Right);
	for (int32 Tries = 0; Tries < 10 && ViewLeft(Game) <= Paused; ++Tries)
	{
		Game.Pass(0.5);
	}
	TestTrue(TEXT("and goes on once it is back"), ViewLeft(Game) > Paused);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEpisodeEditorTest, "Carrotus.Shell.TheEditorTriesALevelAndComesBack",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEpisodeEditorTest::RunTest(const FString&)
{
	// Two pixels of the display for each of the editor's.
	const FIntPoint Size(1920, 1080);
	FPlayedGame Game(Size);
	if (!Game.BeginLevel(TEXT("editor")))
	{
		AddWarning(FString::Printf(TEXT("Nothing was played: %s"), *Game.Run().Problem()));
		return true;
	}
	using EPointer = Carrotus::IGameShell::EPointer;
	const auto Click = [&Game](int32 X, int32 Y)
	{
		Game.Run().PointAt(Carrotus::FPointerPlace{X, Y});
		Game.Pass(0.1);
		Tap(Game, EKeys::LeftMouseButton, 0.3);
	};
	// It learns from the first picture how large the window is.
	Game.Pass(0.3, true);
	TestTrue(TEXT("The editor is worked with by the mouse"), Game.Run().Playing()->Pointer() == EPointer::Mouse);
	TestTrue(TEXT("and seen"), Lit(Game.Draw(), Size.X, 0, Size.X) > 1000000);
	const uint32 Shelf = Game.Run().Playing()->SheetNumber();
	Click(250, 360);
	TestTrue(TEXT("The first game's first episode opens"), Game.Run().Playing()->SheetNumber() != Shelf);
	Click(560, 90);
	TestTrue(TEXT("and its first level"), Lit(Game.Draw(), Size.X, 0, Size.X) > 1000000);
	Tap(Game, EKeys::F5, 1.0);
	TestTrue(TEXT("which is played"), Game.Run().Playing()->IsPlaying() && Game.Run().Playing()->Pointer() == EPointer::None);
	TestTrue(TEXT("and seen as the game shows it"), Lit(Game.Draw(), Size.X, 0, Size.X) > 1000000);
	Tap(Game, EKeys::F5, 0.5);
	TestTrue(TEXT("The editor is back"), Game.Run().Playing()->Pointer() == EPointer::Mouse);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGamePartyTest, "Carrotus.Shell.TwoControllersEachMoveTheirOwnPlayer",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGamePartyTest::RunTest(const FString&)
{
	// So narrow that a view is no wider than the original's.
	FPlayedGame Game(FIntPoint(640, 800));
	Game.Connect(2);
	if (!Game.BeginLevel(TEXT("0,0,1,0,0")))
	{
		AddWarning(FString::Printf(TEXT("Nothing was played: %s"), *Game.Run().Problem()));
		return true;
	}
	Game.Draw();
	Game.Pass(4.0);
	Game.Run().GetGameInstance()->GetSubsystem<UGameControllersSubsystem>()->Shake({});
	const auto UserOf = [](int32 Device) { return IPlatformInputDeviceMapper::Get().GetUserForInputDevice(FInputDeviceId::CreateFromInternalId(Device)); };
	TestTrue(TEXT("Only one of two controllers shakes when it is to"), UserOf(1).IsValid() && UserOf(2).IsValid() && UserOf(1) != UserOf(2));
	for (const TCHAR* const System : {TEXT("Windows"), TEXT("Linux"), TEXT("Android")})
	{
		int32 Policy = 0;
		GConfig->GetInt(*FString::Printf(TEXT("InputPlatformSettings_%s InputPlatformSettings"), System), TEXT("input.DeviceMappingPolicy"), Policy, GInputIni);
		TestEqual(FString::Printf(TEXT("Whose controllers are at first on %s"), System), Policy, static_cast<int32>(EInputDeviceMappingPolicy::MapAllDevicesToPrimaryUser));
	}
	const auto SecondLeft = [&Game]
	{
		const std::vector<Carrotus::FFrameLayer>& Layers = Game.Run().Playing()->Latest().Layers;
		return Layers[(Layers.size() - 1) / 2].X;
	};
	const auto RunsRight = [&Game](int32 Controller, const auto& Left)
	{
		Game.Press(EKeys::Gamepad_DPad_Right, Controller);
		for (int32 Tries = 0; Tries < 20 && Left() < 100; ++Tries)
		{
			Game.Pass(0.5);
		}
		Game.Release(EKeys::Gamepad_DPad_Right, Controller);
		return Left() >= 100;
	};
	TestTrue(TEXT("The second one's moves the second player"), RunsRight(1, SecondLeft));
	TestTrue(TEXT("and no other"), ViewLeft(Game) < 100);
	TestTrue(TEXT("The first one's moves the first"), RunsRight(0, [&Game] { return ViewLeft(Game); }));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameMenusTest, "Carrotus.Shell.TheMenusLeadIntoALevelAndTheirSoundIsHeard",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGameMenusTest::RunTest(const FString&)
{
	return CheckMenus(*this, Carrotus::EEdition::Jazz1);
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSecondGameMenusTest, "Carrotus.Shell.TheSecondGamesMenusLeadIntoALevelAndTheirSoundIsHeard",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSecondGameMenusTest::RunTest(const FString&)
{
	return CheckMenus(*this, Carrotus::EEdition::Jazz2);
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FChristmasMenusTest, "Carrotus.Shell.TheChristmasEditionsMenusLeadIntoALevelAndTheirSoundIsHeard",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FChristmasMenusTest::RunTest(const FString&)
{
	return CheckMenus(*this, Carrotus::EEdition::ChristmasChronicles);
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FVisitTest, "Carrotus.Shell.TheSecondGamesMenusLeadIntoTheFirstGameAndBack",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FVisitTest::RunTest(const FString&)
{
	constexpr double PageTurn = 1.5;
	constexpr int32 MostSeconds = 40;
	FPlayedGame Game(FIntPoint(2560, 1080));
	if (!Game.Begin(Carrotus::EEdition::Jazz1) || !Game.Begin(Carrotus::EEdition::Jazz2))
	{
		AddWarning(FString::Printf(TEXT("Nothing was visited: %s"), *Game.Run().Problem()));
		return true;
	}
	// The window is drawn here and never again until the level: what comes after must know its size from this.
	Game.Draw();
	Game.Pass(3.0);
	Tap(Game, EKeys::Escape, 0.1);
	Tap(Game, EKeys::Escape, 2.0);
	// The title, the main page, a new game for one player, and there the last line of the episodes, which leads to the other games'.
	Tap(Game, EKeys::Enter, PageTurn);
	Tap(Game, EKeys::Enter, PageTurn);
	Tap(Game, EKeys::Enter, PageTurn);
	Tap(Game, EKeys::Up, PageTurn);
	Tap(Game, EKeys::Enter, PageTurn);
	TestFalse(TEXT("The menus are the second game's"), RunsFirstGame(Game));
	// The first of them, who plays, and how hard.
	Tap(Game, EKeys::Enter, PageTurn);
	Tap(Game, EKeys::Enter, PageTurn);
	Tap(Game, EKeys::Enter, PageTurn);
	for (int32 Seconds = 0; Seconds < MostSeconds && !(RunsFirstGame(Game) && Game.Run().Playing()->IsPlaying()); ++Seconds)
	{
		Game.Pass(1.0);
	}
	if (!TestTrue(TEXT("They lead into a level of the first"), RunsFirstGame(Game) && Game.Run().Playing()->IsPlaying()))
	{
		return false;
	}
	Game.Pass(3.0);
	TestTrue(TEXT("It is seen"), Lit(Game.Draw(), 2560, 0, 2560) > 1000000);
	TestTrue(TEXT("and heard"), Loudest(Game) > 1000);

	// The last line of the menu in play leaves the level.
	Tap(Game, EKeys::Escape, 1.0);
	Tap(Game, EKeys::Up, 0.5);
	Tap(Game, EKeys::Enter, 0.5);
	for (int32 Seconds = 0; Seconds < MostSeconds && RunsFirstGame(Game); ++Seconds)
	{
		Game.Pass(1.0);
	}
	TestTrue(TEXT("The second game comes back"), Game.Run().IsRunning() && !RunsFirstGame(Game));
	Game.Pass(3.0);
	TestTrue(TEXT("Its menus are seen"), Lit(Game.Draw(), 2560, 0, 2560) > 100000);
	TestTrue(TEXT("and heard, too"), Loudest(Game) > 1000);
	return true;
}

#endif
