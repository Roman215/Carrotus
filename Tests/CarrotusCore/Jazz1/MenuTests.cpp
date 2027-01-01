#include "Jazz1/Formats/SavedGame.h"
#include "Jazz1/Menus/GameChoice.h"
#include "Jazz1/Menus/PlanetScreen.h"
#include "Support/Jazz1Menus.h"
#include "Support/PlayerGames.h"

#include <algorithm>
#include <array>
#include <numeric>
#include <string>

using namespace Carrotus;
using namespace Carrotus::Jazz1;

namespace
{
	FMenuArt ArtFrom(const FGameFolder& Folder, std::string_view Program)
	{
		TResult<FMenuArt> Art = LoadMenuArt(Folder, Folder.Read(Program).Value());
		REQUIRE(Art);
		return std::move(Art.Value());
	}

	void CheckArt(const FMenuArt& Art)
	{
		const FMenuWords& Words = Art.Words;
		CHECK(Words.MusicFile.ends_with(".PSM"));
		for (const std::string* Word : {&Words.Yes, &Words.No, &Words.ErrorTitle, &Words.WriteProtected, &Words.ScoresNotWritten,
				 &Words.ScoresTitle, &Words.Cheated, &Words.LoadTitle, &Words.EmptySlot, &Words.BackToMenu, &Words.DifficultyTitle,
				 &Words.EpisodesTitle, &Words.NotAvailableTitle, &Words.Loading, &Words.BossPlanet, &Words.BossLevel, &Words.Level,
				 &Words.SecretLevel, &Words.BonusLevel, &Words.SkippingLevel, &Words.CollectAllGems, &Words.Approaching,
				 &Words.PlaySaveTitle, &Words.PlayLoadTitle, &Words.BackToGame})
		{
			CHECK(Word->size() >= 2);
			CHECK(std::ranges::all_of(*Word, [](char Letter) { return Letter >= ' ' && Letter <= 'z'; }));
		}
		CHECK(std::ranges::none_of(Words.FirstNames, &std::string::empty));
		CHECK(std::ranges::none_of(Words.Difficulties, &std::string::empty));
		CHECK(std::ranges::none_of(Words.Numbers, &std::string::empty));
	}

	/** Every planet has a name that fits its line, and says it while its levels are loaded. */
	int32 CountPlanets(const FGameFolder& Folder, const FMenuWords& Words)
	{
		int32 Count = 0;
		for (int32 World = 0; World < 100; ++World)
		{
			if (!Folder.Has(PlanetFile(World)))
			{
				continue;
			}
			CAPTURE(World);
			const TResult<FPlanet> Planet = ReadPlanet(Folder.Read(PlanetFile(World)).Value());
			REQUIRE(Planet);
			CHECK_FALSE(Planet->Name.empty());
			CHECK(Planet->Pixels.size() == std::size_t{FPlanet::Width} * FPlanet::Height);
			CHECK(LoadingText(Words, Planet->Name, {FComingLevel::EKind::Next, World, 0, 0}).starts_with(Words.Loading));
			++Count;
		}
		return Count;
	}

	/** Shows a case on a screen with a margin and checks that its middle is the same as without one. */
	void CheckMiddle(const FGameFolder& Folder, const FMenuArt& Art, const Tests::FMenuCase& Case)
	{
		constexpr int32 Margin = 54;
		constexpr int32 Width = FMenuPage::Width + 2 * Margin;
		Tests::FMenuCaseRun Narrow(Folder, Art, Case);
		Tests::FMenuCaseRun Wide(Folder, Art, Case, Margin);
		bool bIsMarginDrawn = false;
		for (bool bGoesOn = true; bGoesOn;)
		{
			bGoesOn = Narrow.Step();
			REQUIRE(Wide.Step() == bGoesOn);
			REQUIRE(Wide.Pixels().size() == static_cast<std::size_t>(Width * FMenuPage::Height));
			for (int32 Y = 0; Y < FMenuPage::Height; ++Y)
			{
				const std::span<const uint8> Row = Wide.Pixels().subspan(static_cast<std::size_t>(Y * Width), Width);
				const std::span<const uint8> Same = Narrow.Pixels().subspan(static_cast<std::size_t>(Y * FMenuPage::Width), FMenuPage::Width);
				REQUIRE(std::ranges::equal(Row.subspan(Margin, FMenuPage::Width), Same));
				bIsMarginDrawn = bIsMarginDrawn || Row.front() != 0 || Row.back() != 0;
			}
			REQUIRE(Wide.Colours() == Narrow.Colours());
		}
		CHECK(bIsMarginDrawn);
	}
}

