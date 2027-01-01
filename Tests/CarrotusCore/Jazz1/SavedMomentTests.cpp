#include "Jazz1/Formats/SavedGame.h"
#include "Support/Jazz1Game.h"
#include "Support/PlayedKeys.h"

#include <catch_amalgamated.hpp>

#include <cstring>
#include <memory>
#include <tuple>

using namespace Carrotus;
using namespace Carrotus::Jazz1;

namespace
{
	/** Jazz in a level, with a hand on his keys. */
	struct FPlayedLevel
	{
		FPlayedLevel(const Tests::FJazz1Game& Game, int32 WorldNumber, int32 Number, FBox View = {0, 0, PictureWidth, PlayHeight})
			: World(LoadPlayWorld(Game.Folder, Game.Tables, WorldNumber, Number))
		{
			REQUIRE(World);
			World.Value().SetView(View.Width, View.Height, true);
			StartGame(*State, EDifficulty::Medium, Game.Tables.BlastAnimation);
			StartLevel(World.Value(), *State);
		}

		void Step(uint32 Keys) { StepPlay(World.Value(), *State, {Keys, false}, *Output); }

		FSavedMoment Moment() const
		{
			return {std::make_shared<FColouredPicture>(FColouredPicture{FSavedMoment::PictureWidth, FSavedMoment::PictureHeight,
						std::vector<uint8>(std::size_t{FSavedMoment::PictureWidth} * FSavedMoment::PictureHeight, 7), {}}),
				{FBelongings::Of(State->Player)}, World.Value().AwakeWidth, World.Value().AwakeHeight, std::make_shared<FPlayState>(*State)};
		}

		void GoOnFrom(const FSavedMoment& Moment)
		{
			Jazz1::GoOnFrom(World.Value(), *State, *Moment.Play, Moment.AwakeWidth, Moment.AwakeRows);
		}

		/** Whether another level is as this one is, but for colours that may still come up. */
		bool IsLike(const FPlayedLevel& Other) const
		{
			const auto Mine = std::make_unique<FPlayState>(*State);
			const auto Theirs = std::make_unique<FPlayState>(*Other.State);
			Mine->Fade = Theirs->Fade = {};
			// The byte between the numbers of a message is whatever it happens to be.
			const auto Read = [](const FMessage& Message) { return std::tuple(Message.Text, Message.Y, Message.Speed); };
			const bool bSaySame = Read(Mine->Message) == Read(Theirs->Message);
			Mine->Message = Theirs->Message;
			return bSaySame && std::memcmp(Mine.get(), Theirs.get(), sizeof(FPlayState)) == 0;
		}

		TResult<FPlayWorld> World;
		std::unique_ptr<FPlayState> State = std::make_unique<FPlayState>();
		std::unique_ptr<FPlayOutput> Output = std::make_unique<FPlayOutput>();
	};

	FSavedGame SavedIn(const FPlayedLevel& Level)
	{
		FSavedGame Saved{.Name = "A GAME", .World = 1, .Level = 0};
		Saved.Moment = std::make_shared<FSavedMoment>(Level.Moment());
		return Saved;
	}
}

TEST_CASE("A level goes on from a saved moment as if it had never stopped", "[Jazz1]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	const Tests::FJazz1Game Game = Tests::OpenJazz1(EEdition::Jazz1);
	constexpr std::size_t StepsAfter = 1500;
	for (const auto& [World, Number, Before] : {std::array{0, 0, 500}, std::array{1, 1, 901}, std::array{4, 1, 1300}, std::array{18, 0, 700}})
	{
		CAPTURE(World, Number, Before);
		const std::vector<uint16> Keys = Tests::PlayedKeys(static_cast<uint32>(World + 1), static_cast<std::size_t>(Before) + StepsAfter);
		FPlayedLevel First(Game, World, Number);
		std::size_t Step = 0;
		for (; Step < static_cast<std::size_t>(Before); ++Step)
		{
			First.Step(Keys[Step]);
		}
		const TResult<FSavedGame> Saved = ReadSavedGame(WriteSavedGame(SavedIn(First), 5));
		REQUIRE(Saved);
		REQUIRE(Saved->Moment != nullptr);
		REQUIRE(Saved->Moment->Play != nullptr);
		FPlayedLevel Second(Game, World, Number);
		Second.GoOnFrom(*Saved->Moment);
		CHECK(Second.State->Fade.bRuns);
		int32 Different = 0;
		for (; Step < Keys.size(); ++Step)
		{
			First.Step(Keys[Step]);
			Second.Step(Keys[Step]);
			Different += First.IsLike(Second) && First.Output->PictureCount == Second.Output->PictureCount ? 0 : 1;
		}
		CHECK(Different == 0);
	}
}

