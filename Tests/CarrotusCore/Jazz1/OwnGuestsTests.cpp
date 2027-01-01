#include "Guests/BonusGuest.h"
#include "Guests/DifficultyPictures.h"
#include "Guests/OpenGuest.h"
#include "Guests/OpenSecondHud.h"
#include "Jazz1/Formats/SavedGame.h"
#include "Jazz2/Mods/Look.h"
#include "Mods/Png.h"
#include "Support/FirstShell.h"
#include "Support/OwnCharacter.h"
#include "Support/PlayerGames.h"
#include "Support/VisitRun.h"

#include <catch_amalgamated.hpp>

#include <algorithm>

using namespace Carrotus;
using namespace Carrotus::Jazz1;
using namespace Carrotus::Tests::FirstShell;

namespace
{
	constexpr std::array FaceOfLori{4};

	/** What has 64 shades, in as many as a file has. */
	FColourSet InFullShadesOf(FColourSet Colours)
	{
		for (FColour& Colour : Colours)
		{
			std::ranges::for_each(Colour, [](uint8& Part) { Part = static_cast<uint8>(Part * 4); });
		}
		return Colours;
	}

	/** Pink plays like Lori and has a face too, Plain is Spaz but for the name. */
	void WriteBoth(const Tests::FScratchFolder& Files)
	{
		const Tests::FJazz2Game Game = Tests::OpenJazz2(EEdition::Jazz2);
		Tests::WriteCharacter(Files, "Pink", Mods::EPlaysLike::Lori);
		Tests::WritePink(Files, Game, "Pink", Jazz2::AnimationSet::Lori);
		Tests::WritePink(Files, Game, "Pink", Jazz2::AnimationSet::Explosions, FaceOfLori);
		Tests::WriteCharacter(Files, "Plain", Mods::EPlaysLike::Spaz);
	}

	/** Something in the frame has a colour of Pink's. */
	bool ShowsPink(const Tests::FShellRun& Run)
	{
		const FFrame& Frame = Run.Game->Latest();
		return std::ranges::any_of(Frame.Items, [&Frame](const FFrameItem& Item) { return Tests::HasPink(Frame.Colours[Item.Ink.Colours]); });
	}

	void WaitForPlay(Tests::FShellRun& Run)
	{
		REQUIRE(WaitFor(Run, [&] { return Run.Game->IsPlaying(); }));
		Run.Step(100);
	}

	void Save(Tests::FShellRun& Run)
	{
		Run.Tap("F6", 40);
		Run.Tap("Enter");
		Run.Tap("Enter", 50);
	}

	FSavedGame SavedIn(const Tests::FMadeUpHost& Host)
	{
		REQUIRE(Host.Files.contains("SAVE.0"));
		const TResult<FSavedGame> Saved = ReadSavedGame(Host.Files.at("SAVE.0"));
		REQUIRE(Saved);
		return Saved.Value();
	}

	void Load(Tests::FShellRun& Run)
	{
		WaitForPlay(Run);
		Run.Tap("F5", 40);
		Run.Tap("Enter", 100);
		WaitForPlay(Run);
	}
}

TEST_CASE("Who is made by the player plays the first game's levels, and comes back with a saved game", "[Jazz1][Jazz2][Shell][Mods]")
{
	if (!Tests::HasAllGames())
	{
		SKIP("not all games were found");
	}
	const Tests::FScratchFolder Files("OwnInFirst");
	WriteBoth(Files);
	Tests::FMadeUpHost Host = Tests::HostOf(EEdition::Jazz1);
	Host.Player = Files.Path;
	Tests::FShellRun Run = Open(EEdition::Jazz1, Host);
	GoToMenu(Run);
	Run.Tap("Enter", 60);
	// Behind both games' heroes.
	Tests::Tap(Run, "Down", 4, 20);
	Run.Tap("Enter", 100);
	CHECK(ShowsPink(Run));
	Run.Tap("Enter", 100);
	Run.Tap("Enter");
	WaitForPlay(Run);
	CHECK(ShowsPink(Run));
	Save(Run);
	const FSavedGame Saved = SavedIn(Host);
	CHECK(Saved.Party.Of(0) == EHero::Lori);
	CHECK(Saved.Party.Own[0] == "Pink");
	CHECK(Saved.Name == "PINK DIAMONDUS 1");

	SECTION("With them")
	{
		Tests::FShellRun Later = Open(EEdition::Jazz1, Host, FStartAt{0, 0});
		WaitForPlay(Later);
		CHECK_FALSE(ShowsPink(Later));
		Load(Later);
		CHECK(ShowsPink(Later));
	}
	SECTION("Without them, as the hero they play like")
	{
		Host.Player.clear();
		Tests::FShellRun Later = Open(EEdition::Jazz1, Host, FStartAt{0, 0});
		Load(Later);
		CHECK_FALSE(ShowsPink(Later));
		CHECK_FALSE(Later.Game->Failure());
		// Whoever saves again does not lose them.
		Save(Later);
		CHECK(SavedIn(Host).Party == Saved.Party);
	}
	SECTION("As that hero too where they play like another by now")
	{
		Tests::WriteCharacter(Files, "Pink", Mods::EPlaysLike::Jazz);
		Tests::FShellRun Later = Open(EEdition::Jazz1, Host, FStartAt{0, 0});
		Load(Later);
		CHECK_FALSE(ShowsPink(Later));
	}
}

