#include "Jazz1/Sound/SoundBoard.h"
#include "Support/Jazz1Game.h"
#include "Support/MadeUpSong.h"
#include "Support/OracleDigest.h"
#include "Support/XorShift32.h"

#include <algorithm>
#include <format>
#include <memory>

using namespace Carrotus;
using namespace Carrotus::Jazz1;

namespace
{
	/** What the original sends to a Sound Blaster 16, step by step of the game: 315 frames of a left and a right byte. */
	constexpr std::size_t BlockSamples = 630;
	constexpr std::size_t SongBlocks = 2100;
	constexpr std::size_t MadeUpBlocks = 1000;
	constexpr int32 MixEvents = 60;

	struct FPlayedSong
	{
		std::string_view Name;
		std::string_view Digest;
	};

	struct FMadeUpSong
	{
		uint32 Seed;
		std::string_view Digest;
	};

	/** A level's song and effects, asked for at random. */
	struct FMix
	{
		int32 World;
		int32 Number;
		int32 Episode;
		uint32 Seed;
		std::string_view Digest;
	};

	/** The original's values, made by the oracle. */
	constexpr std::array PlayedSongs = std::to_array<FPlayedSong>({
		{"BONUS.PSM", "4d80cb54242742fb7e459e699a7aebd5ce477a5a"},
		{"BOSS.PSM", "5db9310fd7e59210eb1a959796f2ddefc8c770fb"},
		{"ENDLEVEL.PSM", "dabad5a117b94d8f73a3525e499a8e40aefa7d46"},
		{"ENDSONG.PSM", "21fc6ff90906aeec2f75b8fc9be9f747059f2eb1"},
		{"MENUSNG.PSM", "9379ed4d6aa5dc80ad4109893527dbc2c6742393"},
		{"SECRET.PSM", "893585a0cf9f01576b53e571f223a582cb8f9b16"},
		{"SONG0.PSM", "5942d229bfe9eb104e9d0a16d9d331a0a83dd252"},
		{"SONG1.PSM", "52cd7093f6a5a68f9c7e3360b5801a66f75af74a"},
		{"SONG10.PSM", "c1350cace5b0e09f166c29b289f6229f243bbf83"},
		{"SONG11.PSM", "0f83bdea8955b7eccd15bb62097f14fe7fa93945"},
		{"SONG12.PSM", "b72db6999a4d23284a50a4dfa72f95b4bc3153b8"},
		{"SONG13.PSM", "d969248543ddab89f31e7b43c68c516501f9cd44"},
		{"SONG14.PSM", "9432cd058e0c146a7e59c235e3f4fc934a044f53"},
		{"SONG15.PSM", "f226466a035eb5f988f5f079a92f3343781fe3c1"},
		{"SONG16.PSM", "a05e3a52358789babe98be3fd969b1c51f6cdbb1"},
		{"SONG17.PSM", "8debc776e185ff35b3a0d46797bf5dc3b57dd5b6"},
		{"SONG2.PSM", "c4607fa9628de7a98c02a6e5fa467bf92a270608"},
		{"SONG3.PSM", "9dbdbf55ae61b47de295112644af3330f1fd217f"},
		{"SONG4.PSM", "2c5e7c70117d98219d0797f5d8173f510931ec92"},
		{"SONG5.PSM", "48ac22b92ee1aeaf6d3808a162cfa25b472e1c31"},
		{"SONG6.PSM", "5f8c705f9709035c1f6df1e88dad64d73f47569d"},
		{"SONG7.PSM", "712bf6cf9815e28ae2ead823bf455bea354118cd"},
		{"SONG8.PSM", "99415e0e1f48081c4adbbb74a90c60610b191c8d"},
		{"SONG9.PSM", "56d00c43d48ae95f4a4f9df11e75d2106cbe423f"},
		{"SONGCD0.PSM", "c1650abd02ae8f5412164c1a6524bf6d2f790d10"},
		{"SONGCD1.PSM", "2d47ccc9f06a5dfe017b729e291ceac027c2125e"},
		{"SONGCD2.PSM", "b28f6f4cb13e69bc5a2876034b6deeb23e8594ce"},
		{"SONGCD3.PSM", "aa00053c131629d43ce36a14810be93146c16271"},
		{"SONGCD4.PSM", "7fc401bfef44f9e1317c38c9995932ede09da0c5"},
		{"SONGCD5.PSM", "b07103d88f560505ab0b39f90ffe992aae6d9841"},
		{"SONGCD6.PSM", "d1f9e66cba3e068b2c89a339aa477ad1cae25dba"},
		{"SONGCD7.PSM", "90a7b914fe326a1780a553d0f4ec25a8fa551985"},
		{"SONGCD8.PSM", "0f6e4f621f2e22de3efc6b3160d0497615208a66"},
		{"XM2.PSM", "597dabee01a35f890143cbff1b4aa454723a55cc"},
		{"XM3.PSM", "c3530e6c094240808ae36907e53c610de7027246"},
	});

