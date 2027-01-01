#include "Jazz1/Sound/SoundBoard.h"
#include "Jazz1/Sound/SoundFiles.h"
#include "Shell/GameShell.h"
#include "Support/FirstShell.h"
#include "Support/GuestVisit.h"

#include <catch_amalgamated.hpp>

#include <algorithm>
#include <cmath>
#include <iterator>
#include <memory>
#include <set>
#include <string>

using namespace Carrotus;
using namespace Carrotus::Jazz1;
using Tests::FGuestLevel;
using Tests::SecondHeroes;

namespace
{
	constexpr int32 TileSize = 32;
	constexpr int32 Volume = 180;
	constexpr std::size_t SamplesInStep = IGameShell::SoundRate / 70 * 2;

	enum class EDoes
	{
		TouchesFoe,
		TouchesFoeWithBird,
		TakesThing,
		Leaps,
	};

	constexpr uint8 Crawler = 6;
	/** A level with a thing that makes a sound, and its event. */
	struct FWhere
	{
		int32 World = 0;
		int32 Number = 1;
		uint8 Event = Crawler;
	};

	/** The first level with a thing of this sound. */
	FWhere FindSound(const Tests::FJazz1Game& Game, std::string_view Name)
	{
		for (int32 World = 0; World <= 52; ++World)
		{
			for (int32 Number = 0; Game.Folder.Has("level" + std::to_string(Number) + (World < 10 ? ".00" : ".0") + std::to_string(World)); ++Number)
			{
				const TResult<FPlayWorld> Loaded = LoadPlayWorld(Game.Folder, Game.Tables, World, Number);
				REQUIRE(Loaded);
				const FLevel& Level = Loaded.Value().Level;
				const auto Event = std::ranges::find_if(Level.Events, [&](const FEvent& Each) { return Each.Sound != 0 && Each.Sound <= SoundCount && Level.SoundNames[Each.Sound - std::size_t{1}] == Name; });
				if (Event != Level.Events.end())
				{
					return {World, Number, static_cast<uint8>(Event - Level.Events.begin())};
				}
			}
		}
		FAIL("no level has such a thing");
		return {};
	}

	/** How loud a sound is where it is loudest for a fifth of a second. */
	double LoudnessOf(const std::vector<int16>& Sound)
	{
		constexpr std::size_t Part = IGameShell::SoundRate / 5 * 2;
		constexpr std::size_t Hop = Part / 8;
		double Most = 0.0;
		for (std::size_t From = 0; From + Part <= Sound.size(); From += Hop)
		{
			double Sum = 0.0;
			for (std::size_t Index = From; Index < From + Part; ++Index)
			{
				Sum += static_cast<double>(Sound[Index]) * Sound[Index];
			}
			Most = std::max(Most, std::sqrt(Sum / Part));
		}
		return Most;
	}

	/** One of a level's sounds as the first game plays it. */
	double LoudnessInFirstGame(const Tests::FJazz1Game& Game, const FWhere& Where, std::string_view Name)
	{
		const TResult<FPlayWorld> World = LoadPlayWorld(Game.Folder, Game.Tables, Where.World, Where.Number);
		REQUIRE(World);
		const FLevel& Level = World.Value().Level;
		TResult<FSoundSet> Sounds = LoadSounds(Game.Folder, Level, 0);
		REQUIRE(Sounds);
		FSoundBoard Board(FMixing::Clean(IGameShell::SoundRate));
		Board.SetSounds(std::make_shared<FSoundSet>(std::move(Sounds.Value())));
		Board.SetEffectVolume(static_cast<uint8>(Volume));
		Board.StartEffect(static_cast<uint8>(std::ranges::find(Level.SoundNames, Name) - Level.SoundNames.begin() + 1));
		std::vector<int16> Sound(IGameShell::SoundRate * 2);
		Board.Render(Sound);
		return LoudnessOf(Sound);
	}

	struct FHeard
	{
		std::set<std::string> OfJazz;
		double LoudnessOfGuest = 0.0;
	};