TEST_CASE("What the menus are made of can be read", "[Jazz1]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	const FMenuArt Art = ArtFrom(Folder, "FILE0001.EXE");
	CheckArt(Art);
	CHECK(std::ranges::count_if(Art.Episodes, &FEpisode::bIsThere) == 11);
	CHECK(CountPlanets(Folder, Art.Words) == 39);

	const FMenuWords& Words = Art.Words;
	using EKind = FComingLevel::EKind;
	CHECK(LoadingText(Words, "NAME", {EKind::Next, 3, 1, 0}) == Words.Loading + "name" + Words.Level + Words.Numbers[1]);
	CHECK(LoadingText(Words, "NAME", {EKind::Next, 3, 7, 0}) == Words.Loading + "name" + Words.Level);
	CHECK(LoadingText(Words, Words.BossPlanet + "ROID", {EKind::Next, 2, 0, 0}) == Words.Loading + Words.BossLevel);
	CHECK(LoadingText(Words, "NAME", {EKind::Next, 50, 0, 0}) == Words.Loading + "name" + Words.LevelOne);
	CHECK(LoadingText(Words, "NAME", {EKind::Next, 50, 1, 0}) == Words.SecretLevel);
	CHECK(LoadingText(Words, "", {EKind::Bonus, 0, 0, 32}) == Words.Loading + Words.BonusLevel + Words.Numbers[2]);
	CHECK(LoadingText(Words, "", {EKind::AfterSkipped, 0, 0, 0}) == Words.SkippingLevel);
}

TEST_CASE("What the menus of Holiday Hare 95 are made of can be read", "[Jazz1]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::HolidayHare95);
	const FMenuArt Art = ArtFrom(Folder, "JAZZ.EXE");
	CheckArt(Art);
	CHECK(std::ranges::count_if(Art.Episodes, &FEpisode::bIsThere) == 1);
	CHECK(CountPlanets(Folder, Art.Words) == 2);
	CHECK(LoadingText(Art.Words, "NAME", {FComingLevel::EKind::Next, 50, 1, 0})
		== Art.Words.Loading + "name" + Art.Words.Level + Art.Words.Numbers[1]);

	// Its only episode is the one the menu begins with.
	const Tests::FMenuCase Case{"shell", 0, 0, 1, false, 0, "5:enter 80:enter 200:enter", 400, {}};
	Tests::FMenuCaseRun Run(Folder, Art, Case);
	while (Run.Step())
	{
	}
	CHECK(Run.Outcome() == std::vector<int32>{0, static_cast<int32>(EDifficulty::Medium), 9, 50, 27});
}

TEST_CASE("A program without the menus' words is refused", "[Jazz1]")
{
	CHECK_FALSE(ReadMenuWords({}));
	CHECK_FALSE(ReadMenuWords(std::vector<uint8>(200000, 0)));
	CHECK_FALSE(ReadMenuPictures(std::vector<uint8>(1000, 0)));
	CHECK_FALSE(ReadPlanet(std::vector<uint8>(20, 1)));
}

TEST_CASE("High scores are written and read again", "[Jazz1]")
{
	std::array<std::string, FHighScores::Count> Names;
	Names.fill("SEVENLE");
	FHighScores Scores = FirstHighScores(Names);
	CHECK(std::ranges::all_of(Scores.Best, [](const FHighScore& Score) { return Score.Score == FHighScores::FirstScore; }));
	Scores.Best[3] = {"", -1};
	Scores.Best[9] = {"TOO LONG", 2000000000};
	const std::vector<uint8> Bytes = WriteHighScores(Scores);
	CHECK(Bytes.size() == 120);
	const TResult<FHighScores> Read = ReadHighScores(Bytes);
	REQUIRE(Read);
	CHECK(Read->Best[0].Name == "SEVENLE");
	CHECK(Read->Best[3].Name.empty());
	CHECK(Read->Best[3].Score == -1);
	CHECK(Read->Best[9].Name == "TOO LON");
	CHECK(Read->Best[9].Score == 2000000000);
	CHECK_FALSE(ReadHighScores(std::span(Bytes).first(119)));
}