TEST_CASE("Each guest of a party has their own colours in every view, under water too", "[Jazz1][Jazz2][Shell][Party][Mods]")
{
	if (!Tests::HasAllGames())
	{
		SKIP("not all games were found");
	}
	const Tests::FScratchFolder Files("OwnInParty");
	WriteBoth(Files);
	Tests::FMadeUpHost Host = Tests::HostOf(EEdition::Jazz1);
	Host.Player = Files.Path;
	Host.Controllers = 3;
	const Tests::FJazz1Game Game = Tests::OpenJazz1(EEdition::Jazz1);
	std::optional<FStartAt> Dry;
	std::optional<FStartAt> Wet;
	for (int32 World = 0; World < 27 && (!Dry || !Wet); ++World)
	{
		const TResult<FPlayWorld> Level = LoadPlayWorld(Game.Folder, Game.Tables, World, 0);
		if (Level)
		{
			std::optional<FStartAt>& Kind = Level->Level.HasWater() ? Wet : Dry;
			Kind = Kind ? Kind : FStartAt{World, 0};
		}
	}
	REQUIRE((Dry && Wet));
	for (FStartAt Start : {*Dry, *Wet})
	{
		CAPTURE(Start.World);
		Start.Party.Count = 3;
		Start.Party.Heroes = {EHero::Spaz, EHero::Lori, EHero::Lori, EHero::Jazz};
		Start.Party.Own = {"", "Pink", "", ""};
		Tests::FShellRun Run = Open(EEdition::Jazz1, Host, Start);
		Run.Game->SetArea({1920, 1080});
		WaitForPlay(Run);
		const FFrame& Frame = Run.Game->Latest();
		const std::size_t Views = 3;
		const bool bIsWet = Start.World == Wet->World;
		// Two kinds of colours in each view.
		REQUIRE(Frame.WholeSets.size() == 2 * Views);
		const auto IsPink = [&Frame](std::size_t Set) { return Tests::HasPink(Frame.Colours[Set]); };
		CHECK(std::ranges::count_if(Frame.Colours, Tests::HasPink) == Views);
		for (const FWholeSet& Each : Frame.WholeSets)
		{
			CHECK((Each.Dry != Each.Wet) == bIsWet);
			CHECK((Frame.Colours[Each.Dry] != Frame.Colours[Each.Wet]) == bIsWet);
			CHECK_FALSE((bIsWet && IsPink(Each.Wet)));
			CHECK_FALSE(IsPink(Each.InGlass));
		}
		// In their own view the panel shows the face, which has the set of who looks at it.
		const std::size_t SetsOfView = (Frame.Colours.size() - 1) / Views;
		for (std::size_t View = 0; View < Views; ++View)
		{
			CHECK(IsPink(View * SetsOfView + IGuest::OwnColours) == (View == 1));
		}
		CHECK(ShowsPink(Run));
	}
}

