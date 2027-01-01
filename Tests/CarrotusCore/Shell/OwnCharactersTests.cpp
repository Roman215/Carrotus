#include "Jazz2/Mods/Card.h"
#include "Jazz2/Mods/Look.h"
#include "Jazz2/Play/PlayWorld.h"
#include "Jazz2/Shell/SavedLevel.h"
#include "Support/Jazz2Shell.h"
#include "Support/OwnCharacter.h"
#include "Support/PlayerGames.h"
#include "Support/VisitRun.h"

#include <catch_amalgamated.hpp>

#include <algorithm>

using namespace Carrotus;
using namespace Carrotus::Jazz2;

namespace
{
	bool ShowsPink(const Tests::FShellRun& Run)
	{
		return std::ranges::any_of(Run.Game->Latest().Colours, [](const FColourSet& Set) { return std::ranges::find(Set, Tests::Pink) != Set.end(); });
	}

	/** Pink plays like Jazz and is seen in play, Plain is Lori but for the name. */
	void WriteBoth(const Tests::FScratchFolder& Files)
	{
		const Tests::FJazz2Game Game = Tests::OpenJazz2(EEdition::Jazz2);
		Tests::WriteCharacter(Files, "Pink", Mods::EPlaysLike::Jazz);
		Tests::WritePink(Files, Game, "Pink", AnimationSet::Jazz);
		Tests::WriteCharacter(Files, "Plain", Mods::EPlaysLike::Lori);
	}

	FSavedLevel SavedIn(const Tests::FMadeUpHost& Host)
	{
		const auto Found = Host.Files.find("SAVEGAME.000");
		REQUIRE(Found != Host.Files.end());
		const TResult<FSavedLevel> Saved = ReadSavedLevel(Found->second);
		REQUIRE(Saved);
		return Saved.Value();
	}

	void Load(Tests::FShellRun& Run)
	{
		Tests::EnterLevel(Run);
		Run.Step(50);
		Run.Tap("F5", 20);
		Run.Tap("Enter", 5);
		Tests::EnterLevel(Run);
		Run.Step(20);
	}
}

TEST_CASE("The menus show a character as its author painted it, or else as it is in play", "[Jazz2][Mods]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	const Tests::FJazz2Game Game = Tests::OpenJazz2(EEdition::Jazz2);
	const Tests::FScratchFolder Files("Cards");
	const auto [Base, Character] = GENERATE(std::pair{Mods::EPlaysLike::Jazz, Character::Jazz}, std::pair{Mods::EPlaysLike::Spaz, Character::Spaz}, std::pair{Mods::EPlaysLike::Lori, Character::Lori});
	CAPTURE(Character);
	const FMenuPictures Its = MenuPicturesOf(Character).value();
	const FAnimationSet& Menus = *Game.Animations.ReadSet(AnimationSet::MenuPictures).Value();
	const auto ReadOne = [&] {
		const Mods::FCast Cast = Mods::FCast::Find(Files.Path, {});
		REQUIRE(Cast.Count() == 1);
		return ReadCard(FSetsColours::Read(Game.Folder).Value(), Game.Animations, *Cast.Get(1)).Value();
	};
	const auto FootOf = [](const FPlainPicture& Picture) { return Picture.HotY + Picture.Height; };
	const auto IsOf = [](const FCard& Card, const FCard::FShown& Shown, const FPlainPicture& Picture, const FColour& Colour) {
		const FColourSet Colours = Card.ColoursOf(Shown);
		return std::ranges::all_of(Picture.Pixels, [&](uint8 Pixel) { return Pixel == 0 || Colours[Pixel] == Colour; });
	};

	Tests::WriteCharacter(Files, "Pink", Base);
	Tests::WritePink(Files, Game, "Pink", Character);
	const FCard Figure = ReadOne();
	CHECK(Figure.Character == Character);
	CHECK(Figure.Name == "Pink");
	CHECK(Figure.NamePictures.Pictures.empty());
	REQUIRE(Figure.Turning.Pictures.size() == 1);
	REQUIRE(Figure.Difficulties.Pictures.size() == FCard::DifficultyCount);
	CHECK(IsOf(Figure, Figure.Turning, Figure.Turning.Pictures.front(), Tests::Pink));
	int32 Before = 0;
	for (std::size_t Number = 0; Number < FCard::DifficultyCount; ++Number)
	{
		// It grows with the difficulty, and stands where the rabbit does.
		const FPlainPicture& Picture = Figure.Difficulties.Pictures[Number];
		const FSprite& Rabbit = Menus.Sprites[Menus.Animations[static_cast<std::size_t>(Its.Difficulties)].First + Number];
		CHECK(IsOf(Figure, Figure.Difficulties, Picture, Tests::Pink));
		CHECK(Picture.Height > Before);
		CHECK(FootOf(Picture) == Rabbit.Hot.Y + Rabbit.Height);
		Before = Picture.Height;
	}

	Tests::WritePink(Files, Game, "Pink", AnimationSet::MenuPictures, std::array{Its.Turning, Its.Name, Its.Difficulties});
	const FCard Painted = ReadOne();
	CHECK(Painted.Turning.Pictures.size() == Menus.Animations[static_cast<std::size_t>(Its.Turning)].Count);
	CHECK(Painted.NamePictures.Pictures.size() == Menus.Animations[static_cast<std::size_t>(Its.Name)].Count);
	for (const FCard::FShown* const Shown : {&Painted.Turning, &Painted.NamePictures, &Painted.Difficulties})
	{
		CHECK(Shown->bIsPainted);
		CHECK(std::ranges::all_of(Shown->Pictures, [&](const FPlainPicture& Picture) { return !Picture.Pixels.empty() && IsOf(Painted, *Shown, Picture, Tests::Pink); }));
	}
}