	/** The original's values, made by the oracle. It has none for the seeds left out: there it divides by zero. */
	constexpr std::array MadeUpSongs = std::to_array<FMadeUpSong>({
		{1, "95ff051c7cce58d4040d22bd02ddec4fc98aed6e"},
		{2, "7e02a1f65965c320cbe4b5a133d720f5020b75a0"},
		{3, "cde60e14477d825c8f6fbfb8732b910462f778fb"},
		{4, "1df143e3b3e784669697549b0b3d410a69205286"},
		{5, "23330680bac040d8e82ed5914c2cc6975f9bd71e"},
		{6, "0dfa769e7a4e2a32df8082f12f8bb26647b22b16"},
		{7, "11cb14ff77560bef2a70825a29762afa95fd44e2"},
		{9, "a32e1700d00ce30154dae0b3e2f5f10fb2d7485a"},
		{10, "ac0a9843f7318f1cc4e284ebc66995b1417b43be"},
		{11, "2e681ee34ce5f77833ec48203b1d4724353341d8"},
		{12, "65550fb12ea8f08aa676d1205f5a2f0cb7cea524"},
		{13, "0864fecf664c85b0ec0a6ace6b7a80bd4bdc1e7b"},
		{14, "8dd1063c2d6469c9b434c85bf2499e2642af8e04"},
		{15, "e1374bcd707f974bc59fba565dd97d029c521900"},
		{16, "f48788ad463257bcc439d03c519533ffab36607e"},
		{18, "ca6894be129be6e6ea0a76b1fdcca1b2ae93057c"},
		{19, "88fb1ab644684314025f91b2794f16a73e3128e8"},
		{20, "d35251990d198a0e7b8f59a0f16c0c1cc8a377eb"},
		{21, "f4b31ecad2228ece00717366f407d78ae266a4ec"},
		{22, "c0cb3049e116d98b317a0e0f2b400d222b20582d"},
		{23, "6988ab18991aa1358e6144c0e636a267ac516713"},
		{24, "1866bec129cfee596917ef573f314e2e8671e8e4"},
		{25, "d54c4bbd818ad7dc631ef34bd73f5e0f521dc0db"},
		{26, "31c2e73509b508d33494b2d273bf40bf60da97da"},
		{27, "566271169f5649cb1a752ddac61410e4a0c0e73c"},
		{28, "4a6ff5ef12b01e9c33bcd8e3e378eda07240b30d"},
		{29, "613e63fb461c1bab0b36e03356b057ddfc778515"},
		{30, "77bbc09524e31f356ce4835507ec2d94ee7f2052"},
		{31, "1f635dc739165641f3719ca5764703765443e42f"},
		{32, "c8717aa8d1a2d9bd8a2ce7e040cb47aa83477448"},
		{33, "72177fd6acf4ee8a0110834ea8c173251f98cffe"},
		{34, "a77278d6b06e1c11057092dd0302d104520a4e89"},
		{35, "f7cba5c2553d79f21f2cd9bf51f18cbe757bd279"},
		{36, "351485acae0c4d7da0461b852e368c95ce83f9b6"},
		{37, "62b04a0247e701c3af60eee01ef7123ba8d673ca"},
		{38, "df28f8917cb454fbeb5b6df9a0c7c11132109e0b"},
		{39, "5aedc390a42f5a54ff599d95aded7dc7f401d9ae"},
		{40, "0e939cd0fff477a9be376de54239f638a3661f23"},
		{41, "cd38660f1c8b52d6bc8202b4193a22a268e7629d"},
		{42, "cc04db1898f266b104f21b178ef49f6f09ee0673"},
		{43, "118bd54006f434a1b8e4787974a8461080eb5a0e"},
		{44, "2a05b85fd2d72a0259d31c60dc8c4fd28b8fac1b"},
		{46, "cc7b79328650f469366f9f086b9c49a6f8480907"},
		{47, "b10335865fd5eb783b2111767c9b6cf8d94c7030"},
		{48, "ecad97f052d32334e7eac8f301f290f386fc25f3"},
		{49, "749122acf135bfe71e2c3d82e8fed1b7d54fb4ff"},
		{50, "50611553850e8d9aab7f01e1d7c1f09d1e6d61fb"},
		{191, "afcc0da072c2d1aa3d34ea8903b15f4b527a4166"},
		{257, "b16fe7f085e35b960bb15e717cb4112e6a1b16f0"},
		{286, "78a82560339b377653aa7dbf16ef9532d6731780"},
	});

