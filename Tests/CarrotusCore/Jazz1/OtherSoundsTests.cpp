#include "Jazz1/Formats/Planet.h"
#include "Jazz1/Menus/MenuArt.h"
#include "Jazz1/Sound/SoundBoard.h"
#include "Jazz1/Sound/SoundFiles.h"
#include "Jazz2/Sound/ModuleSong.h"
#include "Mods/ModFiles.h"
#include "Mods/OtherSounds.h"
#include "Sound/Wave.h"

#include "Support/Jazz2Game.h"
#include "Support/MadeUpTrackers.h"
#include "Support/PlayerGames.h"
#include "Support/ScratchFolder.h"

#include <catch_amalgamated.hpp>

#include <algorithm>
#include <array>
#include <cmath>

using namespace Carrotus;
using namespace Carrotus::Jazz1;

namespace
{
	std::string Text(const std::vector<uint8>& Bytes) { return {Bytes.begin(), Bytes.end()}; }

	FGameFolder With(const Tests::FScratchFolder& Files)
	{
		return FGameFolder(Tests::PlayerGames().Find(EEdition::Jazz1)->Folder(), Mods::FModFiles::Gather(std::array{Files.Path}));
	}

	std::vector<FLevel> LevelsOf(const FGameFolder& Folder)
	{
		std::vector<FLevel> Levels;
		for (int32 World = 0; World < 100; ++World)
		{
			for (int32 Number = 0; Number < 10; ++Number)
			{
				const std::string File = "LEVEL" + std::to_string(Number) + (World < 10 ? ".00" : ".0") + std::to_string(World);
				// A few files are left over from before the game was done, and nothing reads them.
				if (TResult<FLevel> Level = Folder.Has(File) ? ReadLevel(Folder.Read(File).Value(), Number, World) : TResult<FLevel>(FError{}))
				{
					Levels.push_back(std::move(Level.Value()));
				}
			}
		}
		REQUIRE(Levels.size() > 50);
		return Levels;
	}

	/** A file of a sound as the export writes it, played so many times as fast. */
	std::string FileOf(const FWave& Own, uint32 Faster)
	{
		Sound::FWave Wave;
		Wave.Rate = Own.Rate * Faster;
		std::ranges::transform(Own.Samples, std::back_inserter(Wave.Values), [](int8 Value) { return static_cast<int16>(Value * 0x100); });
		return Text(Sound::WriteWave(Wave));
	}
}

TEST_CASE("Sounds of the first game that are files are played as fast as each level plays its own", "[Jazz1][Mods]")
{
	constexpr std::string_view Changed = "BOOM";
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	const Tests::FScratchFolder Files("OtherSounds");
	for (const auto& [Name, Own] : LoadAllSounds(Folder))
	{
		if (!Own.Samples.empty())
		{
			Files.Write("sounds/" + Mods::SoundFileName(Name) + ".wav", FileOf(Own, Name == Changed ? 2 : 1));
		}
	}
	const FGameFolder Other = With(Files);
	std::map<uint32, int32> RatesOfChanged;
	for (const FLevel& Level : LevelsOf(Folder))
	{
		CAPTURE(Level.Music);
		const TResult<FSoundSet> Own = LoadSounds(Folder, Level, 0, true);
		const TResult<FSoundSet> Now = LoadSounds(Other, Level, 0, true);
		REQUIRE(Own);
		REQUIRE(Now);
		for (std::size_t Index = 0; Index < FSoundSet::Count; ++Index)
		{
			CAPTURE(Level.SoundNames[Index]);
			const FWave& Was = Own->Waves[Index];
			const FWave& Is = Now->Waves[Index];
			const bool bIsChanged = Level.SoundNames[Index] == Changed;
			CHECK(Is.Samples == Was.Samples);
			CHECK(Is.Volume == Was.Volume);
			CHECK(Is.Rate == Was.Rate * (bIsChanged ? 2 : 1));
			CHECK(Is.Fine.size() == Is.Samples.size());
			RatesOfChanged[Is.Rate] += bIsChanged ? 1 : 0;
		}
	}
	std::erase_if(RatesOfChanged, [](const auto& Each) { return Each.second == 0; });
	CHECK(RatesOfChanged.size() > 1);
	CHECK(Other.Mods()->Notes().empty());
}