TEST_CASE("The portrait of the player's own character stands wherever the first game shows a guest's face", "[Jazz1][Jazz2][Guests][Mods]")
{
	CARROTUS_REQUIRE_EDITION(FirstFolder, EEdition::Jazz1);
	CARROTUS_REQUIRE_EDITION(SecondFolder, EEdition::Jazz2);
	const Tests::FScratchFolder Files("OwnFaces");
	WriteBoth(Files);
	const Mods::FCast Cast = Mods::FCast::Find(Files.Path, {});
	REQUIRE(Cast.Count() == 2);
	const Mods::FCharacter& Pink = *Cast.Get(Cast.NumberOf("pink"));
	const Mods::FCharacter& Plain = *Cast.Get(Cast.NumberOf("plain"));
	CHECK(Guests::HeroOf(Pink) == EHero::Lori);
	CHECK(Guests::HeroOf(Plain) == EHero::Spaz);
	Guests::FGuestGames Games(*Tests::PlayerGames().Find(EEdition::Jazz2), *Tests::PlayerGames().Find(EEdition::Jazz1));

	const TResult<std::unique_ptr<IGuest>> Lori = OpenGuest(Games, EHero::Lori);
	const TResult<std::unique_ptr<IGuest>> Theirs = OpenGuest(Games, EHero::Lori, &Pink);
	const TResult<std::unique_ptr<IGuest>> Spaz = OpenGuest(Games, EHero::Spaz);
	const TResult<std::unique_ptr<IGuest>> Same = OpenGuest(Games, EHero::Spaz, &Plain);
	REQUIRE((Lori && Theirs && Spaz && Same));
	const FGuestPortrait& Face = Theirs.Value()->Portrait();
	REQUIRE(Face.IsThere());
	CHECK(Face.Width == Lori.Value()->Portrait().Width);
	const auto IsPinkIn = [](const IGuest& Guest, uint8 Number) { return Guest.Colours()[Number] == FColour{Tests::Pink[0] / 4, Tests::Pink[1] / 4, Tests::Pink[2] / 4}; };
	CHECK(std::ranges::all_of(Face.Pixels, [&](uint8 Number) { return Number == Face.Clear || IsPinkIn(*Theirs.Value(), Number); }));
	CHECK(Same.Value()->Portrait().Pixels == Spaz.Value()->Portrait().Pixels);
	CHECK(Same.Value()->Colours() == Spaz.Value()->Colours());

	// Beside the lives, with light around it.
	FImageSheet Sheet;
	Theirs.Value()->PutOn(Sheet);
	std::vector<FFrameItem> Items;
	Theirs.Value()->ShowFace(Items);
	REQUIRE(Items.size() == 3);
	const std::vector<uint8> Edge = Sheet.Copy(Items[1].Image);
	const std::vector<uint8> Small = Sheet.Copy(Items[2].Image);
	CHECK(std::ranges::count_if(Small, [&](uint8 Number) { return Number != 0 && IsPinkIn(*Theirs.Value(), Number); }) > 50);
	CHECK(std::ranges::count_if(Edge, [](uint8 Number) { return Number != 0; }) > 20);
	for (std::size_t Place = 0; Place < Small.size(); ++Place)
	{
		CHECK((Small[Place] == 0 || Edge[Place] == 0));
	}

	const TResult<std::unique_ptr<IPlayHud>> Hud = OpenSecondHud(Games, "", 1, &Pink);
	const TResult<std::unique_ptr<IPlayHud>> OfLori = OpenSecondHud(Games, "", 1);
	REQUIRE((Hud && OfLori));
	CHECK(Tests::HasPink(InFullShadesOf(Hud.Value()->Colours())));
	CHECK_FALSE(Tests::HasPink(InFullShadesOf(OfLori.Value()->Colours())));

	// Beside the choice of the difficulty every pixel is pink, and there is more of it the harder it gets.
	const TResult<FMenuPictures> Menu = ReadMenuPictures(FirstFolder.Read("MENU.000").Value());
	REQUIRE(Menu);
	const TResult<FDifficultyPictures> Page = ReadDifficultyPictures(Games, EHero::Lori, Menu->Difficulties, &Pink);
	REQUIRE(Page);
	const FColourSet Colours = InFullShadesOf(Page->Colours);
	std::array<int32, 4> Seen{};
	for (std::size_t Place = 0; Place < Page->Page.size(); ++Place)
	{
		const uint8 Number = Page->Page[Place];
		if (Number != 0)
		{
			REQUIRE(Tests::IsPink(Colours[Number]));
			const std::size_t Across = Place % FMenuPictures::PageWidth / (FMenuPictures::PageWidth / 2);
			const std::size_t Down = Place / FMenuPictures::PageWidth / (FMenuPictures::PageHeight / 2);
			++Seen[Down * 2 + Across];
		}
	}
	CHECK(Seen[0] > 300);
	CHECK(Seen[1] > Seen[0]);
	CHECK(Seen[2] > Seen[1]);
	CHECK(Seen[3] == Seen[2]);
}

