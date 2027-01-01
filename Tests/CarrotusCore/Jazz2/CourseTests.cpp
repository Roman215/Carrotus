#include "Jazz2/Play/CheatTyping.h"
#include "Jazz2/Shell/SavedLevel.h"
#include "Support/Jazz2Game.h"

#include <algorithm>
#include <catch_amalgamated.hpp>
#include <cstring>
#include <memory>

using namespace Carrotus;
using namespace Carrotus::Jazz2;

namespace
{
	/** Somebody who plays a level from its start. */
	struct FPlaying
	{
		FPlaying(const Tests::FJazz2Game& Game, std::string_view Level) : World(Tests::LoadLevel(Game, Level))
		{
			const std::array Entrants{FEntrant{}};
			BeginLevel(World, *State, Entrants);
		}

		void Step(const FPlayerInput& Input = {}, FPlayRequest Request = {}) { StepGame(World, *State, Output, std::span(&Input, 1), Request); }
		void StepFor(std::size_t Steps)
		{
			for (const FPlayerInput& Input : Tests::HeldKeys(7, Steps))
			{
				Step(Input);
			}
		}
		FPlayer& Player() { return State->Players[0]; }

		FPlayWorld World;
		std::unique_ptr<FPlayState> State = std::make_unique<FPlayState>();
		FPlayOutput Output;
	};

	bool AreSame(const FPlayState& A, const FPlayState& B)
	{
		const auto SameObject = [](const FObject& First, const FObject& Second) { return std::memcmp(&First, &Second, sizeof(FObject)) == 0; };
		return A.Steps == B.Steps && A.Players[0].X == B.Players[0].X && A.Players[0].Y == B.Players[0].Y && A.Players[0].Score == B.Players[0].Score
			&& A.Events == B.Events && A.Groups == B.Groups && A.TileCycles == B.TileCycles && std::ranges::equal(A.Objects, B.Objects, SameObject);
	}
}

TEST_CASE("A level that was left for a side level goes on where it was, with what the player has by now", "[Jazz2]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	const Tests::FJazz2Game Game = Tests::OpenJazz2(EEdition::Jazz2);
	FPlaying Playing(Game, "castle1");
	Playing.StepFor(700);
	const FPlayer Before = Playing.Player();
	// An event that ends the level and leads to the secret one.
	constexpr uint32 EndOfLevel = 0x11;
	const std::vector<uint32> Events = Playing.State->Events;
	for (uint32& Word : Playing.State->Events)
	{
		Word = Word == 0 ? EndOfLevel | 1u << EventWord::ParameterShift : Word;
	}
	Playing.Step();
	REQUIRE(Playing.Output.Left != nullptr);
	CHECK(Playing.State->Destination == EDestination::SideLevel);
	CHECK(Playing.Output.Left->LevelEnd == ELevelEnd::NotYet);
	const std::shared_ptr<const FPlayState> Left = Playing.Output.Left;

	FPlaying Aside(Game, "carrot1");
	Aside.Player().Score = 12345;
	Aside.Player().Lives = 7;
	Aside.Player().Ammo[2] = 33;
	ReturnToLevel(Playing.World, *Aside.State, *Left);
	const FPlayer& Now = Aside.Player();
	CHECK(Now.Score == 12345);
	CHECK(Now.Lives == 7);
	CHECK(Now.Ammo[2] == 33);
	CHECK(std::abs(Now.X - Before.X) < 0x100000);
	CHECK(Now.OwnCharacter == Before.OwnCharacter);
	CHECK(Aside.State->Events == Left->Events);
	CHECK(Aside.State->Exit == ELevelExit::None);
	CHECK(Aside.State->LevelEnd == ELevelEnd::NotYet);
}

TEST_CASE("A game saved in a level goes on as if nothing had been", "[Jazz2]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	const Tests::FJazz2Game Game = Tests::OpenJazz2(EEdition::Jazz2);
	FPlaying Playing(Game, "castle1");
	Playing.StepFor(500);
	FSavedLevel Saved{.Name = "Half way", .Level = "castle1", .Episode = "rescue"};
	Saved.Players = {KeepPlayer(Playing.Player())};
	Saved.Play = std::make_shared<FPlayState>(*Playing.State);
	std::vector<uint8> Bytes = WriteSavedLevel(Saved);

	const TResult<FSavedLevel> Read = ReadSavedLevel(Bytes);
	REQUIRE(Read);
	CHECK(Read->Name == Saved.Name);
	CHECK(Read->Level == Saved.Level);
	CHECK(Read->Players == Saved.Players);
	CHECK(Read->Left == nullptr);
	REQUIRE(Read->Play != nullptr);
	CHECK(AreSame(*Read->Play, *Playing.State));
	Playing.StepFor(300);
	const std::unique_ptr<FPlayState> Untouched = std::move(Playing.State);
	Playing.State = std::make_unique<FPlayState>(*Read->Play);
	Playing.StepFor(300);
	CHECK(AreSame(*Playing.State, *Untouched));

	Bytes[Bytes.size() / 2] ^= 1;
	CHECK_FALSE(ReadSavedLevel(Bytes));
	CHECK_FALSE(ReadSavedLevel(std::span(Bytes).first(40)));
	CHECK_FALSE(ReadSavedLevel({}));
}