	FHeard Listen(const Tests::FJazz1Game& Game, EHero Hero, EPlayStyle Style, EDoes Does, const FWhere& Where)
	{
		constexpr int32 Before = 200;
		const std::shared_ptr<IGuest> Guest = Hero == EHero::Jazz ? nullptr : Tests::OpenAny(Hero, Style);
		FGuestLevel Visit(Game, Where.World, Where.Number, Guest);
		FPlayState& State = *Visit.State;
		Visit.StepAlone(0, Before);
		if (Guest != nullptr)
		{
			Guest->SetVolume(Volume);
			std::vector<int16> Earlier(IGameShell::SoundRate * 2);
			Guest->AddSound(Earlier);
		}
		if (Does != EDoes::Leaps)
		{
			State.Player.SafeTime = 0;
			State.Player.Bird = Does == EDoes::TouchesFoeWithBird ? int16{1000} : int16{0};
			State.ObjectUsed.fill(0);
			State.ObjectUsed[0] = 1;
			FObject& Object = State.Objects[0];
			Object = {};
			static_cast<FEvent&>(Object) = State.Events[Where.Event];
			Object.X = Object.HomeX = static_cast<int16>(State.Player.Column + 2);
			Object.HomeY = State.Player.Y;
			Object.Y = static_cast<int16>(Object.HomeY + TileSize - Visit.World.Value().Level.Animations[Object.AnimationLeft].Height);
			Object.TileX = static_cast<uint8>(Object.X / 8);
			Object.TileY = static_cast<uint8>(Object.Y / TileSize);
		}
		FHeard Heard;
		std::vector<int16> Sound;
		for (int32 Count = 0; Count < 100; ++Count)
		{
			Visit.Step(Does == EDoes::Leaps ? PlayKey::Jump : 0);
			for (const FSoundStart& Start : std::span(Visit.Output->Sounds).first(static_cast<std::size_t>(Visit.Output->SoundCount)))
			{
				const std::string& Name = Visit.World.Value().Level.SoundNames[Start.Sound - std::size_t{1}];
				if (Name == "OW" || Name == "YUM1" || Name == "YEAHOO" || Name == "JUMPA11")
				{
					Heard.OfJazz.insert(Name);
				}
			}
			if (Guest != nullptr)
			{
				std::vector<int16> OfStep(SamplesInStep);
				Guest->AddSound(OfStep);
				std::ranges::copy(OfStep, std::back_inserter(Sound));
			}
		}
		Heard.LoudnessOfGuest = LoudnessOf(Sound);
		return Heard;
	}
}

TEST_CASE("Jazz's voice is heard of nobody else, and theirs is as loud", "[Jazz1][Jazz2][Guests]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	CARROTUS_REQUIRE_EDITION(SecondFolder, EEdition::Jazz2);
	const Tests::FJazz1Game Game = Tests::OpenJazz1(EEdition::Jazz1);
	struct FWord
	{
		EDoes Does;
		std::string OfJazz;
		FWhere Where;
	};
	const FWord Words[] = {{EDoes::TouchesFoe, "OW", {}}, {EDoes::TouchesFoeWithBird, "OW", {}}, {EDoes::TakesThing, "YUM1", FindSound(Game, "YUM1")},
		{EDoes::TakesThing, "YEAHOO", FindSound(Game, "YEAHOO")}, {EDoes::Leaps, "JUMPA11", {}}};
	for (const FWord& Word : Words)
	{
		const std::set<std::string> OnlyIt{Word.OfJazz};
		CAPTURE(static_cast<int32>(Word.Does), Word.OfJazz, Word.Where.World, Word.Where.Number);
		CHECK(Listen(Game, EHero::Jazz, EPlayStyle::FirstGame, Word.Does, Word.Where).OfJazz == OnlyIt);
		const double Loudness = LoudnessInFirstGame(Game, Word.Where, Word.OfJazz);
		for (const EHero Hero : SecondHeroes)
		{
			for (const EPlayStyle Style : {EPlayStyle::FirstGame, EPlayStyle::SecondGame})
			{
				CAPTURE(static_cast<int32>(Hero), static_cast<int32>(Style));
				const FHeard Heard = Listen(Game, Hero, Style, Word.Does, Word.Where);
				// Jazz is Jazz in both games, and the second has no cheer of his.
				const bool bCheersAsJazz = Hero == EHero::SecondJazz && Word.OfJazz == "YEAHOO";
				CHECK(Heard.OfJazz == (bCheersAsJazz ? OnlyIt : std::set<std::string>{}));
				if (!bCheersAsJazz)
				{
					CHECK(Heard.LoudnessOfGuest > Loudness * 0.4);
					CHECK(Heard.LoudnessOfGuest < Loudness * 2.0);
				}
			}
		}
	}
}

