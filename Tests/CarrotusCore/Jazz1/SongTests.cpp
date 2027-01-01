#include "Jazz1/Sound/SoundBoard.h"
#include "Support/MadeUpSong.h"
#include "Support/PlayerGames.h"
#include "Support/XorShift32.h"

#include <algorithm>
#include <cmath>
#include <memory>
#include <numbers>

using namespace Carrotus;
using namespace Carrotus::Jazz1;

namespace
{
	/** Numbers like the game's, for songs made up without its files. */
	FSongTables MakeTables()
	{
		FSongTables Tables;
		for (std::size_t Index = 0; Index < Tables.Periods.size(); ++Index)
		{
			Tables.Periods[Index] = static_cast<uint16>(std::lround(1712.0 / std::exp2(static_cast<double>(Index) / 12.0)));
			Tables.TunedRates[Index] = static_cast<uint16>(8000 + Index * 60);
		}
		for (std::size_t Index = 0; Index < Tables.Wave.size(); ++Index)
		{
			Tables.Wave[Index] = static_cast<uint8>(std::lround(255.0 * std::sin(std::numbers::pi * static_cast<double>(Index) / 32.0)));
		}
		return Tables;
	}

	/** A board with one effect, a tone, and a song made up. */
	FSoundBoard MakeBoard(const FMixing& Mixing, uint32 SongSeed)
	{
		constexpr double Cycle = 50.0;
		FSoundSet Sounds;
		FWave& Tone = Sounds.Waves[0];
		Tone.Rate = 11025;
		Tone.Volume = 127;
		for (int32 Index = 0; Index < 6000; ++Index)
		{
			Tone.Samples.push_back(static_cast<int8>(std::lround(100.0 * std::sin(2.0 * std::numbers::pi * Index / Cycle))));
		}
		FSoundBoard Board(Mixing);
		Board.SetSounds(std::make_shared<const FSoundSet>(std::move(Sounds)));
		TResult<FSong> Song = ReadSong(Tests::MakeUpSong(SongSeed), MakeTables());
		REQUIRE(Song);
		Board.SetSong(std::make_shared<const FSong>(std::move(Song.Value())));
		return Board;
	}

	/** One side's part of what the board makes. */
	std::vector<double> RenderSide(FSoundBoard& Board, std::size_t Frames, std::size_t Side)
	{
		std::vector<int16> Samples(Frames * 2);
		Board.Render(Samples);
		std::vector<double> Result(Frames);
		for (std::size_t Frame = 0; Frame < Frames; ++Frame)
		{
			Result[Frame] = Samples[Frame * 2 + Side];
		}
		return Result;
	}

	/** How much of a tone is in a sound: the height of its wave, and the loudness of all that is beside it. */
	struct FTone
	{
		double Height = 0.0;
		double Rest = 0.0;
	};

	FTone FindTone(const std::vector<double>& Samples, double Cycle)
	{
		double Sine = 0.0;
		double Cosine = 0.0;
		double Mean = 0.0;
		const double Count = static_cast<double>(Samples.size());
		for (std::size_t Index = 0; Index < Samples.size(); ++Index)
		{
			const double Angle = 2.0 * std::numbers::pi * static_cast<double>(Index) / Cycle;
			Sine += Samples[Index] * std::sin(Angle) * 2.0 / Count;
			Cosine += Samples[Index] * std::cos(Angle) * 2.0 / Count;
			Mean += Samples[Index] / Count;
		}
		double Rest = 0.0;
		for (std::size_t Index = 0; Index < Samples.size(); ++Index)
		{
			const double Angle = 2.0 * std::numbers::pi * static_cast<double>(Index) / Cycle;
			const double Beside = Samples[Index] - Mean - Sine * std::sin(Angle) - Cosine * std::cos(Angle);
			Rest += Beside * Beside / Count;
		}
		return {std::hypot(Sine, Cosine), std::sqrt(Rest)};
	}

	void CheckSongs(const FGameFolder& Folder, std::size_t Count)
	{
		const std::vector<std::string> Names = Folder.Names(".psm");
		CHECK(Names.size() == Count);
		for (const std::string& Name : Names)
		{
			CAPTURE(Name);
			const TResult<FSong> Song = LoadSong(Folder, Name);
			REQUIRE(Song);
			CHECK(Song.Value().ChannelCount >= 4);
			CHECK(Song.Value().ChannelCount <= FSong::UsualVoices);
			CHECK(Song.Value().Voices == (Name == "menusng.psm" ? 12 : FSong::UsualVoices));
		}
	}
}

