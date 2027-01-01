#include "Jazz2/Sound/SoundStage.h"
#include "Support/Jazz2Game.h"
#include "Support/MadeUpModule.h"
#include "Support/OracleDigest.h"
#include "Support/SoundStages.h"
#include "Support/XorShift32.h"

#include <algorithm>
#include <cmath>
#include <memory>

using namespace Carrotus;
using namespace Carrotus::Jazz2;

namespace
{
	constexpr std::size_t SongBlocks = 3000;
	constexpr std::size_t MadeUpBlocks = 600;
	constexpr int32 MixEvents = 80;

	struct FPlayedSong
	{
		std::string_view Name;
		std::string_view Digest;
	};

	struct FMadeUp
	{
		uint32 Seed;
		std::string_view Digest;
	};

	/** The original's values, made by the oracle. */
	constexpr std::array PlayedSongs = std::to_array<FPlayedSong>({
		{"Beach.j2b", "746f33363128198a7206ed37cba3e571e9698504"},
		{"Bonus2.j2b", "87cbf3b239424e5eb2a1bacd3b547809729ea221"},
		{"Bonus3.j2b", "a3fc7aee86300ad0848b6887e49b49812a8451c7"},
		{"Boss1.j2b", "8373a89cf6e4b9a7783ee5938206b859c2d4c6b5"},
		{"Boss2.j2b", "d4ffdbc8831321578a1bdb19b1f69443dd54869f"},
		{"Carrotus.j2b", "e011adf579c072d89bca590d414919e03dc80ae7"},
		{"Castle.j2b", "942e7ec26a6057f2ddc6b797491732a88a5e67a1"},
		{"Colony.j2b", "38c4ebbf2e6263506f34777f30e64b2af2a333fb"},
		{"Dang.j2b", "70297c91e38ed616c80b2799754b00a5e6d43632"},
		{"Diamond.j2b", "3d73459349ced09400d615cea2f9426ddb3c591a"},
		{"Ending.j2b", "2d7fe8c9d864b3569d61774003086211c74c31e4"},
		{"Fastrack.j2b", "14263ff78f29a81f33d173e58b6985357bc8c735"},
		{"Freeze.j2b", "8e0559b94c3b0bc213e0b3b394c540de0354c80f"},
		{"Funkyg.j2b", "1ac42c3047bc6856d9ee621aeaa7a9d994de7974"},
		{"Hell.j2b", "f980ddb004e62c9a6197c1b161a69373c3462505"},
		{"Intro.j2b", "b5bda0d9be6a9498dd4ebe85557163b6bf22a3d4"},
		{"Jungle.j2b", "63ab116d4bc6940ef4c7bc3fb426324a4ef71bf7"},
		{"Labrat.j2b", "822b9a5ffc383838f5b529fd7f9be2a18f1acf07"},
		{"Medivo2.j2b", "3a124a72840931f108ded0cf923007735ed37944"},
		{"Menu.j2b", "256eddbab91832688d6d82f137b28a7a1df4305e"},
		{"Order.j2b", "c8768f90320c5a42d8399d461569d17171ae8068"},
		{"Tubelec.j2b", "cac23d5984f46ddbfc622df55e1848f2a04a6d6a"},
		{"Water.j2b", "3ef9da047d4d3344d68eb3c9b96d466d0f5c9f20"},
		{"Whare.j2b", "a1082d7ac530605a32a02e92b03d59f3191df375"},
	});

