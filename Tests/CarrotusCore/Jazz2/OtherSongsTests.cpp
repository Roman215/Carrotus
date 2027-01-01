#include "Support/Jazz2Game.h"
#include "Support/MadeUpTrackers.h"
#include "Support/SoundStages.h"
#include "Support/XorShift32.h"

#include <algorithm>
#include <array>
#include <string_view>
#include <vector>

using namespace Carrotus;
using namespace Carrotus::Jazz2;

namespace
{
	constexpr std::size_t SongBlocks = 3000;
	constexpr std::size_t MadeUpBlocks = 600;

	struct FPlayedSong
	{
		std::string_view Name;
		std::string_view Digest;
	};

	struct FMadeUpSong
	{
		Tests::ETracker Kind;
		uint32 Seed;
		std::string_view Digest;
	};

	/** The original's values, made by the oracle, of the songs of other kinds that some levels ask for. */
	constexpr std::array SongsOfOtherKinds = std::to_array<FPlayedSong>({
		{"70's grove.mod", "498f7e36fce24df11c87be5b76bf9bc9fa49baf6"},
		{"City1g.it", "4b948d332ad2cd971ffe545c2d7904c852f9c762"},
		{"Easter.it", "86c1e9107ac6e6d6fe0de759815802718c272543"},
		{"Funck-2.mod", "6732c69d752568eeec84ab847059dc920684310c"},
		{"Grabbag.it", "fab8e80b7e4eb75a014a092adee7be288f45f78b"},
		{"Haunted.it", "446c085e8923533c65525e3bcfd00eb31fc8d5c8"},
		{"M16a.mod", "ce53fb554910bd049491c6852b0ef3154bc18db5"},
		{"Metal.mod", "bd00d097c22c21981c819bda0a0b74cb9f1e8bd0"},
		{"Song14.s3m", "c2b9bd90dd9bd81119853a90926ee68420da25de"},
		{"Xmas2.s3m", "5cba576d85695fe47224d19bdc8b7b9f53161354"},
	});

	/** The original's values, made by the oracle, of songs of the kinds that no level has. */
	constexpr std::array MadeUpSongs = std::to_array<FMadeUpSong>({
		{Tests::ETracker::Multi, 1, "d6824e3e90c47690bb8caf9181cb62480829eeaf"},
		{Tests::ETracker::Multi, 2, "f88ddd84ff02f86c5bfef4edd86ee255c7037092"},
		{Tests::ETracker::Multi, 3, "21adb92928f1c721d21da04fd7b75b5451eccb09"},
		{Tests::ETracker::Multi, 4, "b596704ea14dd6d7866e8f3bd3414d38baf181b1"},
		{Tests::ETracker::Multi, 5, "8727a3d3ca860f8222aa2e354cf19012a8dfcb46"},
		{Tests::ETracker::Composer, 1, "e70324c4d9f8210af45fd6108a56de192f384dbb"},
		{Tests::ETracker::Composer, 2, "cc8eaa43b68720847a27f184746cc5828edc39b0"},
		{Tests::ETracker::Composer, 3, "d978de13db98171f0c6b1065f3870c1382b3e98b"},
		{Tests::ETracker::Composer, 4, "6560548178b30f57fcf15612aa34eb48a29e33ca"},
		{Tests::ETracker::Composer, 5, "8a7fe2a2b06f9fc968fb0e38cce9737db8744707"},
		{Tests::ETracker::OldScream, 1, "7e8dfe5cf305406cd8f571bed2a611637ccf5077"},
		{Tests::ETracker::OldScream, 2, "d858f2920f1da44bf1886e243345a3fae319a67f"},
		{Tests::ETracker::OldScream, 3, "815b8d226788b545487821ec273812ce5518c3c3"},
		{Tests::ETracker::OldScream, 4, "8c70148651fb25021c95032e006b73ca2f7fc14e"},
		{Tests::ETracker::OldScream, 5, "2ed50bfbb1cdd751eddb35fd5522b8d02df04dfb"},
		{Tests::ETracker::Farandole, 1, "57dac7546113704872bd4a36de1b742b7142e75a"},
		{Tests::ETracker::Farandole, 2, "12adc811053e04193d31466ddeaa5bb0413f55f3"},
		{Tests::ETracker::Farandole, 3, "178a88bbaed09c127f51ae88d74c4a3eaa17e483"},
		{Tests::ETracker::Farandole, 4, "ee52dfc5a9ee062fc14b43fcf441920d02f81d5a"},
		{Tests::ETracker::Farandole, 5, "5e7268763bf36b60e368ff9aeb29047bac779cb9"},
		{Tests::ETracker::Poly, 1, "99b8fec26cfdf19f049025ff544705f2b3777e3a"},
		{Tests::ETracker::Poly, 2, "cb21a235903697de6363e7a92de11a9269efc7c3"},
		{Tests::ETracker::Poly, 3, "1ef79fa9323ae1a4e7078a794b91c98696c17ba5"},
		{Tests::ETracker::Poly, 4, "4ddc7e533f31d2f46e43a634bf8641c11dbb5b5d"},
		{Tests::ETracker::Poly, 5, "9883f71ec56b68cd709708a71dfc8e197a7fee83"},
		{Tests::ETracker::Ultra, 1, "72cc64873166b227caa2af064566757b93beef24"},
		{Tests::ETracker::Ultra, 2, "f4808a34e408a03ffdf8e72bfe2b174def10a885"},
		{Tests::ETracker::Ultra, 3, "c1e008ab9049b21e3bb8950ead155969ea72fa55"},
		{Tests::ETracker::Ultra, 4, "c55fc6ca8d863d0062030a9866854d44bc5ac799"},
		{Tests::ETracker::Ultra, 5, "25d5e5410cb5987d80b2baf4d762af3dbfd06a69"},
		{Tests::ETracker::Fast, 1, "7500f12a8b494b27e047884e78006e9c0204a1ef"},
		{Tests::ETracker::Fast, 2, "6f818f1ce6a4763737d1245be46cd5d3c543e3e4"},
		{Tests::ETracker::Fast, 3, "763420d790953b50013c45685de51fc162c2a974"},
		{Tests::ETracker::Fast, 4, "1865c35626cdb6c235561757cedf808d46050b63"},
		{Tests::ETracker::Fast, 5, "3ea551acb7ecd488584ef9ca28055c02d2e90d92"},
	});