TEST_CASE("Songs and words of files stand in for the first game's", "[Jazz1][Mods]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	const Tests::FScratchFolder Files("OtherSongs");
	Sound::FWave Wave;
	Wave.Rate = 44100;
	Wave.Sides = 2;
	for (int16 Value = 0; Value < 20000; ++Value)
	{
		Wave.Values.push_back(Value % 2 == 0 ? Value : static_cast<int16>(-Value));
	}
	Files.Write("music/song0.wav", Text(Sound::WriteWave(Wave)));
	Files.Write("music/song1.669", Text(Tests::MakeUpTrackerSong(Tests::ETracker::Composer, 1)));
	Files.Write("music/song2.psm", Text(Folder.Read("SONG3.PSM").Value()));
	Files.Write("music/song4.wav", "no song");
	Files.Write("words/menus.txt", "scores.title = \"The Best\"\n");
	Files.Write("words/planets.txt", "000 = Somewhere\n");
	const FGameFolder Other = With(Files);

	TResult<FSong> Recorded = LoadSong(Other, "song0");
	REQUIRE(Recorded);
	REQUIRE(Recorded->Instead != nullptr);
	// Turned up all the way a recording is heard as it is.
	FSoundBoard Board(FMixing::Clean(44100));
	Board.SetMusicVolume(0xff);
	Board.SetSong(std::make_shared<const FSong>(std::move(Recorded.Value())));
	Board.StartSong();
	std::vector<int16> Heard(Wave.Values.size());
	Board.Render(Heard);
	CHECK(std::ranges::equal(Heard, Wave.Values, [](int16 One, int16 Two) { return std::abs(One - Two) <= 1; }));
	// Fast feet have nothing to hold on to in a recording.
	Board.SetPace(EMusicPace::Fast, true);
	Board.Render(Heard);
	CHECK(std::ranges::equal(Heard, Wave.Values, [](int16 One, int16 Two) { return std::abs(One - Two) <= 1; }));

	const TResult<FSong> Module = LoadSong(Other, "SONG1");
	REQUIRE(Module);
	REQUIRE(Module->Instead != nullptr);
	std::vector<int16> Tones(44100);
	const std::unique_ptr<Sound::ISongPlay> Play = Module->Instead->Play(44100, true);
	for (int32 Seconds = 0; Seconds < 10 && std::ranges::all_of(Tones, [](int16 Value) { return Value == 0; }); ++Seconds)
	{
		Play->Next(Tones);
	}
	CHECK(std::ranges::any_of(Tones, [](int16 Value) { return Value != 0; }));

	const TResult<FSong> Swapped = LoadSong(Other, "SONG2");
	const TResult<FSong> Third = LoadSong(Folder, "SONG3");
	REQUIRE(Swapped);
	REQUIRE(Third);
	CHECK(Swapped->Instead == nullptr);
	CHECK(Swapped->Patterns.size() == Third->Patterns.size());
	// What cannot be used is told, and the game's own is heard.
	const TResult<FSong> Own = LoadSong(Other, "SONG4");
	REQUIRE(Own);
	CHECK(Own->Instead == nullptr);
	REQUIRE(Other.Mods()->Notes().size() == 1);
	CHECK(Other.Mods()->Notes()[0].find("song4.wav") != std::string::npos);

	const std::vector<uint8> Program = Folder.Read("FILE0001.EXE").Value();
	const TResult<FMenuArt> Art = LoadMenuArt(Other, Program);
	const TResult<FMenuArt> OwnArt = LoadMenuArt(Folder, Program);
	REQUIRE(Art);
	REQUIRE(OwnArt);
	CHECK(Art->Words.ScoresTitle == "The Best");
	CHECK(Art->Words.ScoresName == OwnArt->Words.ScoresName);
	CHECK(LoadPlanet(Other, 0)->Name == "Somewhere");
	CHECK(LoadPlanet(Other, 1)->Name == LoadPlanet(Folder, 1)->Name);
}

TEST_CASE("Modules from the Amiga are tuned in the first game as in the second", "[Jazz2][Mods]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	(void)Folder;
	const Jazz2::FAmigaTuning Game = Tests::OpenJazz2(EEdition::Jazz2).Tables.AmigaTuning;
	const Jazz2::FAmigaTuning Usual = Jazz2::UsualAmigaTuning();
	const auto NoteOf = [](const Jazz2::FAmigaTuning& Tuning, uint16 Period) {
		return std::ranges::find_if(Tuning.Periods, [Period](uint16 Each) { return Each <= Period; }) - Tuning.Periods.begin();
	};
	// The files have no room for a longer wave.
	constexpr uint16 Longest = 4095;
	for (const uint16 Period : Game.Periods)
	{
		CAPTURE(Period);
		CHECK((Period == Longest || NoteOf(Usual, Period) == NoteOf(Game, Period)));
	}
	for (std::size_t Number = 0; Number < Game.Rates.size(); ++Number)
	{
		CAPTURE(Number);
		CHECK(std::abs(Game.Rates[Number] - Usual.Rates[Number]) <= Game.Rates[Number] / 100);
	}
}
