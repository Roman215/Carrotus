#include "Foundation/Sha1.h"
#include "Jazz1/Formats/SavedGame.h"
#include "Support/Jazz1Menus.h"
#include "Support/OracleDigest.h"
#include "Support/PlayerGames.h"

#include <string>

using namespace Carrotus;
using namespace Carrotus::Jazz1;

namespace
{
	/**
	 * Every menu, with keys pressed at given times: what it shows in each picture, the sounds it starts and what comes of it.
	 * The digests are the original's, made by the oracle.
	 */
	constexpr Tests::FMenuCase ShownMenus[] = {
		{"shell", 0, 0, 1, false, 0,
			"20:down 40:up 60:up 80:left 90:right 100:home 120:end 140:other 150:escape", 182,
			"cb643567173ab85b14efeefed583f60141234f24"},
		{"shell", 0, 0, 2, false, 0,
			"10:enter 100:down 200:right 260:up 330:left 420:escape 540:enter 620:down 700:up 780:space 900:escape "
			"1000:other", 1100, "5861a67525dbeef620abbcdf4640147d4a5746cc"},
		{"shell", 0, 0, 3, false, 0,
			"5:space 80:enter 220:down 340:up 460:up 580:x 700:c 800:2 830:other 900:4 1000:right 1030:escape", 1300,
			"ec34fa01f6ca01645e2535b44915ed06c9c24ab2"},
		{"shell", 0, 0, 4, false, 0x5,
			"5:enter 80:enter 200:1 340:enter 380:other 400:down 500:enter", 560, "18dc3d8df92d07ea4bc4a786d60786a26216789f"},
		{"shell", 0, 0, 5, false, 0x400,
			"5:enter 80:enter 200:z 225:other 226:-z 380:enter", 412, "0d7a3b25c4027749de94ec280b30f49f4d21537a"},
		{"shell", 0, 0, 6, false, 0,
			"5:down 9:down 13:enter 30:up 40:up 50:enter 110:enter 230:6 400:ending 520:end 560:enter", 592,
			"f84196fa723e56545f66022f74b517b96ac08e3d"},
		{"shell", 0, 0, 7, true, 0,
			"200:down 230:up 240:enter 400:down 560:enter 700:right 900:escape 1050:up 1100:end 1120:enter", 1152,
			"8d7aa85361d39f614baf7b766a5d8220f8dacb69"},
		{"shell", 0, 0, 8, false, 0, "", 718, "1626206c4ec91b1a7f99838520d61cce6ee97153"},
		{"scores", 3, 0, 1, false, 0, "", 759, "0cd0701bd0f2371efdbcc84c62f66ff2a23c055e"},
		{"scores", 0, 1234567890, 1, false, 0, "60:'Ab<c_D! 200:other", 201, "53065e981a9ef18ab36252c4f631041e846f80c3"},
		{"scores", 9, 12, 1, true, 0, "60:'x9 90:'.<<<abcdefghij? 200:other", 201, "492d6a3391a470a54375bc83c5a3c918ebe9a746"},
		{"message", 0, 0, 1, false, 0, "50:other", 52, "7579d4f37ccb8643ab57d9529fb42ce55ed40a0c"},
		{"message", 1, 0, 1, true, 0, "50:enter", 52, "3e6887c18cb8c315a48cdbcea75bab0cf0290800"},
		{"question", 0, 0, 1, false, 0, "30:right 60:left 80:space 100:enter", 102, "53645b1a0a89fab3d5bdcd887cfb8fdb1f049718"},
		{"question", 0, 0, 1, false, 0, "30:n", 32, "24369267ae2d7be367781dc22d06cd1a9d7d0d5d"},
		{"question", 0, 0, 1, false, 0, "30:right 40:z", 42, "4f83b677f64e81ed102307e16bfbc0269f8c80e0"},
		{"question", 0, 0, 1, false, 0, "50:escape", 52, "41837b007d90deec60d940bfea10a8c8bde72040"},
		{"load", 0, 0, 1, false, 0,
			"20:down 30:enter 40:up 50:left 60:right 70:enter", 72, "6312897eac1ad6af1b64e575ab401134e2a180bd"},
		{"load", 0, 0, 1, false, 0, "20:down 30:down 50:space", 52, "2f153f9e4681eca24aa5550b45e2951ea8339813"},
		{"load", 0, 0, 1, false, 0, "20:end 40:enter", 42, "57e74a455986ae0f44dc7486b2046fd1f612c04e"},
		{"load", 0, 0, 1, true, 0, "90:escape", 92, "33cf483eb0efadb0c39e9cd8cb89c10c0cf3a4d3"},
		{"loading", 101, 0, 1, false, 0, "", 2, "6adb45a73efbd0957d3c020982343871be3ddfe7"},
		{"loading", 5000, 0, 1, false, 0, "", 2, "0db405cfd2d96096f5c279ee7c8a97837a96a4fb"},
		{"loading", 5001, 0, 1, false, 0, "", 2, "6987eb31205ed8601552a56507d1284f6caea276"},
		{"loading", 5100, 0, 1, false, 0, "", 2, "032df64154497302cb88c7d70e8cd26eb09743a3"},
		{"loading", 5200, 0, 1, false, 0, "", 2, "84597de8fbbc831a1a294c4b5d615795c0ac11d3"},
		{"loading", 1, 1, 1, false, 0, "", 2, "66ae9e5be16a45389b8f02e16c1fc37332b5457c"},
		{"loading", 5, 2, 1, false, 0, "", 1, "95175cfce078e5e5df9837f778b268c823a4b469"},
		{"loading", 0, 3, 1, false, 0, "", 2, "91658048d2b3c61a912412279112dfeffedf034f"},
		{"approach", 1, 0, 1, false, 0, "", 504, "c22e3ca20360b03adc57720d333d85f2be1c38e7"},
		{"approach", 9, 0, 2, false, 0, "250:other 400:escape", 401, "0d0050ebfc7f24d993dea2c3d1c265b34273f336"},
		{"approach", 4, 0, 3, false, 0, "495:escape", 496, "5fd8b0466a2206105f6ed489abc3670414c56ae9"},
		{"save in play", 0, 60, 1, false, 0,
			"30:down 40:down 50:up 60:enter 80:'Ab<c_D! ", 94, "c61050ec5dcd574c9d0c2e3a73a4c0879d7b2035"},
		{"load in play", 0, 60, 1, false, 0,
			"30:right 40:down 50:up 60:enter 70:left 80:down 90:enter", 61, "c15059e751ded372ff1c213a44c97b08642f5e59"},
		{"save in play", 155, 151, 1, false, 0,
			"30:enter 40:'<<<<9 70:'WXYZ 90:'? 100:left 110:left 120:up 130:space 150:'? 170:escape", 171,
			"be37a008224ac6f06ad718c7e912058ad01fc8cb"},
		{"save in play", 66, 136, 1, false, 0,
			"30:down 40:down 50:enter 70:'<<! ", 76, "99de1f08413aed64a57ffcdbe5eff9b0f1fa638c"},
		{"load in play", 161, 152, 1, false, 0,
			"30:down 40:space 50:left 60:space", 61, "f9ce1bc300c013522a91afc2ed3693a61bf328b1"},
		{"load in play", 0, 60, 1, false, 0, "5:down 6:down 40:escape", 41, "09a4ae6350520f8167ad6e357c4b372014e1bd1a"},
		{"pause in play", 0, 60, 1, false, 0, "30:down 40:down 50:up 60:enter", 61, "c9435b6ae79a58e0feaa63d4deaa436f579132d0"},
		{"pause in play", 161, 152, 1, false, 0,
			"10:down 30:down 40:down 50:down 60:left 70:left 80:enter 90:down 100:right 110:space 120:left 130:down 140:enter "
			"150:down 160:left 170:left 180:right 190:enter 200:down 210:enter", 191,
			"05a9cbfc23a2cf531f1f106fe3206c300d9a0711"},
		{"pause in play", 66, 136, 1, false, 0,
			"30:up 40:up 50:right 60:right 70:up 80:right 90:up 100:left 110:escape", 111,
			"027316b76be25a6bb1727ea63b82f5de6bfde59d"},
		{"greetings in play", 0, 60, 1, false, 0, "5:other 60:other", 61, "87888df3b7f5f43c19e8184f3fa1d7f013f77c53"},
		{"sums", 3, 90, 1, false, 0, "50:other", 66, "3b2d932cc7e583c0de0a34232796b6d0fa608478"},
		{"sums", 0, 0, 1, true, 0, "10:other 60:enter", 26, "ae50b79a9b3a44cf7587bfdcf9b00ac5c689df72"},
		{"sums", 27, 1234, 1, false, 0, "50:escape", 66, "7cd7d0b350f4a69e712499a40acfd200647d4439"},
	};

