#include "Jazz2/Formats/RecordingFile.h"
#include "Jazz2/Formats/ScoreFile.h"
#include "Jazz2/Shell/SavedLevel.h"
#include "Support/Jazz2Game.h"
#include "Support/Jazz2Shell.h"
#include "Support/MadeUpBytes.h"
#include "Support/ScratchFolder.h"

#include <algorithm>
#include <catch_amalgamated.hpp>

using namespace Carrotus;
using namespace Carrotus::Jazz2;

namespace
{
	std::string_view AsText(std::span<const uint8> Bytes) { return {reinterpret_cast<const char*>(Bytes.data()), Bytes.size()}; }

	FHighScores MakeUpScores()
	{
		FHighScores Scores;
		for (std::size_t Place = 0; Place < FHighScores::Count; ++Place)
		{
			Scores.Lines[Place] = {std::string(1 + Place % FHighScores::MostLetters, static_cast<char>('A' + Place)), 90'000 - static_cast<int32>(Place) * 4'000};
		}
		return Scores;
	}

	/** A saved game as the original writes it, with two players, one with everything told apart. */
	std::vector<uint8> MakeUpSave(std::string_view Version, std::string_view Level, uint32 Episode)
	{
		constexpr std::size_t NameSize = 32;
		constexpr std::size_t PlayerSize = 0x5a4;
		const std::vector<uint8> Picture(static_cast<std::size_t>(FSavedLevel::PictureWidth * FSavedLevel::PictureHeight), uint8{7});
		std::vector<uint8> Players(PlayerSize);
		const auto Put = [&Players](std::size_t Place, uint32 Value)
		{
			for (std::size_t Index = 0; Index < sizeof(Value); ++Index)
			{
				Players[Place + Index] = static_cast<uint8>(Value >> 8 * Index);
			}
		};
		Put(0x1a0, 5);
		Put(0x3c8, 54'321);
		Put(0x400 + 4 * 3, 27);
		Players[0x428 + 3] = 1;
		Put(0x480, static_cast<uint32>(Character::Spaz));
		Put(0x56c, 0x1b233b43);

		const Tests::FBytes PackedPicture = Tests::Stored(Picture);
		const Tests::FBytes PackedPlayers = Tests::Stored(Players);
		Tests::FBytes File;
		File.Text(Version.substr(0, 4)).U32(static_cast<uint32>(PackedPicture.All.size())).Add(PackedPicture);
		File.Field("Kept long ago", NameSize).Field(Level, NameSize).Field("A title", NameSize);
		File.U32(1).U32(0).U32(4'000).U32(Episode).U32(0).Zeros(2 * NameSize);
		return File.U32(static_cast<uint32>(PackedPlayers.All.size())).Add(PackedPlayers).All;
	}

	/** A folder with just so much of the player's copy that a level can be played, to which files can be added. */
	FInstalledEdition CopySomeOf(const FInstalledEdition& Whole, const Tests::FScratchFolder& Folder)
	{
		return Tests::CopyOf(Whole, Folder.Path, {"Castle1.j2l", "Castle1.j2t", "Castle1n.j2l", "Castle1N.j2t", "Prince.j2e", "Rescue.j2e"});
	}
}

TEST_CASE("The second game's high scores are read as they were written", "[Jazz2]")
{
	const FHighScores Scores = MakeUpScores();
	std::vector<uint8> Bytes = WriteHighScores(Scores, "1.24x");
	CHECK(Bytes.size() == 4 + FHighScores::Count * 16);
	const TResult<FHighScores> Read = ReadHighScores(Bytes, "1.24x");
	REQUIRE(Read);
	for (std::size_t Place = 0; Place < FHighScores::Count; ++Place)
	{
		CHECK(Read->Lines[Place].Name == Scores.Lines[Place].Name);
		CHECK(Read->Lines[Place].Score == Scores.Lines[Place].Score);
	}
	CHECK_FALSE(ReadHighScores(Bytes, "1.23"));
	CHECK_FALSE(ReadHighScores(std::span(Bytes).first(Bytes.size() - 1), "1.24"));
	CHECK_FALSE(ReadHighScores({}, "1.24"));
}

TEST_CASE("A score of the second game takes the place of the first that is no better", "[Jazz2]")
{
	FHighScores Scores = MakeUpScores();
	CHECK(Scores.PlaceOf(90'001) == 0);
	CHECK(Scores.PlaceOf(90'000) == 0);
	CHECK(Scores.PlaceOf(89'999) == 1);
	CHECK(Scores.PlaceOf(14'000) == 19);
	CHECK(Scores.PlaceOf(13'999) == FHighScores::Count);
	const FHighScores Before = Scores;
	Scores.Insert(FHighScores::Count, {"NOBODY", 1});
	CHECK(Scores.Lines.back().Name == Before.Lines.back().Name);
	Scores.Insert(3, {"NEW", 79'000});
	CHECK(Scores.Lines[2].Name == Before.Lines[2].Name);
	CHECK(Scores.Lines[3].Name == "NEW");
	CHECK(Scores.Lines[4].Name == Before.Lines[3].Name);
	CHECK(Scores.Lines[19].Name == Before.Lines[18].Name);
}

TEST_CASE("A recording of the second game tells the level, who plays and what they held", "[Jazz2]")
{
	constexpr uint32 OldJazz = 0x36;
	Tests::FBytes File;
	File.U32(0).Field("castle1", 32).U32(2).U32(0).U32(2).U32(OldJazz).U32(static_cast<uint32>(Character::Spaz)).U32(4);
	File.U16(0x0001).U16(0x0f0f).U16(0x0200 | 0x0800).U16(0x0400 | 0x1000 | 0x0010);
	const TResult<FRecording> Read = ReadRecording(File.All);
	REQUIRE(Read);
	CHECK(Read->Level == "castle1");
	CHECK(Read->Difficulty == 2);
	CHECK(Read->Mode == EGameMode::Single);
	CHECK(Read->Characters == std::vector<int32>{Character::Jazz, Character::Spaz});
	REQUIRE(Read->Keys.size() == 4);
	const auto IsHeld = [&](std::size_t Index, const FPlayerInput& Expected)
	{
		const FPlayerInput& Input = Read->Keys[Index];
		return Input.X == Expected.X && Input.Y == Expected.Y && Input.bFire == Expected.bFire && Input.bNextWeapon == Expected.bNextWeapon
			&& Input.bJump == Expected.bJump && Input.bRun == Expected.bRun;
	};
	CHECK(IsHeld(0, {.X = 1}));
	CHECK(IsHeld(1, {.X = -1, .bFire = true, .bNextWeapon = true, .bJump = true}));
	CHECK(IsHeld(2, {.bFire = true, .bJump = true}));
	CHECK(IsHeld(3, {.Y = 1, .bNextWeapon = true, .bRun = true}));

	CHECK_FALSE(ReadRecording(std::span(File.All).first(File.All.size() - 1)));
	CHECK_FALSE(ReadRecording(std::span(File.All).first(40)));
	CHECK_FALSE(ReadRecording({}));
	std::vector<uint8> TooMany = File.All;
	TooMany[44] = 5;
	CHECK_FALSE(ReadRecording(TooMany));
}

TEST_CASE("The recordings that come with the second game are of its levels", "[Jazz2]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	const std::vector<std::string> Names = Folder.Names(".j2m");
	CHECK(Names.size() == 4);
	for (const std::string& Name : Names)
	{
		CAPTURE(Name);
		const TResult<FRecording> Read = ReadRecording(Folder.Read(Name).Value());
		REQUIRE(Read);
		CHECK(Folder.Has(Read->Level + (Read->Level.find('.') != std::string::npos ? "" : ".j2l")));
		CHECK(Read->Characters.size() == 1);
		const int32 Who = Read->Characters.front();
		CHECK((Who == Character::Jazz || Who == Character::Spaz || Who == Character::Lori));
		CHECK(Read->Keys.size() > 1'000);
		CHECK(std::ranges::any_of(Read->Keys, &FPlayerInput::bJump));
	}
}

TEST_CASE("What the original has kept in the second game's folder is taken over until the port has its own", "[Jazz2]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	const std::string Version = ReadProgramTables(Folder.Read("Jazz2.exe").Value()).Value().Version;
	const Tests::FScratchFolder Scratch("KeptByTheOriginal");
	const FInstalledEdition Copy = CopySomeOf(*Tests::PlayerGames().Find(EEdition::Jazz2), Scratch);

	SECTION("a saved game goes on at the beginning of its level")
	{
		Scratch.Write("SAVEGAME.000", AsText(MakeUpSave(Version, "castle1n.j2l", 1)));
		Tests::FMadeUpHost Host;
		Tests::FShellRun Run = Tests::OpenCopy(Copy, Host, FStartAt{.Level = "castle1.j2l"});
		Tests::EnterLevel(Run);
		Run.Step(50);
		Run.Tap("F5", 20);
		Run.Tap("Enter", 5);
		Tests::EnterLevel(Run);
		Run.Step(20);
		Run.Tap("F6", 20);
		Run.Tap("Down");
		Run.Tap("Enter");
		Run.Tap("Enter", 5);
		REQUIRE(Host.Files.contains("SAVEGAME.001"));
		CHECK_FALSE(Host.Files.contains("SAVEGAME.000"));
		const TResult<FSavedLevel> Now = ReadSavedLevel(Host.Files.find("SAVEGAME.001")->second);
		REQUIRE(Now);
		CHECK(Now->Level == "castle1n.j2l");
		CHECK(Now->Episode == "rescue.j2e");
		REQUIRE(Now->Players.size() == 1);
		const FSavedLevel::FKeptPlayer& Player = Now->Players.front();
		CHECK(Player.Character == Character::Spaz);
		CHECK(Player.Colours == 0x1b233b43);
		CHECK(Player.Lives == 5);
		CHECK(Player.Score == 54'321);
		CHECK(Player.Ammo[3] == 27);
		CHECK(Player.PowerUp[3] == 1);
		CHECK(Player.PowerUp[2] == 0);
	}

	SECTION("a damaged one, and one of another version, leave the slot empty")
	{
		std::vector<uint8> Bytes = MakeUpSave(Version, "castle1n.j2l", 1);
		Scratch.Write("SAVEGAME.001", AsText(std::span(Bytes).first(Bytes.size() - 9)));
		Bytes[0] ^= 1;
		Scratch.Write("SAVEGAME.000", AsText(Bytes));
		Tests::FMadeUpHost Host;
		Tests::FShellRun Run = Tests::OpenCopy(Copy, Host, FStartAt{.Level = "castle1.j2l"});
		Tests::EnterLevel(Run);
		Run.Step(50);
		Run.Tap("F5", 20);
		Run.Tap("Enter", 60);
		CHECK_FALSE(Run.Game->IsPlaying());
		Run.Tap("Down");
		Run.Tap("Enter", 60);
		CHECK_FALSE(Run.Game->IsPlaying());
	}

	SECTION("high scores are shown")
	{
		const auto ScoresPage = [&](Tests::FMadeUpHost& Host)
		{
			Tests::FShellRun Run = Tests::OpenCopy(Copy, Host, FStartAt{});
			Tests::GoToMainPage(Run);
			Run.Tap("Down");
			Run.Tap("Down");
			Run.Tap("Enter", 100);
			return Tests::Seen(Run).Pixels;
		};
		Tests::FMadeUpHost Fresh;
		const std::vector<FColour> First = ScoresPage(Fresh);
		Tests::FMadeUpHost WithOwn;
		WithOwn.Files.emplace(FHighScores::FileName, WriteHighScores(MakeUpScores(), Version));
		const std::vector<FColour> Own = ScoresPage(WithOwn);
		CHECK((Own != First));
		Scratch.Write(FHighScores::FileName, AsText(WriteHighScores(MakeUpScores(), Version)));
		CHECK((ScoresPage(Fresh) == Own));
		Tests::FMadeUpHost WithOthers;
		WithOthers.Files.emplace(FHighScores::FileName, WriteHighScores(FirstHighScores(ReadProgramTables(Folder.Read("Jazz2.exe").Value()).Value().ScoreNames), Version));
		CHECK((ScoresPage(WithOthers) == First));
	}
}