TEST_CASE("Every song of Jazz Jackrabbit can be read", "[Jazz1]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	CheckSongs(Folder, 35);
}

TEST_CASE("Every song of Holiday Hare 95 can be read", "[Jazz1]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::HolidayHare95);
	CheckSongs(Folder, 5);
}

TEST_CASE("A song that is not there or damaged is refused with a reason", "[Jazz1]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	CHECK_FALSE(LoadSong(Folder, "nosuch"));
	CHECK(LoadSong(Folder, "song0"));

	const std::vector<uint8> Nothing(100, 0);
	const TResult<FSong> Song = ReadSong(Nothing, MakeTables());
	REQUIRE_FALSE(Song);
	CHECK(Song.Error().Message == "not a song");
	CHECK_FALSE(ReadSongTables(Nothing));
	CHECK_FALSE(ReadSoundList(Nothing));
}

TEST_CASE("No damage to a song breaks its reader or its player", "[Jazz1]")
{
	const FSongTables Tables = MakeTables();
	const std::vector<uint8> Whole = Tests::MakeUpSong(1);
	Tests::FXorShift32 Dice(1);
	std::vector<int16> Samples(20000);
	// The boards go on from song to song, so that whatever stays of one meets the next.
	std::array Boards{MakeBoard({}, 1), MakeBoard(FMixing::Clean(48000), 1)};
	int32 Played = 0;
	for (int32 Try = 0; Try < 400; ++Try)
	{
		std::vector<uint8> Damaged = Whole;
		for (uint32 Count = 1 + Dice.Below(6); Count > 0; --Count)
		{
			const uint32 Place = Dice.Below(static_cast<uint32>(Damaged.size()));
			Damaged[Place] = static_cast<uint8>(Dice.Below(256));
		}
		Damaged.resize(Dice.Below(4) == 0 ? Dice.Below(static_cast<uint32>(Damaged.size())) : Damaged.size());
		TResult<FSong> Song = ReadSong(Damaged, Tables);
		if (Song)
		{
			FSoundBoard& Board = Boards[Dice.Below(2)];
			Board.SetSong(std::make_shared<const FSong>(std::move(Song.Value())));
			Board.StartSong();
			Board.StartEffect(1, 60);
			Board.Render(Samples);
			++Played;
		}
	}
	CHECK(Played > 100);
}

TEST_CASE("Sound is the same however much of it is asked for at a time", "[Jazz1]")
{
	const FMixing Mixing = GENERATE(FMixing{}, FMixing::Clean(48000));
	FSoundBoard Whole = MakeBoard(Mixing, 5);
	Whole.StartSong();
	FSoundBoard Pieces = MakeBoard(Mixing, 5);
	Pieces.StartSong();
	std::vector<int16> Expected(40000);
	Whole.Render(Expected);
	std::vector<int16> Samples(Expected.size());
	std::span<int16> Left = Samples;
	Tests::FXorShift32 Dice(7);
	while (!Left.empty())
	{
		const std::size_t Count = std::min<std::size_t>(Left.size(), Dice.Below(1500));
		Pieces.Render(Left.first(Count));
		Left = Left.subspan(Count);
	}
	CHECK(Samples == Expected);
	CHECK(std::ranges::any_of(Samples, [](int16 Sample) { return Sample != 0; }));
}

TEST_CASE("The clean sound is as loud as the original's and has less beside its tones", "[Jazz1]")
{
	constexpr double ToneCycle = 100.0;
	const auto Play = [](const FMixing& Mixing) {
		FSoundBoard Board = MakeBoard(Mixing, 5);
		Board.SetEffectVolume(255);
		Board.StartEffect(1);
		return FindTone(RenderSide(Board, static_cast<std::size_t>(Mixing.Rate / 4), 0), ToneCycle * Mixing.Rate / FMixing::OriginalRate);
	};
	const FTone Original = Play({});
	const FTone Clean = Play(FMixing::Clean(48000));
	CHECK(Clean.Height > 5000.0);
	CHECK(std::abs(Clean.Height / Original.Height - 1.0) < 0.05);
	CHECK(Clean.Rest * 4.0 < Original.Rest);
}