	/** The original's values, made by the oracle. */
	constexpr std::array MadeUpSongs = std::to_array<FMadeUp>({
		{1, "b5c25fd301700884704ca2bf1a78680b311a2e53"},
		{2, "019dd482c2afb95db9e5859364f2590bbb49b03a"},
		{3, "6859189f6ee62c37f7a03be352ef52865e9c1cef"},
		{4, "c7ca7612b089df71d86d3e7df1e6be5e87791437"},
		{5, "f2a8a4fa882fcafc0c9d960c2ac68686bfbd3cc5"},
		{6, "1fd70393ae4b7f253232a758dd6a8b8a96fb70ab"},
		{7, "11c8b406f83cb8301fa837775027625b42f07cd4"},
		{8, "888c0ec4abeada7fe4080e2214c8b7ead020d88d"},
		{9, "32339f2c9f7c4ae501a355e817cf7551fbc37652"},
		{10, "a6505e55477a05edfb096796bdec6852df08a118"},
		{11, "ec80e035d18797a2d9d7e01ce5529f7a14c2e892"},
		{12, "295a08bfeb6c15b71647f2f907a27cd44b621115"},
		{13, "6b88503d86adf5bcbfe44295ef80c6be584004af"},
		{14, "a68529d1720e7e7810976299e6b9c520cc417aeb"},
		{15, "3d1c0210412c7fb5b72232677837a93889f165b9"},
		{16, "fdfadb826b351d51a81255c6b30fa562c4e5f08c"},
		{17, "311e6351b3cb280588e68fda022da06182b33f4f"},
		{18, "baf0e246f7de675aa3f624b7de1416525948e79a"},
		{19, "cf2723abf4573bdd00deb80960ffe17f4c41adb5"},
		{20, "181f8cfcf3d15e4ebc6c99e7a22a4c1dc2c7b7be"},
		{21, "e82e4c7848256b66a23b27ba23b9276a2bc6b4be"},
		{22, "867dde00f80cfac1d56a4c3afdd41fcdd5eebae8"},
		{23, "23008c13abb45ccaf3976a9c8287df9fb41d517e"},
		{24, "f8dd4cde77ab33f08634017a7e4801908cf4ea99"},
		{25, "d7677b106012b690a11d58b9dcec23ee77a3a4e9"},
		{26, "f8d33e67aea91dcc8ab6486a526ba06918540927"},
		{27, "7dd083d7c191edd0ba6cf91b1e1fc6a9323692d0"},
		{28, "e08d309899c2b45576872d649157603a911ce4ff"},
		{29, "252375f6ca935c505648d21f134adce16476ba92"},
		{30, "aec1b66c8a50f13bd4a850e72fa89b0f1d92db99"},
		{31, "9fdfe9b56342a304f1999b2e9c9daa24029ac83c"},
		{32, "67186ffb0f7a6ccc97b1a995e74498d363690d9c"},
		{33, "0131187b96d6e70629308b2fdddf118da33130fc"},
		{34, "1066fdd38f643972625aa0bafdf8f278856fd9d7"},
		{35, "d1e69e3a193a39a0c62afe8426d0b9e5c2fbc09e"},
		{36, "593e0fa2032b0f84f97e826f8571998010257a1e"},
		{37, "f44eb2c984a161cecfc4de8e794f0036f75d63ac"},
		{38, "4193aea5c9ed2fd2aa520dd72973e3a5a64c3b6a"},
		{39, "9ad81398480f7afd993e4b55be84d8908af8da2d"},
		{40, "223f6ce50a5669549070756a2e657cc2ce38d8d7"},
	});

	/** The original's values, made by the oracle: a song and effects, asked for at random. */
	constexpr std::array Mixes = std::to_array<FMadeUp>({
		{500, "cff26eeec603e9be2195941e3985a423ebbfd005"},
		{501, "37516988c764a65253ee2198aeb9959d1ee740a7"},
		{502, "e1a578892967b7e60c496fc0923b424fa1048d88"},
		{503, "a7c91a6fd4181ca52b235e00491308ba52edc0c0"},
		{504, "5c5057b20cef797671c29b5174aaaad1c96924f0"},
		{505, "bca9ca507f229b81e5db24e17c273a719d73403a"},
		{506, "160a62b4b7ced4d88ab975fd20de725f7cbcf57a"},
		{507, "40c9e12a9f1cbd120ce9b41a26493275c2cc282a"},
		{508, "dc09e67b7066de2e45788e1015f9ed6907604d1a"},
		{509, "626727bd1ebc0632cd594b2bc7e1f462590dc008"},
		{510, "ceed5f87db0377ea22ea0f4c8207cac3f189cfbd"},
		{511, "2868ddf496805b20befa2b1bf755f01f0fdc0b92"},
		{512, "1d1409ed641e925f600274e63242ea8980aeb6e6"},
		{513, "bf23acae65098a24fb1d4c7f368fe8c65ba75dea"},
		{514, "2c5f9e5494b7fe2c0078c0be7b931cfa9a251356"},
		{515, "c11c60a369a9e274d4f474e6904c223ab1763f37"},
		{516, "2f519eef6e1bde76327f846d5a0d741b5f7d070e"},
		{517, "e9f3ffc78bc25b5935cf91ec48438652bc4b1b85"},
		{518, "d3ea2e6f0215f6af1fd489177d9c45fd9c793a09"},
		{519, "7e26dc38f90594a01c455f3efb0a921cd31465b1"},
	});