	/** Half of a song is refused. With bytes changed it may be read, and then plays without leaving what it has. */
	void CheckDamaged(const std::vector<uint8>& Whole, const FAmigaTuning& Tuning, Tests::FXorShift32& Dice)
	{
		constexpr int32 Tries = 12;
		constexpr uint32 BytesChanged = 12;
		constexpr std::size_t Blocks = 25;
		CHECK_FALSE(ReadModule(std::span(Whole).first(Whole.size() / 2), Tuning));
		for (int32 Try = 0; Try < Tries; ++Try)
		{
			std::vector<uint8> Bytes = Whole;
			for (uint32 Change = 0; Change < BytesChanged; ++Change)
			{
				// What matters most stands in front.
				const uint32 Size = static_cast<uint32>(Bytes.size());
				const uint32 Range = Change % 2 == 0 ? std::min(Size, 0x800u) : Size;
				Bytes[Dice.Below(Range)] = static_cast<uint8>(Dice.Below(256));
			}
			if (TResult<FModule> Module = ReadModule(Bytes, Tuning))
			{
				CHECK(std::ranges::none_of(Module->Patterns, [](const FModulePattern& Pattern) { return !Pattern.RowStarts.empty() && Pattern.RowCount() == 0; }));
				Tests::SongDigest(std::make_shared<const FModule>(std::move(Module.Value())), Blocks);
			}
		}
	}
}

TEST_CASE("The second game's songs of other kinds sound as the original plays them", "[Jazz2][Oracle]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	const FAmigaTuning Tuning = Tests::OpenJazz2(EEdition::Jazz2).Tables.AmigaTuning;
	for (const FPlayedSong& Played : SongsOfOtherKinds)
	{
		CAPTURE(Played.Name);
		CHECK(Tests::SongDigest(Tests::LoadSong(Folder, Played.Name, Tuning), SongBlocks) == Played.Digest);
	}
}

TEST_CASE("Songs of the kinds no level of the second game has sound as the original plays them", "[Jazz2][Oracle]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	const FAmigaTuning Tuning = Tests::OpenJazz2(EEdition::Jazz2).Tables.AmigaTuning;
	for (const FMadeUpSong& Made : MadeUpSongs)
	{
		CAPTURE(static_cast<int32>(Made.Kind), Made.Seed);
		CHECK(Tests::SongDigest(Tests::LoadModule(Tests::MakeUpTrackerSong(Made.Kind, Made.Seed), Tuning), MadeUpBlocks) == Made.Digest);
	}
}

TEST_CASE("Damaged songs of other kinds are refused or played, but lead nowhere", "[Jazz2]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	const FAmigaTuning Tuning = Tests::OpenJazz2(EEdition::Jazz2).Tables.AmigaTuning;
	Tests::FXorShift32 Dice(1);
	for (const FPlayedSong& Played : SongsOfOtherKinds)
	{
		CAPTURE(Played.Name);
		const TResult<std::vector<uint8>> Whole = Folder.Read(std::string(Played.Name));
		REQUIRE(Whole);
		CheckDamaged(Whole.Value(), Tuning, Dice);
	}
	for (const FMadeUpSong& Made : MadeUpSongs)
	{
		CAPTURE(static_cast<int32>(Made.Kind), Made.Seed);
		CheckDamaged(Tests::MakeUpTrackerSong(Made.Kind, Made.Seed), Tuning, Dice);
	}
}