	struct FSavedCase
	{
		uint32 Seed;
		/**
		 * The level, its world, the difficulty, the start's column and row, the episode, the worlds seen, the bonus stage,
		 * whether cheats were used.
		 */
		std::array<int16, 9> Values;
		std::string_view Digest;
	};

	/**
	 * Games saved under a name of 16 letters. The digests are the original's, made by the oracle, less the end of the file,
	 * which it never reads.
	 */
	constexpr FSavedCase SavedCases[] = {
		{65536, {{1, 2, 3, 40, 500, 1, 4, 5, 0}}, "d52f21a9aef8150513b76caebd883e2b560ad4f8"},
		{1450709556, {{0, 52, 0, 1000, 31, 9, 300, 32, 1}}, "acf0c4b911f87b404c8a26f9ef364496a798a5bf"},
	};
}

TEST_CASE("Every menu looks, sounds and answers as the original's does, picture by picture", "[Jazz1][Oracle]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	const TResult<FMenuArt> Art = LoadMenuArt(Folder, Folder.Read("FILE0001.EXE").Value());
	REQUIRE(Art);
	for (const Tests::FMenuCase& Case : ShownMenus)
	{
		CAPTURE(Case.Name, Case.First, Case.Second, Case.Seed, Case.Script);
		const FMenuArt CaseArt = Tests::ArtOf(Art.Value(), Case);
		Tests::FMenuCaseRun Run(Folder, CaseArt, Case);
		Tests::FOracleDigest Digest;
		int32 Steps = 0;
		for (bool bGoesOn = true; bGoesOn; ++Steps)
		{
			bGoesOn = Run.Step();
			for (const int32 Sound : Run.Sounds())
			{
				Digest.Add({Steps, Sound});
			}
			Digest.AddBytes(Run.Pixels());
			for (const FColour& Colour : Run.Colours())
			{
				Digest.AddBytes(Colour);
			}
		}
		for (const int32 Value : Run.Outcome())
		{
			Digest.Add({Value});
		}
		CHECK(Steps == Case.Steps);
		CHECK(Digest.Hex() == Case.Digest);
	}
}