TEST_CASE("A saved game keeps a short name, and a damaged one is refused", "[Jazz1]")
{
	const FSavedGame Game{"A B", 2, 1, EDifficulty::Hard, 0, 3, 1, true, 10, 20};
	const std::vector<uint8> Bytes = WriteSavedGame(Game, 99);
	CHECK(ReadSavedName(Bytes).Value().Text == "A B");
	CHECK_FALSE(ReadSavedName(Bytes).Value().bIsMadeUp);
	CHECK(ReadSavedName(WriteSavedGame({}, 99)).Value().Text.empty());
	CHECK_FALSE(ReadSavedGame({}));
	CHECK_FALSE(ReadSavedGame(std::span(Bytes).first(FSavedGame::MostLetters + 9)));

	std::vector<uint8> Damaged = Bytes;
	Damaged[1] = 'b';
	CHECK_FALSE(ReadSavedName(Damaged));
	Damaged = Bytes;
	Damaged[FSavedGame::MostLetters] = 0;
	CHECK_FALSE(ReadSavedName(Damaged));
}

TEST_CASE("A key waits until a menu takes it or it is let go", "[Jazz1]")
{
	FMenuKeys Keys;
	Keys.Step({MenuKey::Up | MenuKey::Enter, MenuKey::Up | MenuKey::Enter, "ab"});
	CHECK(Keys.HasBeenTouched());
	CHECK(Keys.Take(MenuKey::Up));
	CHECK_FALSE(Keys.Take(MenuKey::Up));
	Keys.Step({0, MenuKey::Enter, {}});
	CHECK(Keys.IsWaiting(MenuKey::Enter));
	Keys.Step({0, 0, {}});
	CHECK_FALSE(Keys.IsAnyWaiting());
	// One that goes down and up between two steps is there for one of them.
	Keys.Step({MenuKey::Down, 0, {}});
	CHECK(Keys.Take(MenuKey::Down));

	CHECK(Keys.TakeLetter() == 'a');
	Keys.Step({0, 0, "0123456789ABCDEFGH"});
	std::string Typed;
	for (char Letter = Keys.TakeLetter(); Letter != 0; Letter = Keys.TakeLetter())
	{
		Typed += Letter;
	}
	CHECK(Typed == "b0123456789ABCD");
	Keys.Step({MenuKey::Down, MenuKey::Down, "x"});
	Keys.Forget();
	CHECK_FALSE(Keys.IsAnyWaiting());
	CHECK(Keys.TakeLetter() == 0);
}

TEST_CASE("The menus wear their Christmas dress from November to the middle of January", "[Jazz1]")
{
	CHECK(IsChristmas(11, 1));
	CHECK(IsChristmas(12, 24));
	CHECK(IsChristmas(1, 14));
	CHECK_FALSE(IsChristmas(1, 15));
	CHECK_FALSE(IsChristmas(10, 31));
}

TEST_CASE("A wider screen shows more of what is behind the menus and leaves the rest where it was", "[Jazz1]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	const FMenuArt Art = ArtFrom(Folder, "FILE0001.EXE");
	CheckMiddle(Folder, Art, {"shell", 0, 0, 3, false, 0, "10:enter 90:enter 200:right 300:escape 420:escape", 600, {}});
	CheckMiddle(Folder, Art, {"question", 0, 0, 3, false, 0, "20:right", 40, {}});
}

TEST_CASE("It snows as thickly beside the original's screen as on it", "[Jazz1]")
{
	constexpr int32 Margin = 320;
	constexpr int32 Bands = 12;
	FMenuPage Shown(Margin);
	FMenuPage Work(Margin);
	FMenuSnow Snow;
	FDice Dice(1);
	Snow.Begin(Dice);
	std::array<int32, Bands> Flakes{};
	const auto Count = [&Shown](int32 First, int32 Last)
	{
		int32 Found = 0;
		for (int32 X = First; X <= Last; ++X)
		{
			for (int32 Y = 0; Y < FMenuPage::Height - 1; ++Y)
			{
				Found += Shown.At(X, Y) == FMenuSnow::Number ? 1 : 0;
			}
		}
		return Found;
	};
	constexpr int32 Steps = 300;
	for (int32 Step = 0; Step < Steps; ++Step)
	{
		Snow.Step({Shown, Work, nullptr, nullptr}, Dice);
		for (int32 Band = 0; Band < Bands; ++Band)
		{
			const int32 Width = Shown.FullWidth() / Bands;
			Flakes[static_cast<std::size_t>(Band)] += Count(Band * Width - Margin, (Band + 1) * Width - Margin - 1);
		}
	}
	const int32 Mean = std::accumulate(Flakes.begin(), Flakes.end(), 0) / Bands;
	for (const int32 InBand : Flakes)
	{
		CHECK(InBand > Mean * 3 / 4);
		CHECK(InBand < Mean * 5 / 4);
	}

	// A narrower window takes the snow away that has nowhere to fall any more.
	Shown.SetMargin(0);
	Work.SetMargin(0);
	Snow.Step({Shown, Work, nullptr, nullptr}, Dice);
	CHECK(Count(0, FMenuPage::Width - 1) <= 512);
}