TEST_CASE("Who is made by the player is chosen in the second game's menus, and comes back with a saved game", "[Jazz1][Jazz2][Shell][Mods]")
{
	if (!Tests::HasAllGames())
	{
		SKIP("not all games were found");
	}
	const Tests::FScratchFolder Files("OwnInMenus");
	WriteBoth(Files);
	Tests::FMadeUpHost Host = Tests::HostOf(EEdition::Jazz2);
	Host.Player = Files.Path;
	Tests::FShellRun Run = Tests::OpenJazz2(Host, FStartAt{});
	Tests::GoToMainPage(Run);
	// A new game, alone, in the first episode.
	Run.Tap("Enter", 60);
	Run.Tap("Enter", 80);
	Run.Tap("Enter", 80);
	CHECK_FALSE(ShowsPink(Run));
	// Behind the rabbits of both games.
	Tests::Tap(Run, "Right", 4, 80);
	CHECK(ShowsPink(Run));
	Run.Tap("Enter", 80);
	CHECK(ShowsPink(Run));
	Run.Tap("Enter", 80);
	Tests::EnterLevel(Run);
	Run.Step(50);
	CHECK(ShowsPink(Run));
	Run.Tap("F6", 20);
	Run.Tap("Enter");
	Run.Tap("Enter", 20);
	const FSavedLevel Saved = SavedIn(Host);
	CHECK(Saved.Own == std::vector<std::string>{"Pink"});
	CHECK(Saved.Name.starts_with("Pink "));

	SECTION("With them")
	{
		Tests::FShellRun Later = Tests::OpenJazz2(Host, FStartAt{.Level = "castle1.j2l"});
		Tests::EnterLevel(Later);
		CHECK_FALSE(ShowsPink(Later));
		Load(Later);
		CHECK(ShowsPink(Later));
	}
	SECTION("Without them, as the rabbit they play like")
	{
		Host.Player.clear();
		Tests::FShellRun Later = Tests::OpenJazz2(Host, FStartAt{.Level = "castle1.j2l"});
		Load(Later);
		CHECK_FALSE(ShowsPink(Later));
		CHECK_FALSE(Later.Game->Failure());
		// Whoever saves again does not lose them.
		Later.Tap("F6", 20);
		Later.Tap("Enter");
		Later.Tap("Enter", 20);
		CHECK(SavedIn(Host).Own == std::vector<std::string>{"Pink"});
	}
}