TEST_CASE("Who jumps is as loud as Jazz in the game as it runs", "[Jazz1][Jazz2][Guests][Shell]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	CARROTUS_REQUIRE_EDITION(SecondFolder, EEdition::Jazz2);
	const auto LoudnessOfJumps = [](EHero Hero)
	{
		Tests::FMadeUpHost Host;
		Host.Lent = {*Tests::PlayerGames().Find(EEdition::Jazz2)};
		Host.Chosen.Sound.MusicVolume = 0;
		Host.Chosen.Sound.EffectVolume = Volume;
		Tests::FShellRun Run = Tests::FirstShell::Open(EEdition::Jazz1, Host, FStartAt{0, 1, EDifficulty::Easy, Hero});
		REQUIRE(Tests::FirstShell::WaitFor(Run, [&Run] { return Run.Game->IsPlaying(); }));
		Run.Step(200);
		std::vector<int16> Earlier(IGameShell::SoundRate * 2);
		Run.Game->RenderSound(Earlier);
		std::vector<int16> Sound;
		for (int32 Count = 0; Count < 400; ++Count)
		{
			if (Count % 100 == 0)
			{
				Run.Tap("LeftAlt", 0);
			}
			Run.Step();
			std::vector<int16> OfStep(SamplesInStep);
			Run.Game->RenderSound(OfStep);
			std::ranges::copy(OfStep, std::back_inserter(Sound));
		}
		return LoudnessOf(Sound);
	};
	const double OfJazz = LoudnessOfJumps(EHero::Jazz);
	CHECK(OfJazz > 1000.0);
	for (const EHero Hero : SecondHeroes)
	{
		CAPTURE(static_cast<int32>(Hero));
		const double OfGuest = LoudnessOfJumps(Hero);
		CHECK(OfGuest > OfJazz * 0.4);
		CHECK(OfGuest < OfJazz * 2.0);
	}
}

TEST_CASE("In a bonus stage everybody leaps with a sound of their own", "[Jazz1][Jazz2][Guests][Shell]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	CARROTUS_REQUIRE_EDITION(SecondFolder, EEdition::Jazz2);
	// The first fifth of a second from where it begins, without music.
	const auto LeapOf = [&Folder](EHero Hero)
	{
		Tests::FMadeUpHost Host;
		Host.Lent = {*Tests::PlayerGames().Find(EEdition::Jazz2)};
		Host.Chosen.Sound.MusicVolume = 0;
		Host.Chosen.Sound.EffectVolume = Volume;
		FStartAt Start = Tests::FirstShell::EarnsStage;
		Start.Party = Hero;
		Tests::FShellRun Run = Tests::FirstShell::Open(EEdition::Jazz1, Host, Start);
		Tests::FirstShell::EarnBonusStage(Run, Folder);
		Run.Step(150);
		std::vector<int16> Earlier(IGameShell::SoundRate * 2);
		Run.Game->RenderSound(Earlier);
		std::vector<int16> Sound;
		Run.Tap("LeftAlt", 0);
		for (int32 Count = 0; Count < 60; ++Count)
		{
			Run.Step();
			std::vector<int16> OfStep(SamplesInStep);
			Run.Game->RenderSound(OfStep);
			std::ranges::copy(OfStep, std::back_inserter(Sound));
		}
		Sound.erase(Sound.begin(), std::ranges::find_if(Sound, [](int16 Sample) { return Sample != 0; }));
		REQUIRE(Sound.size() > IGameShell::SoundRate / 5 * 2);
		Sound.resize(IGameShell::SoundRate / 5 * 2);
		return Sound;
	};
	const std::vector<int16> OfJazz = LeapOf(EHero::Jazz);
	REQUIRE(OfJazz == LeapOf(EHero::Jazz));
	for (const EHero Hero : SecondHeroes)
	{
		CAPTURE(static_cast<int32>(Hero));
		const std::vector<int16> OfGuest = LeapOf(Hero);
		CHECK(OfGuest != OfJazz);
		CHECK(LoudnessOf(OfGuest) > LoudnessOf(OfJazz) * 0.4);
		CHECK(LoudnessOf(OfGuest) < LoudnessOf(OfJazz) * 2.0);
	}
}