TEST_CASE("A saved moment that is loaded with a larger view wakes what that one shows", "[Jazz1]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	const Tests::FJazz1Game Game = Tests::OpenJazz1(EEdition::Jazz1);
	constexpr FBox Large{0, 0, 800, 300};
	FPlayedLevel First(Game, 0, 1);
	for (const uint16 Keys : Tests::PlayedKeys(3, 600))
	{
		First.Step(Keys);
	}
	const FSavedMoment Moment = First.Moment();
	const auto AwakeIn = [](const FPlayedLevel& Level) { return std::ranges::count(Level.State->ObjectUsed, uint8{1}); };
	const auto AwakeBefore = AwakeIn(First);
	FPlayedLevel Second(Game, 0, 1, Large);
	Second.GoOnFrom(Moment);
	// The same as when a window is drawn larger in the middle of a level.
	ChangeView(First.World.Value(), *First.State, Large.Width, Large.Height, true);
	CHECK(AwakeIn(Second) > AwakeBefore);
	CHECK(First.IsLike(Second));
}

TEST_CASE("A saved game without a whole moment is a saved game all the same", "[Jazz1]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	const Tests::FJazz1Game Game = Tests::OpenJazz1(EEdition::Jazz1);
	FPlayedLevel Level(Game, 0, 0);
	FPlayer& Player = Level.State->Player;
	Player.Score = 1234567;
	Player.Lives = 7;
	Player.Ammo[2] = 55;
	Player.Weapon = 2;
	Player.bRapidFire = true;
	const FSavedGame Saved = SavedIn(Level);

	SECTION("The original's have none")
	{
		FSavedGame Plain = Saved;
		Plain.Moment = nullptr;
		const TResult<FSavedGame> Read = ReadSavedGame(WriteSavedGame(Plain, 5));
		REQUIRE(Read);
		CHECK(Read->Moment == nullptr);
		// What the port adds comes behind all that the original reads.
		const std::vector<uint8> Without = WriteSavedGame(Plain, 5);
		const std::vector<uint8> With = WriteSavedGame(Saved, 5);
		REQUIRE(With.size() > Without.size());
		CHECK(std::equal(Without.begin(), Without.end(), With.begin()));
	}
	SECTION("A damaged one is not gone on with")
	{
		const std::vector<uint8> Whole = WriteSavedGame(Saved, 5);
		for (const std::size_t FromEnd : {std::size_t{1}, std::size_t{6}, std::size_t{40}, sizeof(FPlayState) + 100})
		{
			CAPTURE(FromEnd);
			std::vector<uint8> Damaged = Whole;
			Damaged[Damaged.size() - FromEnd] ^= 0x10;
			const TResult<FSavedGame> Read = ReadSavedGame(Damaged);
			REQUIRE(Read);
			CHECK(Read->World == 1);
			CHECK(Read->Moment == nullptr);
		}
		const TResult<FSavedGame> Short = ReadSavedGame(std::span(Whole).first(Whole.size() / 2));
		REQUIRE(Short);
		CHECK(Short->Moment == nullptr);
	}
	SECTION("One that another version of the port has laid out otherwise keeps the picture and what the player had")
	{
		std::vector<uint8> Bytes = WriteMoment(*Saved.Moment);
		// How it is laid out stands last before the level's state.
		FSavedMoment WithoutPlay = *Saved.Moment;
		WithoutPlay.Play = nullptr;
		Bytes[WriteMoment(WithoutPlay).size() - 1] ^= 1;
		const std::optional<FSavedMoment> Read = ReadMoment(Bytes);
		REQUIRE(Read);
		CHECK(Read->Play == nullptr);
		REQUIRE(Read->Picture != nullptr);
		CHECK(Read->Picture->Pixels == Saved.Moment->Picture->Pixels);
		REQUIRE(Read->Belongings.size() == 1);
		FPlayer Other;
		Read->Belongings[0].GiveTo(Other);
		CHECK(Other.Score == 1234567);
		CHECK(Other.Lives == 7);
		CHECK(Other.Ammo == Player.Ammo);
		CHECK(Other.Weapon == 2);
		CHECK(Other.bRapidFire);
	}
	SECTION("One from before anybody could drop through a floor has nobody drop")
	{
		FSavedMoment Before = Level.Moment();
		auto Play = std::make_shared<FPlayState>(*Before.Play);
		for (FPlayer* const Who : {&Play->Player, &Play->Others[1].Player, &Play->Others[3].Player})
		{
			// Whatever lay between the numbers then.
			Who->bJumpKept = true;
			Who->DropRow = 0xcd;
			Who->DropTime = 0xcd;
		}
		Before.Play = Play;
		std::vector<uint8> Bytes = WriteMoment(Before);
		const std::optional<FSavedMoment> Now = ReadMoment(Bytes);
		REQUIRE((Now && Now->Play != nullptr));
		CHECK(Now->Play->Player.DropTime == 0xcd);
		REQUIRE(Bytes[0] == 4);
		Bytes[0] = 1;
		const std::optional<FSavedMoment> Old = ReadMoment(Bytes);
		REQUIRE((Old && Old->Play != nullptr));
		CHECK(std::memcmp(Old->Play.get(), Level.State.get(), sizeof(FPlayState)) == 0);
		Bytes[0] = 5;
		CHECK_FALSE(ReadMoment(Bytes).has_value());
	}
	SECTION("One from before levels had things of the second game goes on, and has none")
	{
		FSavedMoment Moment = Level.Moment();
		Moment.Annex = {1, 2, 3};
		std::vector<uint8> Bytes = WriteMoment(Moment);
		const std::optional<FSavedMoment> Now = ReadMoment(Bytes);
		REQUIRE((Now && Now->Play != nullptr));
		CHECK(Now->Annex == Moment.Annex);
		Bytes[0] = 3;
		const std::optional<FSavedMoment> Old = ReadMoment(Bytes);
		REQUIRE((Old && Old->Play != nullptr));
		CHECK(Old->Annex.empty());
		CHECK(std::memcmp(Old->Play.get(), Level.State.get(), sizeof(FPlayState)) == 0);
	}
	SECTION("One from when a sprite's number was a byte has the same things in the air")
	{
		FSavedMoment Before = Level.Moment();
		auto Play = std::make_shared<FPlayState>(*Before.Play);
		// As they lay then.
		constexpr std::array<uint8, 14> Shot{1, 0, 2, 0, 3, 4, 5, 6, 200, 0x61, 7, 8, 1, 0xcd};
		constexpr std::array<uint8, 10> Piece{1, 0, 2, 0, 3, 4, 99, 5, 2, 0xcd};
		constexpr std::array<uint8, 6> Effect{1, 0, 2, 0, 0x85, 3};
		constexpr std::array<uint8, 12> Bridge{1, 0xcd, 1, 0, 2, 0, 3, 4, 250, 5, 6, 0xcd};
		std::memcpy(&Play->Shots[3], Shot.data(), Shot.size());
		std::memcpy(&Play->Pieces[3], Piece.data(), Piece.size());
		std::memcpy(&Play->Effects[3], Effect.data(), Effect.size());
		std::memcpy(&Play->Bridges[3], Bridge.data(), Bridge.size());
		Before.Play = Play;
		std::vector<uint8> Bytes = WriteMoment(Before);
		Bytes[0] = 2;
		const std::optional<FSavedMoment> Old = ReadMoment(Bytes);
		REQUIRE((Old && Old->Play != nullptr));
		const FShot& Flies = Old->Play->Shots[3];
		CHECK((Flies.X == 1 && Flies.Y == 2 && Flies.SpeedX == 3 && Flies.SpeedY == 4 && Flies.Life == 5 && Flies.Bounces == 6 && Flies.Sprite == 200));
		CHECK((Flies.Flags == 0x61 && Flies.RowsBelow == 7 && Flies.RowsRaised == 8 && Flies.Owner == 1));
		const FPiece& Falls = Old->Play->Pieces[3];
		CHECK((Falls.SpeedY == 4 && Falls.Animation == 99 && Falls.Frame == 5 && Falls.Kind == static_cast<EPiece>(2)));
		const FEffect& Bursts = Old->Play->Effects[3];
		CHECK((Bursts.Animation == 5 && Bursts.Frame == (FEffect::InFront | 3)));
		const FBridge& Hangs = Old->Play->Bridges[3];
		CHECK((Hangs.bUsed && Hangs.LastPlank == 4 && Hangs.Sprite == 250 && Hangs.PlankWidth == 5 && Hangs.PlankHeight == 6));
	}
	SECTION("With several players the mark of who plays stays the last thing in the file")
	{
		FSavedGame Two = Saved;
		Two.Party.Count = 2;
		Two.Party.Heroes[1] = EHero::Lori;
		const TResult<FSavedGame> Read = ReadSavedGame(WriteSavedGame(Two, 5));
		REQUIRE(Read);
		CHECK(Read->Party == Two.Party);
		CHECK(Read->Moment != nullptr);
	}
}

TEST_CASE("A weapon of the second game's that nobody can fire any more is put away and not fired", "[Jazz1]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	const Tests::FJazz1Game Game = Tests::OpenJazz1(EEdition::Jazz1);
	for (uint8 Weapon = FirstLentWeapon; Weapon < WeaponCount; ++Weapon)
	{
		CAPTURE(Weapon);
		FPlayedLevel Level(Game, 0, 0);
		FPlayer& Player = Level.State->Player;
		Player.Ammo[Weapon] = 9;
		Player.Weapon = Weapon;
		for (int32 Step = 0; Step < 40; ++Step)
		{
			Level.Step(PlayKey::Fire);
		}
		CHECK(Player.Weapon == 0);
		// They are there again for whoever can.
		CHECK(Player.Ammo[Weapon] == 9);
		for (int32 Step = 0; Step < 60; ++Step)
		{
			Level.Step(Step % 10 < 5 ? PlayKey::NextWeapon : 0);
			CHECK(Player.Weapon == 0);
		}
	}
}
