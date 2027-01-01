#include "Jazz1/Formats/SavedGame.h"
#include "Jazz1/Picture/PictureContext.h"
#include "Support/FirstShell.h"

#include <catch_amalgamated.hpp>

#include <algorithm>
#include <memory>
#include <set>
#include <vector>

using namespace Carrotus;
using namespace Carrotus::Jazz1;
using namespace Carrotus::Tests::FirstShell;

namespace
{
	/** Long enough for what somebody was doing to end when they let go of all keys. */
	constexpr int32 ComesToRest = 150;

	void WaitForPlay(Tests::FShellRun& Run)
	{
		REQUIRE(WaitFor(Run, [&] { return Run.Game->IsPlaying(); }));
		Run.Step(ComesToRest);
	}

	/** Saves in one of the places from the first on, which has to be empty. */
	FSavedGame Save(Tests::FShellRun& Run, const Tests::FMadeUpHost& Host, int32 Slot)
	{
		Run.Tap("F6", WindowOpens);
		Run.GoToSlot(Slot);
		Run.Tap("Enter");
		Run.Type("Game");
		Run.Step(20);
		Run.Tap("Enter", 60);
		REQUIRE(Host.Files.contains(SaveFile(Slot)));
		const TResult<FSavedGame> Saved = ReadSavedGame(Host.Files.at(SaveFile(Slot)));
		REQUIRE(Saved);
		REQUIRE(Saved->Moment != nullptr);
		REQUIRE(Saved->Moment->Play != nullptr);
		return Saved.Value();
	}

	/** The uppermost place. */
	void LoadInPlay(Tests::FShellRun& Run)
	{
		const uint32 Sheet = Run.Game->SheetNumber();
		Run.Tap("F5", WindowOpens);
		Run.GoToSlot(0);
		Run.Tap("Enter");
		REQUIRE(WaitFor(Run, [&] { return Run.Game->IsPlaying() && Run.Game->SheetNumber() > Sheet; }));
		Run.Step(ComesToRest);
	}

	void LoadFromMenu(Tests::FShellRun& Run)
	{
		Run.Tap("Down", 20);
		Run.Tap("Enter", 60);
		Run.GoToSlot(0, 20);
		Run.Tap("Enter");
		WaitForPlay(Run);
	}

	/** Everything a player would miss. */
	void CheckIsAsIn(const FSavedGame& Now, const FSavedGame& Saved)
	{
		const FPlayState& Play = *Now.Moment->Play;
		const FPlayState& Kept = *Saved.Moment->Play;
		CHECK(Now.World == Saved.World);
		CHECK(Now.Level == Saved.Level);
		CHECK(Now.Worlds == Saved.Worlds);
		CHECK(Now.Party == Saved.Party);
		REQUIRE(Play.PlayerCount == Kept.PlayerCount);
		for (int32 Index = 0; Index < Kept.PlayerCount; ++Index)
		{
			CAPTURE(Index);
			const FPlayer& Player = Play.Of(Index).Player;
			const FPlayer& Before = Kept.Of(Index).Player;
			CHECK(Player.X == Before.X);
			CHECK(Player.Y == Before.Y);
			CHECK(Player.Score == Before.Score);
			CHECK(Player.Lives == Before.Lives);
			CHECK(Player.Health == Before.Health);
			CHECK(Player.Ammo == Before.Ammo);
			CHECK(Player.Weapon == Before.Weapon);
			CHECK(Player.Items == Before.Items);
			CHECK(Player.ShieldHits == Before.ShieldHits);
		}
		CHECK(Play.Grid == Kept.Grid);
		// The clock has gone on while they came to rest.
		CHECK(Play.SecondsLeft <= Kept.SecondsLeft);
		CHECK(Play.SecondsLeft >= Kept.SecondsLeft - 4);
	}

	/** Goes some way, with weapons, a life and a shield more than a new player, and stands. */
	void GetSomewhere(Tests::FShellRun& Run, const FGameFolder& Folder)
	{
		TypeCheat(Run, Folder, ECheat::Weapons);
		// The small shield, and then the great one.
		TypeCheat(Run, Folder, ECheat::Shield);
		TypeCheat(Run, Folder, ECheat::Shield);
		TypeCheat(Run, Folder, ECheat::Points);
		Run.Play("5:+Right 60:-Right 70:SpaceBar", 80);
		Run.Tap("RightControl");
		Run.Step(ComesToRest);
	}