	std::string_view AnySong(Tests::FXorShift32& Dice)
	{
		return PlayedSongs[Dice.Below(static_cast<uint32>(PlayedSongs.size()))].Name;
	}

	/** All sounds of the game by their numbers. */
	std::shared_ptr<const std::vector<FSample>> LoadSamples(const FAnimationLibrary& Library)
	{
		std::vector<FSample> Samples;
		for (int32 Number = 0; Number < Library.SetCount(); ++Number)
		{
			const TResult<std::shared_ptr<const FAnimationSet>> Read = Library.ReadSet(Number);
			REQUIRE(Read);
			const FAnimationSet& Set = *Read.Value();
			Samples.resize(std::max(Samples.size(), Set.FirstSample + Set.Samples.size()));
			std::ranges::copy(Set.Samples, Samples.begin() + static_cast<std::ptrdiff_t>(Set.FirstSample));
		}
		return std::make_shared<const std::vector<FSample>>(std::move(Samples));
	}

	/** Asks for a song and effects as a player would have them, only at random. */
	class FRandomPlay
	{
	public:
		FRandomPlay(FSoundStage& InStage, const FGameFolder& InFolder, uint32 InSoundCount, Tests::FXorShift32& InDice)
			: Stage(InStage), Folder(InFolder), SoundCount(InSoundCount), Dice(InDice)
		{
		}

		void Next()
		{
			const uint32 Kind = Dice.Below(24);
			if (Kind < 12)
			{
				Start();
			}
			else if (Kind < 16)
			{
				FSoundOrder Order{FSoundOrder::EKind::Changes, Earlier()};
				Order.Rate = AnyRate();
				Order.Volume = static_cast<int32>(Dice.Below(64));
				Order.Pan = static_cast<int32>(Dice.Below(65));
				Stage.Take(std::span(&Order, 1));
			}
			else if (Kind == 16)
			{
				const FSoundOrder Order{FSoundOrder::EKind::Stops, Earlier()};
				Stage.Take(std::span(&Order, 1));
			}
			else if (Kind == 17)
			{
				Stage.PauseSong();
			}
			else if (Kind < 20)
			{
				Stage.StartSong();
			}
			else if (Kind == 20)
			{
				Dice.Below(3) != 0 ? Stage.FadeIn() : Stage.FadeOut();
			}
			else if (Kind == 21)
			{
				const auto Music = static_cast<uint8>(Dice.Below(17) * 8);
				Stage.SetVolumes(Music, static_cast<uint8>(Dice.Below(17) * 8));
			}
			else if (Kind == 22)
			{
				Stage.SendSongBack();
			}
			else if (Dice.Below(3) == 0)
			{
				Stage.PauseSong();
				Stage.SetSong(Tests::LoadSong(Folder, AnySong(Dice)));
				Stage.StartSong();
			}
		}

	private:
		int32 Earlier() { return std::max(Orders - static_cast<int32>(Dice.Below(12)), 1); }
		int32 AnyRate() { return Dice.Below(3) == 0 ? 4000 + static_cast<int32>(Dice.Below(30000)) : 0; }

		void Start()
		{
			constexpr int32 Everywhere = 255;
			FSoundOrder Order{FSoundOrder::EKind::Starts, ++Orders};
			Order.Sample = static_cast<int32>(Dice.Below(SoundCount));
			Order.Rate = AnyRate();
			Order.Volume = Dice.Below(8) == 0 ? Everywhere : 1 + static_cast<int32>(Dice.Below(63));
			Order.Pan = static_cast<int32>(Dice.Below(65));
			Stage.Take(std::span(&Order, 1));
		}

		FSoundStage& Stage;
		const FGameFolder& Folder;
		uint32 SoundCount = 0;
		Tests::FXorShift32& Dice;
		int32 Orders = 0;
	};

	std::vector<int16> Rendered(FSoundStage& Stage, std::size_t Frames, std::size_t AtOnce)
	{
		std::vector<int16> Samples(Frames * 2);
		for (std::size_t Done = 0; Done < Samples.size(); Done += AtOnce * 2)
		{
			Stage.Render(std::span(Samples).subspan(Done, std::min(AtOnce * 2, Samples.size() - Done)));
		}
		return Samples;
	}

	double Loudness(std::span<const int16> Samples)
	{
		double Sum = 0;
		for (const int16 Sample : Samples)
		{
			Sum += static_cast<double>(Sample) * Sample;
		}
		return std::sqrt(Sum / static_cast<double>(Samples.size()));
	}
}