	/** The original's values, made by the oracle. */
	constexpr std::array Mixes = std::to_array<FMix>({
		{0, 0, 0, 300, "853579352c73808ae85747a7b1ca93be454faca1"},
		{0, 1, 0, 301, "817e25dc999dd7dfb90f6805a1a5095ef4048eae"},
		{0, 2, 0, 302, "6ba4c2f0cd4d7a9133008bbeddb33550761274ce"},
		{1, 0, 0, 303, "45bafde19b45ef2d62c437d29d1776e8f5e03fdc"},
		{1, 1, 0, 304, "ba5e65bd26161423570bec5a23dcd6640e1b5667"},
		{2, 0, 0, 305, "6891295cfa7c64e141ab465f0e63d2c12548d474"},
		{2, 1, 0, 306, "6e03116bb85882e015f514ab63dd515d190d622f"},
		{2, 2, 0, 307, "1cc8d2865615810474c65e9ad4dfc566072e0a2d"},
		{3, 0, 1, 308, "4240e5e81bea6012068133cf3d2b75d175a22544"},
		{3, 1, 1, 309, "3a959b8a9a58284a9d1378439a152866c061cf25"},
		{4, 0, 1, 310, "5c9daac336fe753f7a40c8c7d1d710c63dccb5c1"},
		{4, 1, 1, 311, "3d7b99f2f135bc9af632a15e7c07e134f94e912e"},
		{4, 2, 1, 312, "e90bad89776dc3fae719987f8601a894ad4fb493"},
		{5, 0, 1, 313, "0270108f347543006dcb3b214af32e60986119ba"},
		{5, 1, 1, 314, "84c947ca131e5dc92c8bfcaaca7dab39fc9347a5"},
		{6, 0, 2, 315, "0f4abe7aa618a532fdbe2e02edcb6fb178943f2d"},
		{6, 1, 2, 316, "0a4906648d86cb6dc6ae766e4af62b16e86344b1"},
		{7, 0, 2, 317, "9c46c5911b56ef05026094f6e711d54e9cf98695"},
		{7, 1, 2, 318, "d63e8894811641708b6e514de2b06c19a8e77f15"},
		{7, 2, 2, 319, "8fc28716877673553633eca5b72aacd0d7a6febb"},
		{8, 0, 2, 320, "d19ec5901c5638ea8747e683b9c4e8c228bd756d"},
		{8, 1, 2, 321, "f2a0f84cc7b70ca591bd3a89ff8b8373dcfb0beb"},
		{9, 0, 3, 322, "fcfe2ed5aa55d392957b93fba3d70c2d4970e55f"},
		{9, 1, 3, 323, "954a55a671b8ab7a599f3ce2a0f474a1e3e0d052"},
		{10, 0, 3, 324, "5213a824a64ae9ffc4ce5d7fd9cd6658dfa7ca8b"},
		{10, 1, 3, 325, "966781ab0fc23ab2824f27c5d590d2ca3db9a434"},
		{10, 2, 3, 326, "5eef77e989dc6ffc5f6044f4725264d2e6b5ba94"},
		{11, 0, 3, 327, "c434bdc891cce764d10a963a042673b52060885e"},
		{11, 1, 3, 328, "88f746bd710f3424c2b11a6eed63e55421a282cf"},
		{12, 0, 4, 329, "32c0e1c10cefe2e2d9ddd6c2ec3dca1ffc481116"},
		{12, 1, 4, 330, "49e5e5bcf148d851566be43f997a00176c4464c4"},
		{12, 2, 4, 331, "702c4ae475d194e27f2c73d3ecd740edb4b66851"},
		{13, 0, 4, 332, "c473c32f6aa25efca54ff8e5ad0ca415c3362fce"},
		{13, 1, 4, 333, "a2b7f73be6b96028366fd10ec4545298ee81c426"},
		{14, 0, 4, 334, "62ef831cac3cdca685687baab55311a9dc6adcef"},
		{14, 1, 4, 335, "4d547720cf20d105872fb1d60fca87e361fd0a5c"},
		{15, 0, 5, 336, "d11131eda0ade7f84c44065473fc2f1ff344690f"},
		{15, 1, 5, 337, "6e98ecdf7b8d30f2d6eaf23e11b47b85d7f561d4"},
		{16, 0, 5, 338, "e101586faa19ed9f830880aba05c1444694ffe0e"},
		{16, 1, 5, 339, "9d58f1411fdb412631eacbe7a87f6f01ecbc32c3"},
		{17, 0, 5, 340, "44a1b57b75301147f019a6e4f73385c19cfcc403"},
		{17, 1, 5, 341, "c6d2cdefb990921c104bf0fb853b0e192d623fa6"},
		{17, 2, 5, 342, "0c8f85cb15a9a2c5fe8eabb93b63b7e7b201f33b"},
		{18, 0, 0, 343, "6c018bdc8ea91514f6aa881e45f274a34c673d6d"},
		{19, 0, 0, 344, "b871a259b1fd0e287bd1c906990a23c464102e5a"},
		{20, 0, 0, 345, "af54c385837d3620203f535e10f0a05d8db78f2b"},
		{20, 3, 0, 346, "ea0077567b9f76f101c3824d8d319458c067e1e5"},
		{21, 0, 0, 347, "a7d14ff65d57fdb7a0e07b64295a3ce5d5241890"},
		{22, 0, 0, 348, "3f312f392eda66c421a656a830acba7eff3b090a"},
		{23, 0, 0, 349, "135bf197c53fd57bba920de7a94c144885a037f6"},
		{30, 0, 6, 350, "41472eb4d0475cc3c45d47e3271822eca45d9cd1"},
		{30, 1, 6, 351, "386a0f8ae01d5c8ddef94f5826eaad91548739db"},
		{31, 0, 6, 352, "dc9b1f0cd15ddba257bc5b9d44c1f27d770192a4"},
		{31, 1, 6, 353, "2990542a0e955dde56e98843970d1d997dd0d5ce"},
		{31, 2, 6, 354, "9f2b0c6b26e56d87ac4c21c53ba58efd9fe56a5b"},
		{32, 0, 6, 355, "10d1b93dffa8b5f6b71e017360da57c6a9c8c3d7"},
		{32, 1, 6, 356, "1c46e5462f2fe4d12eeb170880458232a77d15ba"},
		{33, 0, 7, 357, "2c69ff158b20ccb690df50d6b6cbd312730d9363"},
		{33, 1, 7, 358, "fbc9d4ae567473ab4de7e866817cd54953f5a11e"},
		{34, 0, 7, 359, "4cb7c39e31c4c6f038ec3a6f07aab5a7a401f55c"},
		{34, 1, 7, 360, "65da72d17ae3979226a8fe5d6a7a38aad4a72384"},
		{34, 2, 7, 361, "c2f1a4b43c04fd7d7bab4629b3d25a7c697e79da"},
		{35, 0, 7, 362, "5098b22505d141f55aa65b6fd87ab79c5285d7a5"},
		{35, 1, 7, 363, "38486c982887afb5eb42e58214edc6b7ce15a166"},
		{36, 0, 8, 364, "48f6a7cdca17a6bba74b240e2362a6a0a3a3ceb6"},
		{36, 1, 8, 365, "83be5147929a807f538946cc754cf9c0cd5b27ba"},
		{37, 0, 8, 366, "e81db9788a2228db7aee7169c8324d37fdceae6b"},
		{37, 1, 8, 367, "7264396e4b5d28a0db3590b17830e214f52acef1"},
		{37, 2, 8, 368, "b6d796858286da39b39feba35e645d6ab86bef2c"},
		{38, 0, 8, 369, "da5ce928559884cc50220498056c1359570820c2"},
		{38, 1, 8, 370, "adb88e7472ec53b615b86bfc5b4a8254948f7fbf"},
		{39, 0, 0, 371, "94d7fe1e5ef55e292a8c1e1c8bfb333ab08d9e00"},
		{40, 0, 0, 372, "66cecbda3eb122dde2843ca477602b34eb21fa50"},
		{41, 0, 0, 373, "f52033a036a8d527c1b2924f0515a63338b696a9"},
		{50, 0, 9, 374, "435f17fbf80241a785b6b80862ec298d1290f563"},
		{50, 1, 9, 375, "ab2afac1e02a4a78eb741a4a0018e7b0fbb94ad9"},
		{51, 0, 9, 376, "da61c81d9dc5a0c978cae2b093386a2f05ae1a6b"},
		{52, 0, 9, 377, "1e23230b87611a08b11dd567988fa43b6aa9bee7"},
	});