TEST_CASE("The layout of saved levels is the one that saved games have", "[Jazz2]")
{
	// Where this fails, what a level's state is made of has changed, and saved games go on at their level's beginning. That
	// is as it should be; the number here is then the new one. A change that leaves the number alone but gives the values
	// another meaning needs a higher PlayVersion.
	CHECK(LayoutOfPlay() == 0x54fb26b1);
}

TEST_CASE("Cheats are typed as in the original", "[Jazz2]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	const Tests::FJazz2Game Game = Tests::OpenJazz2(EEdition::Jazz2);
	const std::span<const std::string> Words(Game.Tables.Cheats);
	const auto TypedBy = [&](std::string_view Text)
	{
		FCheatTyping Typing;
		ECheat Found = ECheat::None;
		for (const char Letter : Text)
		{
			const ECheat Cheat = Typing.Type(Letter, Words);
			Found = Cheat != ECheat::None ? Cheat : Found;
		}
		return Found;
	};
	for (std::size_t Index = 0; Index < Words.size(); ++Index)
	{
		CAPTURE(Index);
		REQUIRE(Words[Index].size() > 2);
		// One word begins another, and is whole before that is.
		const auto LettersOf = [&](const std::string& Word) { return Words[Index].starts_with(Word) ? Word.size() : std::string::npos; };
		const ECheat Expected = static_cast<ECheat>(std::ranges::min_element(Words, {}, LettersOf) - Words.begin());
		CHECK(TypedBy(Words[Index]) == Expected);
		// What is typed before it does no harm where the word itself begins it anew.
		CHECK(TypedBy("xja" + Words[Index]) == Expected);
		CHECK(TypedBy(Words[Index].substr(0, 2) + "x\b" + Words[Index].substr(2)) == Expected);
		CHECK(TypedBy(Words[Index].substr(0, 2) + " " + Words[Index].substr(2)) == ECheat::None);
		CHECK(TypedBy(Words[Index].substr(1)) == ECheat::None);
	}
}

TEST_CASE("Cheats do what they do in the original", "[Jazz2]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	const Tests::FJazz2Game Game = Tests::OpenJazz2(EEdition::Jazz2);
	FPlaying Playing(Game, "castle1");
	Playing.Step();
	const auto Cheat = [&](ECheat Which) { Playing.Step({}, {.Cheat = Which}); };
	FPlayer& P = Playing.Player();

	Cheat(ECheat::Everything);
	CHECK(P.Ammo[1] == 99);
	CHECK(P.Ammo[5] == 0xc60);
	CHECK(P.PowerUp[1] == 0);
	Cheat(ECheat::EverythingSafely);
	CHECK(P.PowerUp[1] == 1);
	CHECK(P.Invincible > 20'900);
	Cheat(ECheat::Safe);
	CHECK(P.Invincible == 0);
	const int32 Coins = P.Coins;
	Cheat(ECheat::Riches);
	Cheat(ECheat::Gems);
	CHECK(P.Coins == Coins + 35);
	CHECK(P.Gems[0] == 10);
	for (const int32 Shield : {1, 2, 3, 4, 0})
	{
		Cheat(ECheat::NextShield);
		CHECK(P.Shield == Shield);
	}
	for (const int32 Who : {Character::Spaz, Character::Lori, Character::Bird, Character::Frog, Character::Jazz})
	{
		Cheat(ECheat::NextCharacter);
		CHECK(P.Character == Who);
	}
	Cheat(ECheat::Fly);
	CHECK(P.Riding == FPlayer::Flies);
	Cheat(ECheat::Fly);
	CHECK(P.Riding == FPlayer::RidesAirboard);
	Cheat(ECheat::Fly);
	CHECK(P.Riding == FPlayer::RidesNothing);
	Cheat(ECheat::SugarRush);
	CHECK(P.SugarRush > 1390);
	CHECK(Playing.Output.Music == EMusicOrder::Stops);
	Cheat(ECheat::SugarRush);
	CHECK(P.SugarRush == 0);
	Cheat(ECheat::Bird);
	CHECK(P.bHasBird);
	Playing.Step({}, {.Weapon = 3});
	CHECK(P.Weapon == 2);
	const int32 Lives = P.Lives;
	Cheat(ECheat::Die);
	CHECK(P.Health == 0);
	CHECK(P.Lives == Lives - 1);
	Cheat(ECheat::NextLevel);
	CHECK(Playing.State->Exit == ELevelExit::Done);
	CHECK(Playing.State->Destination == EDestination::Next);
}