TEST_CASE("An effect is heard where it is", "[Jazz1]")
{
	const FMixing Mixing = GENERATE(FMixing{}, FMixing::Clean(44100));
	const auto Loudness = [&](int32 Place, std::size_t Side) {
		FSoundBoard Board = MakeBoard(Mixing, 5);
		Board.StartEffect(1, Place);
		const std::vector<double> Samples = RenderSide(Board, 2000, Side);
		return *std::ranges::max_element(Samples);
	};
	CHECK(Loudness(-1, 0) > 1000.0);
	CHECK(Loudness(-1, 1) == 0.0);
	CHECK(Loudness(83, 0) == 0.0);
	CHECK(Loudness(83, 1) > 1000.0);
	CHECK(Loudness(20, 0) > Loudness(20, 1));
	CHECK(Loudness(60, 0) < Loudness(60, 1));
}

TEST_CASE("Later episodes have a few of their effects clipped, as in the original", "[Jazz1]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	FLevel Level;
	Level.SoundNames = {"BLOCK1", "ROCKET2", "JUMPA11"};
	const TResult<FSoundSet> First = LoadSounds(Folder, Level, 0);
	const TResult<FSoundSet> Second = LoadSounds(Folder, Level, 1);
	REQUIRE(First);
	REQUIRE(Second);
	CHECK(First.Value().Waves[0].Samples.size() == 961);
	CHECK(Second.Value().Waves[0].Samples.size() == 346);
	const std::span<const int8> Rocket = First.Value().Waves[1].Samples;
	CHECK(std::ranges::equal(Rocket.subspan(346), std::span<const int8>(Second.Value().Waves[1].Samples).first(Rocket.size() - 346)));
	CHECK(First.Value().Waves[2].Samples == Second.Value().Waves[2].Samples);
}

TEST_CASE("With their fix later episodes have their effects whole", "[Jazz1]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	FLevel Level;
	Level.SoundNames = {"BLOCK1", "ROCKET2", "JUMPA11"};
	const TResult<FSoundSet> First = LoadSounds(Folder, Level, 0);
	const TResult<FSoundSet> Second = LoadSounds(Folder, Level, 1, true);
	REQUIRE(First);
	REQUIRE(Second);
	for (std::size_t Sound = 0; Sound < 3; ++Sound)
	{
		CAPTURE(Sound);
		CHECK_FALSE(First.Value().Waves[Sound].Samples.empty());
		CHECK(Second.Value().Waves[Sound].Samples == First.Value().Waves[Sound].Samples);
	}
}

TEST_CASE("Fast feet leave a song at the usual tempo, and with its fix at its own", "[Jazz1]")
{
	constexpr int32 UsualRate = 50;
	constexpr int32 FastRate = 64;
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	int32 OfTheirOwn = 0;
	for (const std::string& Name : Folder.Names(".psm"))
	{
		CAPTURE(Name);
		TResult<FSong> Song = LoadSong(Folder, Name);
		REQUIRE(Song);
		FSoundBoard Board;
		Board.SetSong(std::make_shared<const FSong>(std::move(Song.Value())));
		Board.StartSong();
		std::vector<int16> Samples(4000);
		Board.Render(Samples);
		const int32 Own = Board.TicksInASecond();
		OfTheirOwn += Own != UsualRate ? 1 : 0;
		Board.SetPace(EMusicPace::Normal, true);
		CHECK(Board.TicksInASecond() == Own);
		// Taking them twice makes the song no faster, and the way back no different.
		for (const bool bKeepsTempo : {true, false})
		{
			Board.SetPace(EMusicPace::Fast, bKeepsTempo);
			Board.SetPace(EMusicPace::Fast, bKeepsTempo);
			CHECK(Board.TicksInASecond() == FastRate);
			Board.SetPace(EMusicPace::Normal, bKeepsTempo);
			CHECK(Board.TicksInASecond() == (bKeepsTempo ? Own : UsualRate));
		}
	}
	CHECK(OfTheirOwn > 0);
}

TEST_CASE("A fade-out ends, and the next start undoes it", "[Jazz1]")
{
	FSoundBoard Board = MakeBoard({}, 5);
	int32 Steps = 1;
	while (Board.FadeOut(FSoundBoard::PictureFade))
	{
		++Steps;
	}
	CHECK(Steps == FSoundBoard::UsualMusicVolume / 4);
	Board.StartSong();
	CHECK(Board.FadeOut(FSoundBoard::PictureFade));
}