	void AddBlocks(Tests::FOracleDigest& Digest, FSoundBoard& Board, std::size_t Count)
	{
		std::array<int16, BlockSamples> Samples{};
		std::array<uint8, BlockSamples> Bytes{};
		for (std::size_t Block = 0; Block < Count; ++Block)
		{
			Board.Render(Samples);
			std::ranges::transform(Samples, Bytes.begin(), [](int16 Sample) { return static_cast<uint8>((Sample >> 8) + 0x80); });
			Digest.AddBytes(Bytes);
		}
	}

	void AddFade(Tests::FOracleDigest& Digest, FSoundBoard& Board, Tests::FXorShift32& Dice)
	{
		constexpr std::array Fades{FSoundBoard::LeavingFade, FSoundBoard::PictureFade, FSoundBoard::LastFade, FSoundBoard::MenuFade};
		const uint32 Steps = 1 + Dice.Below(40);
		const FSoundBoard::FFade Fade = Fades[Dice.Below(4)];
		for (uint32 Step = 0; Step < Steps; ++Step)
		{
			Board.FadeOut(Fade);
			AddBlocks(Digest, Board, 1);
		}
	}

	void AddEvent(Tests::FOracleDigest& Digest, FSoundBoard& Board, Tests::FXorShift32& Dice)
	{
		const uint32 Kind = Dice.Below(16);
		if (Kind < 9)
		{
			const uint8 Sound = static_cast<uint8>(Dice.Below(34));
			if (Dice.Below(2) != 0)
			{
				Board.StartEffect(Sound, static_cast<int32>(Dice.Below(110)) - 10);
			}
			else
			{
				Board.StartEffect(Sound);
			}
		}
		else if (Kind < 11)
		{
			Board.SetPace(Dice.Below(2) != 0 ? EMusicPace::Fast : EMusicPace::Normal);
		}
		else if (Kind == 11)
		{
			Board.Silence();
			AddBlocks(Digest, Board, Dice.Below(20));
			Board.StartSong();
		}
		else if (Kind == 12)
		{
			Board.SetMusicVolume(static_cast<uint8>(Dice.Below(256)));
			Board.SetEffectVolume(static_cast<uint8>(Dice.Below(256)));
		}
		else if (Kind == 13)
		{
			AddFade(Digest, Board, Dice);
		}
		AddBlocks(Digest, Board, 1 + Dice.Below(30));
	}
}