TEST_CASE("A window over the game covers what it draws on, and nothing once it is closed", "[Jazz1]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	const FMenuArt Art = ArtFrom(Folder, "FILE0001.EXE");
	const Tests::FMenuCase Case{"load in play", 0, 0, 1, false, 0, "40:escape", 100, {}};
	Tests::FMenuCaseRun Run(Folder, Art, Case);
	const FMenuBox& Covered = Run.PlayWindow().Covered;
	int32 Widest = 0;
	for (bool bGoesOn = true; bGoesOn;)
	{
		bGoesOn = Run.Step();
		Widest = std::max(Widest, Covered.Right - Covered.Left + 1);
		for (int32 Place = 0; Place < FMenuPage::Width * FMenuPage::Height; ++Place)
		{
			const int32 X = Place % FMenuPage::Width;
			const int32 Y = Place / FMenuPage::Width;
			const bool bIsCovered = X >= Covered.Left && X <= Covered.Right && Y >= Covered.Top && Y <= Covered.Bottom;
			REQUIRE((bIsCovered || Run.PlayWindow().Page.At(X, Y) == 0));
		}
	}
	CHECK(Widest == 241);
	CHECK(Covered.Right < Covered.Left);
	CHECK(Run.Outcome() == std::vector<int32>{-1});
}

TEST_CASE("Every line of the pause menu has its room, the port's own too", "[Jazz1]")
{
	constexpr int32 FirstLine = 0x2d;
	constexpr int32 LineHeight = 12;
	constexpr int32 LetterHeight = 10;
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	const FMenuArt Art = ArtFrom(Folder, "FILE0001.EXE");
	const bool bLonger = GENERATE(false, true);
	const Tests::FMenuCase Case{bLonger ? "longer pause in play" : "pause in play", 0, 0, 1, false, 0, "", 60, {}};
	Tests::FMenuCaseRun Run(Folder, Art, Case);
	while (Run.Step())
	{
	}
	const FPlayWindow& Window = Run.PlayWindow();
	const uint8 Inside = Window.Page.At(0x1c, FirstLine);
	const auto CountInk = [&](int32 First, int32 Last)
	{
		int32 Found = 0;
		for (int32 Y = First; Y <= Last; ++Y)
		{
			for (int32 X = 0x1c; X < 0x9a; ++X)
			{
				Found += Window.Page.At(X, Y) != Inside ? 1 : 0;
			}
		}
		return Found;
	};
	for (int32 Line = 0; Line < (bLonger ? 9 : 8); ++Line)
	{
		CAPTURE(Line);
		const int32 Top = FirstLine + Line * LineHeight;
		CHECK(CountInk(Top, Top + LetterHeight - 1) > 50);
		CHECK(CountInk(Top + LetterHeight, Top + LineHeight - 1) == 0);
	}
}

TEST_CASE("The way to another planet leads through stars as wide as the screen", "[Jazz1]")
{
	constexpr int32 Margin = 54;
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	const FMenuArt Art = ArtFrom(Folder, "FILE0001.EXE");
	const Tests::FMenuCase Case{"approach", 1, 0, 1, false, 0, "", 300, {}};
	Tests::FMenuCaseRun Run(Folder, Art, Case, Margin);
	while (Run.Step())
	{
	}
	const std::span<const uint8> Pixels = Run.Pixels();
	int32 LitOnLeft = 0;
	int32 LitOnRight = 0;
	for (std::size_t Place = 0; Place < Pixels.size(); ++Place)
	{
		constexpr std::size_t Width = FMenuPage::Width + 2 * Margin;
		const std::size_t X = Place % Width;
		LitOnLeft += X < Margin && Pixels[Place] != 0xff ? 1 : 0;
		LitOnRight += X >= Width - Margin && Pixels[Place] != 0xff ? 1 : 0;
	}
	CHECK(LitOnLeft > 0);
	CHECK(LitOnRight > 0);
}