TEST_CASE("A saved game is written as the original writes it, and read again", "[Jazz1][Oracle]")
{
	for (const FSavedCase& Case : SavedCases)
	{
		CAPTURE(Case.Seed);
		const auto& [Level, World, Difficulty, StartColumn, StartY, Episode, Worlds, BonusStage, Cheated] = Case.Values;
		const FSavedGame Game{"0123456789ABCDEF", World, Level, static_cast<EDifficulty>(Difficulty), Episode, Worlds, BonusStage, Cheated != 0,
			StartColumn, StartY};
		const std::vector<uint8> Bytes = WriteSavedGame(Game, Case.Seed);
		Tests::FOracleDigest Digest;
		Digest.AddBytes(Bytes);
		CHECK(Digest.Hex() == Case.Digest);

		const TResult<FSavedGame> Read = ReadSavedGame(Bytes);
		REQUIRE(Read);
		CHECK(Read->Name == Game.Name);
		CHECK(Read->World == World);
		CHECK(Read->Level == Level);
		CHECK(Read->Difficulty == Game.Difficulty);
		CHECK(Read->Episode == Episode);
		CHECK(Read->Worlds == Worlds);
		CHECK(Read->BonusStage == BonusStage);
		CHECK(Read->bCheated == Game.bCheated);
		CHECK(Read->StartColumn == StartColumn);
		CHECK(Read->StartY == StartY);
	}
}