TEST_CASE("Every song of the second game sounds as the original plays it, sample for sample", "[Jazz2][Oracle]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	for (const FPlayedSong& Played : PlayedSongs)
	{
		CAPTURE(Played.Name);
		CHECK(Tests::SongDigest(Tests::LoadSong(Folder, Played.Name), SongBlocks) == Played.Digest);
	}
}

TEST_CASE("What the second game's own songs leave unused sounds as the original plays it", "[Jazz2][Oracle]")
{
	for (const FMadeUp& Made : MadeUpSongs)
	{
		CAPTURE(Made.Seed);
		CHECK(Tests::SongDigest(Tests::LoadModule(Tests::MakeUpModule(Made.Seed)), MadeUpBlocks) == Made.Digest);
	}
}

TEST_CASE("Songs and effects of the second game mix as the original's do", "[Jazz2][Oracle]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	const Tests::FJazz2Game Game = Tests::OpenJazz2(EEdition::Jazz2);
	const std::shared_ptr<const std::vector<FSample>> Samples = LoadSamples(Game.Animations);
	for (const FMadeUp& Mix : Mixes)
	{
		CAPTURE(Mix.Seed);
		Tests::FXorShift32 Dice(Mix.Seed);
		const std::unique_ptr<FSoundStage> Stage = Tests::BeginStage(Tests::LoadSong(Folder, AnySong(Dice)), Tests::AsOriginal);
		Stage->SetSamples(Samples);
		FRandomPlay Play(*Stage, Folder, static_cast<uint32>(Samples->size()), Dice);
		Tests::FOracleDigest Digest;
		// In the game, too, the first tick comes before anything is asked for.
		Tests::AddBlocks(Digest, *Stage, 1);
		for (int32 Event = 0; Event < MixEvents; ++Event)
		{
			Play.Next();
			Tests::AddBlocks(Digest, *Stage, 1 + Dice.Below(30));
		}
		CHECK(Digest.Hex() == Mix.Digest);
	}
}

TEST_CASE("The second game's clean sound is as loud as the original's and the same however it is asked for", "[Jazz2]")
{
	constexpr std::size_t Seconds = 4;
	constexpr FSoundMixing Clean;
	const std::shared_ptr<const FModule> Song = Tests::LoadModule(Tests::MakeUpModule(3));
	const std::vector<int16> Whole = Rendered(*Tests::BeginStage(Song, Clean), Seconds * Clean.Rate, Seconds * Clean.Rate);
	CHECK(Rendered(*Tests::BeginStage(Song, Clean), Seconds * Clean.Rate, 333) == Whole);

	const std::vector<int16> Original = Rendered(*Tests::BeginStage(Song, Tests::AsOriginal), Seconds * Tests::AsOriginal.Rate, 441);
	CHECK(Loudness(Whole) == Catch::Approx(Loudness(Original)).epsilon(0.15));

	const std::vector<int16> Brought = Rendered(*Tests::BeginStage(Song, {Clean.Rate, true}), Seconds * Clean.Rate, 777);
	CHECK(Loudness(Brought) == Catch::Approx(Loudness(Original)).epsilon(0.1));
}

TEST_CASE("A song of the second game goes on after a pause where it was", "[Jazz2]")
{
	const std::unique_ptr<FSoundStage> Stage = Tests::BeginStage(Tests::LoadModule(Tests::MakeUpModule(1)), Tests::AsOriginal);
	Rendered(*Stage, FSoundMixing::OriginalRate, 441);
	const FModulePlayer::FPlace Before = Stage->SongPlayer().Place();
	Stage->PauseSong();
	CHECK(Loudness(Rendered(*Stage, FSoundMixing::OriginalRate, 441)) == 0);
	CHECK_FALSE(Stage->IsSongPlaying());
	Stage->StartSong();
	CHECK(Stage->IsSongPlaying());
	CHECK(Stage->SongPlayer().Place().Entry == Before.Entry);
	CHECK(Stage->SongPlayer().Place().RowsDone == Before.RowsDone);
}

TEST_CASE("Damaged music of the second game is refused", "[Jazz2]")
{
	std::vector<uint8> Bytes = Tests::MakeUpModule(2);
	CHECK(ReadModule(Bytes));
	CHECK_FALSE(ReadModule(std::span(Bytes).first(Bytes.size() - 1)));
	CHECK_FALSE(ReadModule(std::span(Bytes).first(10)));
	CHECK_FALSE(ReadModule({}));
	Bytes[Bytes.size() / 2] ^= 1;
	CHECK_FALSE(ReadModule(Bytes));
}