TEST_CASE("Behind the rabbits one of several finds the player's own characters", "[Jazz1][Jazz2][Shell][Party][Mods]")
{
	if (!Tests::HasAllGames())
	{
		SKIP("not all games were found");
	}
	const Tests::FScratchFolder Files("OwnParty");
	WriteBoth(Files);
	constexpr uint32 Colours = 0x10203040;
	constexpr uint32 Swapped = 0x20104030;
	Tests::FMadeUpHost Host = Tests::HostOf(EEdition::Jazz2);
	Host.Player = Files.Path;
	Host.Chosen.SecondGame.PlayerCount = 2;
	FLocalPlayer& Player = Host.Chosen.SecondGame.Players[0];
	Player.Name = "One";
	Player.Colours = Colours;
	Host.Chosen.SecondGame.Players[1].Name = "Two";
	Tests::FShellRun Run = Tests::OpenJazz2(Host, FStartAt{});
	Tests::GoToMainPage(Run);
	Run.Tap("Enter", 60);
	Run.Tap("Down");
	Run.Tap("Enter", 60);
	Run.Tap("Enter", 60);
	struct FTurn
	{
		int32 Rabbit;
		std::string Own;
		uint32 Colours;
	};
	const std::array<FTurn, 6> Turns{{{1, "", Swapped}, {2, "", Colours}, {FLocalPlayer::FirstJazz, "", Colours}, {0, "Pink", Colours}, {2, "Plain", Colours}, {0, "", Swapped}}};
	for (const FTurn& Turn : Turns)
	{
		for (const std::string_view Key : {"Enter", "Up", "Enter", "Down", "Enter"})
		{
			Run.Tap(Key, 30);
		}
		CAPTURE(Turn.Rabbit, Turn.Own);
		CHECK(ShowsPink(Run) == (Turn.Own == "Pink"));
		Run.Tap("Escape", 30);
		Run.Tap("Escape", 30);
		CHECK(Player.Rabbit == Turn.Rabbit);
		CHECK(Player.Own == Turn.Own);
		CHECK(Player.Colours == Turn.Colours);
	}
}

TEST_CASE("The player's own characters go along into another game", "[Jazz1][Jazz2][Shell][Visit][Mods]")
{
	if (!Tests::HasAllGames())
	{
		SKIP("not all games were found");
	}
	const Tests::FScratchFolder Files("OwnVisit");
	WriteBoth(Files);
	Tests::FMadeUpHost Host = Tests::HostOf(EEdition::Jazz2);
	Host.Player = Files.Path;
	SECTION("Out of the second one's menus")
	{
		Tests::FShellRun Run = Tests::Enter(Host, {EEdition::Jazz2, true});
		Tests::GoToMainPage(Run);
		Run.Tap("Enter", 40);
		Run.Tap("Enter", 80);
		Run.Tap("Up", 80);
		Run.Tap("Enter", 80);
		Run.Tap("Enter", 80);
		Tests::Tap(Run, "Right", 5, 40);
		Run.Tap("Enter", 80);
		Run.Tap("Enter", 200);
		REQUIRE(Host.WentTo);
		REQUIRE(Host.WentTo->Visit);
		CHECK(Host.WentTo->Visit->Who == std::vector{FVisitor(EVisitor::Lori, "Plain")});
	}
	SECTION("Into the second")
	{
		// Whom they play like is what their folder says today.
		Tests::FShellRun Run = Tests::Enter(Host, {EEdition::Jazz2, false, FVisit{EEdition::Jazz1, "monk.j2e", 1, {FVisitor(EVisitor::Lori, "Pink")}}});
		Tests::EnterLevel(Run);
		Run.Step(60);
		CHECK(ShowsPink(Run));
		CHECK_FALSE(Run.Game->Failure());
	}
	SECTION("Out of the first one's menus")
	{
		Host = Tests::HostOf(EEdition::Jazz1);
		Host.Player = Files.Path;
		Tests::FShellRun Run = Tests::Enter(Host, {EEdition::Jazz1, true});
		Run.Step(60);
		Run.Tap("Enter", 60);
		Tests::Tap(Run, "Down", 5);
		Run.Tap("Enter", 100);
		Run.Tap("Enter", 200);
		// The other games' episodes, and of those the first.
		Run.Tap("O", 200);
		Run.Tap("Enter", 200);
		Run.Tap("Enter", 100);
		REQUIRE(Host.WentTo);
		REQUIRE(Host.WentTo->Visit);
		CHECK(Host.WentTo->Visit->Who == std::vector{FVisitor(EVisitor::Lori, "Plain")});
	}
	SECTION("Into the first")
	{
		Host = Tests::HostOf(EEdition::Jazz1);
		Host.Player = Files.Path;
		Tests::FShellRun Run = Tests::Enter(Host, {EEdition::Jazz1, false, FVisit{EEdition::Jazz2, "0", 1, {FVisitor(EVisitor::Lori, "Pink")}}});
		for (int32 Step = 0; Step < 1500 && !Run.Game->IsPlaying(); ++Step)
		{
			Run.Step();
		}
		Run.Step(100);
		CHECK(std::ranges::any_of(Run.Game->Latest().Colours, Tests::HasPink));
		CHECK_FALSE(Run.Game->Failure());
	}
}