TEST_CASE("Every song sounds as the original plays it, sample for sample", "[Jazz1][Oracle]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	for (const FPlayedSong& Played : PlayedSongs)
	{
		CAPTURE(Played.Name);
		TResult<FSong> Song = LoadSong(Folder, Played.Name);
		REQUIRE(Song);
		FSoundBoard Board;
		Board.SetSong(std::make_shared<const FSong>(std::move(Song.Value())));
		Board.StartSong();
		Tests::FOracleDigest Digest;
		AddBlocks(Digest, Board, SongBlocks);
		CHECK(Digest.Hex() == Played.Digest);
	}
}

TEST_CASE("What the game's own songs leave unused sounds as the original plays it", "[Jazz1][Oracle]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	const TResult<std::vector<uint8>> Player = Folder.Read("MDRV000D.MUS");
	REQUIRE(Player);
	const TResult<FSongTables> Tables = ReadSongTables(Player.Value());
	REQUIRE(Tables);
	for (const FMadeUpSong& Made : MadeUpSongs)
	{
		CAPTURE(Made.Seed);
		TResult<FSong> Song = ReadSong(Tests::MakeUpSong(Made.Seed), Tables.Value());
		REQUIRE(Song);
		FSoundBoard Board;
		Board.SetSong(std::make_shared<const FSong>(std::move(Song.Value())));
		Board.StartSong();
		Tests::FOracleDigest Digest;
		AddBlocks(Digest, Board, MadeUpBlocks);
		CHECK(Digest.Hex() == Made.Digest);
	}
}