TEST_CASE("A sheet of the player's own character runs through the bonus stages", "[Jazz1][Guest][Mods]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	constexpr int32 CellWidth = 74;
	constexpr int32 CellHeight = 88;
	constexpr int32 Across = 8;
	constexpr int32 Down = 6;
	const Tests::FScratchFolder Files("OwnInStages");
	Tests::WriteCharacter(Files, "Pink", Mods::EPlaysLike::Jazz);
	const TResult<FBonusWorld> Jazz = LoadBonusWorld(Folder, 0);
	REQUIRE(Jazz);
	const auto Shown = [&] {
		FBonusWorld World = Jazz.Value();
		const Mods::FCast Cast = Mods::FCast::Find(Files.Path, {});
		ShowInBonusStage(*Cast.Get(1), Folder, World);
		return World;
	};
	CHECK_FALSE(Shown().bHasGuest);

	// A body in each cell but the second, in many more colours than there is room for.
	Mods::FPng Sheet{CellWidth * Across, CellHeight * Down, {}, {}};
	for (int32 Place = 0; Place < Sheet.Width * Sheet.Height; ++Place)
	{
		const int32 X = Place % Sheet.Width;
		const int32 Y = Place / Sheet.Width;
		const bool bIsBody = X % CellWidth >= 20 && X % CellWidth < 50 && (X / CellWidth != 1 || Y / CellHeight != 0);
		Sheet.Pixels.push_back({{Tests::Pink[0], static_cast<uint8>(Tests::Pink[1] + Y % CellHeight), Tests::Pink[2]}, static_cast<uint8>(bIsBody ? 255 : 0)});
	}
	Files.Write("Characters/Pink/pictures/bonus.png", Tests::TextOf(WritePng(Sheet)));
	const FBonusWorld World = Shown();
	REQUIRE(World.bHasGuest);
	const FBonusSprite& First = World.Sprites.Sprites[0];
	CHECK((First.Width == CellWidth && First.Height == CellHeight));
	CHECK(World.Sprites.Sprites[1].Pixels == Jazz->Sprites.Sprites[1].Pixels);
	for (std::size_t Place = 0; Place < First.Pixels.size(); ++Place)
	{
		const std::size_t X = Place % CellWidth;
		REQUIRE((First.Pixels[Place] >= 0) == (X >= 20 && X < 50));
		if (First.Pixels[Place] >= 0)
		{
			REQUIRE((First.Pixels[Place] >= static_cast<int32>(FBonusWorld::GuestColours) && First.Pixels[Place] < static_cast<int32>(FBonusWorld::GuestColours) + 16));
			const FColour& Seen = World.Ground.Colours[static_cast<std::size_t>(First.Pixels[Place])];
			REQUIRE(Seen[0] == Tests::Pink[0] / 4);
			REQUIRE(std::abs(Seen[1] * 4 - Tests::Pink[1] - static_cast<int32>(Place) / CellWidth) <= 8);
		}
	}
}

TEST_CASE("A saved game keeps whom of the player's own characters a party has", "[Jazz1][Mods]")
{
	FSavedGame Game;
	Game.Name = "PINK DIAMONDUS 1";
	Game.Party.Count = 3;
	Game.Party.Heroes = {EHero::Lori, EHero::Jazz, EHero::Spaz, EHero::Jazz};
	const std::vector<uint8> Before = WriteSavedGame(Game, 5);
	Game.Party.Own = {"Pink", "", "Ein H\xc3\xa4schen", ""};
	Game.bNameIsMadeUp = GENERATE(true, false);
	const std::vector<uint8> Bytes = WriteSavedGame(Game, 5);
	const TResult<FSavedGame> Read = ReadSavedGame(Bytes);
	REQUIRE(Read);
	CHECK(Read->Party == Game.Party);
	CHECK(Read->Name == Game.Name);
	CHECK(Read->bNameIsMadeUp == Game.bNameIsMadeUp);
	// What was there before stands where earlier versions of the port look for it.
	const std::size_t Mark = Before.size() - 1 - FParty::Most;
	CHECK(std::equal(Before.begin() + static_cast<std::ptrdiff_t>(Mark), Before.end(), Bytes.end() - 1 - FParty::Most));
	for (std::size_t Cut = 1; Cut < 60; ++Cut)
	{
		// A damaged one is at worst one without them.
		std::vector<uint8> Damaged = Bytes;
		Damaged[Damaged.size() - Cut] ^= 0x81;
		CHECK(ReadSavedGame(Damaged));
	}
}