	/** So many colours are where the page of saved games shows a picture. */
	std::size_t ColoursAt(Tests::FShellRun& Run, const FBox& Of320)
	{
		const FColourRaster Seen = Run.OnDisplay();
		const int32 Scale = std::max(Seen.Height / 240, 1);
		const int32 Left = (Seen.Width - 320 * Scale) / 2;
		std::set<FColour> Colours;
		for (int32 Y = Of320.Y * Seen.Height / 200; Y < (Of320.Y + Of320.Height) * Seen.Height / 200; ++Y)
		{
			for (int32 X = Left + Of320.X * Scale; X < Left + (Of320.X + Of320.Width) * Scale; ++X)
			{
				Colours.insert(Seen.Pixels[static_cast<std::size_t>(Y * Seen.Width + X)]);
			}
		}
		return Colours.size();
	}
}

TEST_CASE("A loaded game goes on where it was saved, with all the player had", "[Jazz1][Shell]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	Tests::FMadeUpHost Host;
	Tests::FShellRun Run = Open(EEdition::Jazz1, Host, FStartAt{0, 0, EDifficulty::Easy});
	WaitForPlay(Run);
	const int16 StartX = Save(Run, Host, 1).Moment->Play->Player.X;
	GetSomewhere(Run, Folder);
	const FSavedGame Saved = Save(Run, Host, 0);
	const FPlayer& Player = Saved.Moment->Play->Player;
	REQUIRE(Player.X != StartX);
	REQUIRE(Player.Score > 0);
	REQUIRE(Player.Ammo[1] > 0);
	REQUIRE(Player.ShieldHits > 0);
	REQUIRE(Saved.Moment->Picture != nullptr);

	Run.Play("5:+Left 200:-Left", 210);
	LoadInPlay(Run);
	Host.Files.erase(SaveFile(2));
	CheckIsAsIn(Save(Run, Host, 2), Saved);

	Tests::FShellRun Later = Open(EEdition::Jazz1, Host);
	GoToMenu(Later);
	LoadFromMenu(Later);
	Host.Files.erase(SaveFile(2));
	CheckIsAsIn(Save(Later, Host, 2), Saved);
	CHECK_FALSE(Later.Game->Failure());

	// The original's way is there for who wants it, also with a game that has more.
	Host.Chosen.Rules.bWholeSaves = false;
	LoadInPlay(Later);
	Host.Files.erase(SaveFile(2));
	const FPlayer Anew = Save(Later, Host, 2).Moment->Play->Player;
	CHECK(Anew.X == StartX);
	CHECK(Anew.Score == 0);
	CHECK(Anew.Lives == 3);
	CHECK(Anew.Ammo[1] == 0);
	CHECK(Anew.ShieldHits == 0);
}

TEST_CASE("Where a saved moment does not fit any more the level begins anew, with what the player had", "[Jazz1][Shell]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	Tests::FMadeUpHost Host;
	Tests::FShellRun Run = Open(EEdition::Jazz1, Host, FStartAt{0, 0, EDifficulty::Easy});
	WaitForPlay(Run);
	const int16 StartX = Save(Run, Host, 1).Moment->Play->Player.X;
	GetSomewhere(Run, Folder);
	FSavedGame Saved = Save(Run, Host, 0);
	auto Moment = std::make_shared<FSavedMoment>(*Saved.Moment);
	Moment->Play = nullptr;
	Saved.Moment = Moment;
	Host.Files[SaveFile(0)] = WriteSavedGame(Saved, 3);
	LoadInPlay(Run);
	const FPlayer Now = Save(Run, Host, 2).Moment->Play->Player;
	CHECK(Now.X == StartX);
	CHECK(Now.Score == Moment->Belongings[0].Score);
	CHECK(Now.Lives == Moment->Belongings[0].Lives);
	CHECK(Now.Ammo == Moment->Belongings[0].Ammo);
	CHECK(Now.Weapon == Moment->Belongings[0].Weapon);
	CHECK(Now.ShieldHits == Moment->Belongings[0].ShieldHits);
}