TEST_CASE("Every level's song and effects mix as the original's do", "[Jazz1][Oracle]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	for (const FMix& Mix : Mixes)
	{
		CAPTURE(Mix.World, Mix.Number);
		const TResult<std::vector<uint8>> File = Folder.Read(std::format("LEVEL{}.{:03}", Mix.Number, Mix.World));
		REQUIRE(File);
		const TResult<FLevel> Level = ReadLevel(File.Value(), Mix.Number, Mix.World);
		REQUIRE(Level);
		TResult<FSoundSet> Sounds = LoadSounds(Folder, Level.Value(), Mix.Episode);
		REQUIRE(Sounds);
		FSoundBoard Board;
		Board.SetSounds(std::make_shared<const FSoundSet>(std::move(Sounds.Value())));
		if (Folder.Has(Level.Value().Music))
		{
			TResult<FSong> Song = LoadSong(Folder, Level.Value().Music);
			REQUIRE(Song);
			Board.SetSong(std::make_shared<const FSong>(std::move(Song.Value())));
		}
		Board.StartSong();
		Tests::FXorShift32 Dice(Mix.Seed);
		Tests::FOracleDigest Digest;
		for (int32 Event = 0; Event < MixEvents; ++Event)
		{
			AddEvent(Digest, Board, Dice);
		}
		CHECK(Digest.Hex() == Mix.Digest);
	}
}