TEST_CASE("An episode's last level can be tried again from where it was saved", "[Jazz1][Shell]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	Tests::FMadeUpHost Host;
	Tests::FShellRun Run = Open(EEdition::Jazz1, Host, FStartAt{18, 0, EDifficulty::Easy});
	WaitForPlay(Run);
	Run.Play("5:+Right 60:-Right", 70);
	Run.Step(ComesToRest);
	const FSavedGame Saved = Save(Run, Host, 0);
	LoadInPlay(Run);
	CheckIsAsIn(Save(Run, Host, 1), Saved);
}

TEST_CASE("Each of several players goes on where they were, and so does a guest", "[Jazz1][Jazz2][Shell][Party]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	CARROTUS_REQUIRE_EDITION(SecondFolder, EEdition::Jazz2);
	const int32 Players = GENERATE(1, 2);
	CAPTURE(Players);
	Tests::FMadeUpHost Host;
	Host.Lent = {*Tests::PlayerGames().Find(EEdition::Jazz1), *Tests::PlayerGames().Find(EEdition::Jazz2)};
	FStartAt Start{0, 1, EDifficulty::Easy, EHero::Lori};
	Start.Party.Count = Players;
	Start.Party.Heroes[1] = EHero::Spaz;
	Tests::FShellRun Run = Open(EEdition::Jazz1, Host, Start);
	WaitForPlay(Run);
	GetSomewhere(Run, Folder);
	const FSavedGame Saved = Save(Run, Host, 0);
	if (Players == 2)
	{
		REQUIRE(Saved.Moment->Play->Of(0).Player.X != Saved.Moment->Play->Of(1).Player.X);
	}
	// Alone and as somebody else at first.
	Tests::FShellRun Later = Open(EEdition::Jazz1, Host, FStartAt{0, 0});
	WaitForPlay(Later);
	LoadInPlay(Later);
	CheckIsAsIn(Save(Later, Host, 1), Saved);
	CHECK_FALSE(Later.Game->Failure());
}

TEST_CASE("The windows of saved games show what was seen", "[Jazz1][Shell]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	/** As much of the picture's place as is inside of the original's window too. */
	constexpr FBox InPlay{0xe0, 0x4a, 0x38, FSavedMoment::PictureHeight};
	constexpr std::size_t Many = 24;
	const bool bWhole = GENERATE(true, false);
	CAPTURE(bWhole);
	Tests::FMadeUpHost Host;
	Host.Chosen.Rules.bWholeSaves = bWhole;
	Tests::FShellRun Run = Open(EEdition::Jazz1, Host, FStartAt{0, 1});
	Run.Game->SetArea({1920, 1200});
	WaitForPlay(Run);
	Save(Run, Host, 0);
	Run.Tap("F5", WindowOpens);
	const std::size_t Shown = ColoursAt(Run, InPlay);
	CHECK((Shown > Many) == bWhole);
	// An empty place has none.
	Run.Tap("Down");
	CHECK(ColoursAt(Run, InPlay) < Many);
}

TEST_CASE("The picture of a saved game does not show the arrow to what is left", "[Jazz1][Shell][Saves]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	std::vector<std::shared_ptr<const FColouredPicture>> Pictures;
	for (const bool bIsShown : {false, true})
	{
		Tests::FMadeUpHost Host;
		Host.Chosen.Rules.bShowsItems = bIsShown;
		Tests::FShellRun Run = Open(EEdition::Jazz1, Host, FStartAt{0, 0});
		WaitForPlay(Run);
		CHECK(std::ranges::any_of(Run.Game->Latest().Items, [](const FFrameItem& Item) { return Item.Ink.Colours == ColoursOfGuide; }) == bIsShown);
		Pictures.push_back(Save(Run, Host, 0).Moment->Picture);
		REQUIRE(Pictures.back());
	}
	CHECK((Pictures[0]->Pixels == Pictures[1]->Pixels));
	CHECK((Pictures[0]->Colours == Pictures[1]->Colours));
}
