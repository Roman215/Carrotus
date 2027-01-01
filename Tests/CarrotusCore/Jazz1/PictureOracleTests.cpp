#include "Jazz1/Picture/PlayPicture.h"
#include "Presentation/FrameLayout.h"
#include "Presentation/FrameRaster.h"
#include "Support/Jazz1Game.h"
#include "Support/OracleDigest.h"
#include "Support/PlayedKeys.h"

#include <memory>

using namespace Carrotus;
using namespace Carrotus::Jazz1;

namespace
{
	struct FShownLevel
	{
		int32 World;
		int32 Number;
		int32 Difficulty;
		uint32 Seed;
		/** Where the game's own warp takes the player first; below 0 they start where the level does. */
		FPoint Warp;
		uint16 Ticks;
		/** Fewer than all where play leaves the level with the step after them. */
		int32 Steps;
		std::string_view Digest;
	};

	constexpr std::size_t AllSteps = 600;
	constexpr int32 ShownEvery = 10;

	/** The original's values, made by the oracle. */
	constexpr std::array ShownLevels = std::to_array<FShownLevel>({
		{0, 0, 2, 100, {-1, -1}, 0, 600, "0c5b76ea2b3e309bc29aef0f4d8498f978c5c381"},
		{0, 1, 3, 101, {-1, -1}, 0, 600, "ae9e00db3bce5a1874365b75a76e3e6857bad0e6"},
		{0, 2, 0, 102, {-1, -1}, 0, 600, "6f9451e88a567b885ac1138087575f039d6dfee3"},
		{1, 0, 1, 103, {-1, -1}, 0, 600, "325812c489b820e81c17a6333a9541190b1855fc"},
		{1, 1, 2, 104, {-1, -1}, 0, 600, "b65b9c1411138284ccc9d14075188860c663cfa6"},
		{2, 0, 3, 105, {-1, -1}, 0, 600, "b969739b8ddd52ffa412a57d96bcaf953777d403"},
		{2, 1, 0, 106, {-1, -1}, 0, 600, "c06c188982c78cacd375bf5eff33704f0c07bef8"},
		{2, 2, 1, 107, {-1, -1}, 0, 600, "8cff424986f1c4327583a0a526cb2547675b2596"},
		{3, 0, 2, 108, {-1, -1}, 0, 600, "877fd53a5b9747e8fa7ffd33ce76f8f086837601"},
		{3, 1, 3, 109, {-1, -1}, 0, 600, "253882d2f693c1e7e65be8545aa7928b248cf4a3"},
		{4, 0, 0, 2110, {-1, -1}, 0, 600, "cafcb6fe03ce17b14e632f7144b8c509f27101c4"},
		{4, 1, 1, 111, {-1, -1}, 0, 600, "802eaba508c453b29d492664ee34e7ff9d85e29c"},
		{4, 2, 2, 112, {-1, -1}, 0, 600, "772d82fe412bc68f69e3210e0bbf849a598487c1"},
		{5, 0, 3, 113, {-1, -1}, 0, 600, "35d9b2e75900966a511692af47841a547055752e"},
		{5, 1, 0, 114, {-1, -1}, 0, 600, "8493c0d9f36c83a75755c962062db6828149206a"},
		{6, 0, 1, 115, {-1, -1}, 0, 600, "d61bde7f39652c2a55beb3848fff9fd65289b1fb"},
		{6, 1, 2, 116, {-1, -1}, 0, 600, "480cb13c5de5a2f9fd46da3e93293a127ee1b8d9"},
		{7, 0, 3, 117, {-1, -1}, 0, 600, "70ff5d7ee27ff7e5a216f5bc4be9613963c6703f"},
		{7, 1, 0, 118, {-1, -1}, 0, 600, "ccf581bcf51299de6bbaa51a619e29657b35bffd"},
		{7, 2, 1, 119, {-1, -1}, 0, 600, "8995feef1f6ed8a180cf67e22de783b2c37c2c1c"},
		{8, 0, 2, 120, {-1, -1}, 0, 600, "e811010e95e5d81e504465919cf23c13a5dfd581"},
		{8, 1, 3, 121, {-1, -1}, 0, 600, "5d57105a0bd5b1ed7e04e416010646904e189c69"},
		{9, 0, 0, 122, {-1, -1}, 0, 600, "10842eabe2f2f7fa8fa6dcc39fc09918350361de"},
		{9, 1, 1, 123, {-1, -1}, 0, 600, "43e24028850adbd3d494daf2ccdc372b7aad8476"},
		{10, 0, 2, 124, {-1, -1}, 0, 600, "7c611fdbe179986b6334f3f627887e90b402be91"},
		{10, 1, 3, 125, {-1, -1}, 0, 600, "45ea76465f08546d278835ea73393dcc73effdee"},
		{10, 2, 0, 126, {-1, -1}, 0, 600, "8603fb229de95f6a600f1771375823ac305c86fb"},
		{11, 0, 1, 127, {-1, -1}, 0, 600, "5c9afa5d490bb5bdf7a6dfd9be77b69ddabe342b"},
		{12, 0, 3, 129, {-1, -1}, 0, 600, "442923b8659f72d5f1d5668a750d24626481eb16"},
		{12, 1, 0, 130, {-1, -1}, 0, 600, "eafc78e3b5b0686053fbdc8a178df9abb8f27e38"},
		{12, 2, 1, 1131, {-1, -1}, 0, 600, "b4e2ef5662327eb10b0e24d4493f483b2843bd1a"},
		{13, 0, 2, 132, {-1, -1}, 0, 600, "25431ee817bbddad3ccb6e0ba7b6fae08665bd19"},
		{13, 1, 3, 133, {-1, -1}, 0, 600, "313cf7e4ab56bde21d96820ddff3e3847b41ae67"},
		{14, 0, 0, 134, {-1, -1}, 0, 600, "a8fbd989c7424505311d920e0c28306e87d88d21"},
		{14, 1, 1, 135, {-1, -1}, 0, 600, "3a8079389b10c793edd8e75046df54f6abb65e78"},
		{15, 0, 2, 136, {-1, -1}, 0, 600, "94932d5ab06a6608979fda09c2e0f38c9b633962"},
		{15, 1, 3, 137, {-1, -1}, 0, 600, "30cf571930fb875ad4e062ec149759a38bc93d8a"},
		{16, 0, 0, 138, {-1, -1}, 0, 600, "5b5af815f3828314e998c31919a699b7d07770df"},
		{16, 1, 1, 139, {-1, -1}, 0, 600, "cb78407119da7700b57116919b49808d93665a44"},
		{17, 0, 2, 140, {-1, -1}, 0, 600, "62df804b9631c9fed53902010d16f2589f707149"},
		{17, 1, 3, 141, {-1, -1}, 0, 600, "6305a05ca7061eff521df01f9c8059554ec50d98"},
		{17, 2, 0, 142, {-1, -1}, 0, 600, "5b82389ea4da71c4f95835e5386bcf870125402f"},
		{18, 0, 1, 143, {-1, -1}, 0, 600, "43e57a48b71907f57ccffd4171b5e20452d83cda"},
		{19, 0, 2, 144, {-1, -1}, 0, 600, "44ce11cca10e6d56b302edb5a5188a593e1be13c"},
		{20, 0, 3, 145, {-1, -1}, 0, 600, "bc09ed21214f7ce7484827cad2d8e4c08ec2606c"},
		{20, 3, 0, 146, {-1, -1}, 0, 600, "9a75ff870e2e3971699317f6c87d0935ad762148"},
		{21, 0, 1, 147, {-1, -1}, 0, 600, "2baaf1383448c31b3107b4d339cb876978eca5fa"},
		{22, 0, 2, 148, {-1, -1}, 0, 600, "4554ee8da51293d06a33c81a8e0380fdf0e20441"},
		{23, 0, 3, 149, {-1, -1}, 0, 600, "28f53b0c075975f51b8c01665beed05856588bf0"},
		{30, 0, 0, 150, {-1, -1}, 0, 600, "531db7af197ed8db0dee9c130e49b2fea8d9059c"},
		{30, 1, 1, 151, {-1, -1}, 0, 600, "b88d3cb0f43ae37e3dbbc2f7d65e5a44ee90ff38"},
		{31, 0, 2, 152, {-1, -1}, 0, 600, "3ae1317b1832d178d367a0de79ff83acefbe7e35"},
		{31, 1, 3, 153, {-1, -1}, 0, 600, "435d7411896dccbeedf958cfcc08035744df915a"},
		{31, 2, 0, 154, {-1, -1}, 0, 600, "c3e4a8aeb92e23bbb441c240291d6e3d29d2c189"},
		{32, 0, 1, 155, {-1, -1}, 0, 600, "53fc4b3acde5490dfae73625a22b701da7aabd36"},
		{32, 1, 2, 156, {-1, -1}, 0, 600, "397677847672479a5c2838d484c5ab82b8be10e7"},
		{33, 0, 3, 157, {-1, -1}, 0, 600, "50f799dbfb11523fb3918f90612c941bc81328f9"},
		{33, 1, 0, 158, {-1, -1}, 0, 600, "7e140d47573139f0698e29b04ab385139b0b0921"},
		{34, 0, 1, 159, {-1, -1}, 0, 600, "b34a41f533198550b90d1daf88788d1264c2ad85"},
		{34, 1, 2, 160, {-1, -1}, 0, 600, "0558cf407b0ddd1254e3c7ce1fe3d3dea16e4257"},
		{34, 2, 3, 161, {-1, -1}, 0, 600, "e4dcf3ac00ce647d8801275a170c53e1afc52e68"},
		{35, 0, 0, 162, {-1, -1}, 0, 600, "fa54e45022e8169ace9d3d1fe1b8175875cbe483"},
		{35, 1, 1, 163, {-1, -1}, 0, 600, "5b4dce4ad3a65a102ed06eaad716dbfe6b510283"},
		{36, 0, 2, 164, {-1, -1}, 0, 600, "dbbaeffb65bef482b6e6214354a7f330bd0431f7"},
		{36, 1, 3, 165, {-1, -1}, 0, 600, "2280e8ee6110f1367e9274fe6b21226c51e156ca"},
		{37, 0, 0, 166, {-1, -1}, 0, 600, "8d16d9583328b034669ee662a0baa1f922c27dd3"},
		{37, 1, 1, 167, {-1, -1}, 0, 600, "3b31d73d2102bad05bb36b647aafa0c9fab84bd4"},
		{37, 2, 2, 168, {-1, -1}, 0, 600, "c43095444fdb8d67a257fe717bc6514dbb2277c2"},
		{38, 0, 3, 169, {-1, -1}, 0, 600, "6917f6ac61208b36ffb95c98d91149e7e1edb795"},
		{38, 1, 0, 170, {-1, -1}, 0, 600, "532e73bb04644ee23d8610db06243c269d676308"},
		{39, 0, 1, 171, {-1, -1}, 0, 600, "c7f02b1bd35c7cfb9ef5f4a34e45f5bf04732a12"},
		{40, 0, 2, 172, {-1, -1}, 0, 600, "2ac4d8775fac67f34c3a40155ba58e74dd695a11"},
		{41, 0, 3, 173, {-1, -1}, 0, 600, "e9387f3c5dd74d06d089c6bb8350d2b0133c3440"},
		{50, 0, 0, 174, {-1, -1}, 0, 600, "7319890cdcce34e21ae5b14ab8980d298a1a9b30"},
		{50, 1, 1, 175, {-1, -1}, 0, 600, "5067fc7948053db3d00b4be10402c5655d8fa158"},
		{51, 0, 2, 176, {-1, -1}, 0, 600, "785d760cb888015f6f54d4d4ced82a33c4440e6d"},
		{52, 0, 3, 177, {-1, -1}, 0, 600, "defd54984443fd2ae2efb3f5e9c8135798d14b5c"},
		{0, 0, 0, 200, {7328, 496}, 0, 296, "def7f23cfa75477ea2ef699764cc1d9ef2969209"},
		{0, 2, 2, 202, {1184, 1744}, 0, 600, "6b165ee749ef9940c05a0caf8a7bbff75d844174"},
		{1, 0, 3, 203, {7488, 624}, 0, 212, "3d23b9bf85eaf0eab9e3b1a5110566d1d1323e55"},
		{2, 0, 1, 205, {3040, 1872}, 0, 600, "7b0465db7c55ff278603ab57280d403e79f46ecd"},
		{3, 0, 0, 208, {512, 848}, 0, 341, "9f742080a0aeb95ad2bf31fcb9e710110b88e5a4"},
		{5, 0, 1, 213, {3552, 912}, 0, 275, "3aeb08e277451f78348c8b6e0100cd78286f59b8"},
		{6, 0, 3, 215, {5024, 464}, 0, 276, "90ae46c92b16cc2044726c12d93b9ebd217ce950"},
		{7, 0, 1, 217, {3808, 208}, 0, 239, "f35002975c67a246078c063e98bdf7ce7d848900"},
		{8, 0, 0, 220, {4416, 528}, 0, 487, "c27154f64ebd30782c5ebf5376426d4aada430fa"},
		{9, 0, 2, 222, {7840, 96}, 0, 600, "6178bbff096abbe76de665f7d841cb2aa462fd74"},
		{10, 0, 0, 224, {4416, 96}, 0, 345, "6e0aebbd4bed790d19b03f05a5e450f5dc6e3d7c"},
		{11, 0, 3, 227, {4640, 944}, 0, 475, "6291aac5048185efca59d616cea275087366fdc2"},
		{12, 0, 1, 229, {7520, 1744}, 0, 233, "840b6dc92c03175305330435351941966bbe1dd0"},
		{13, 0, 0, 232, {5824, 1392}, 0, 259, "27a29c741a4cec85837d7332cbdc71152d0e1f3b"},
		{14, 0, 2, 234, {4480, 1296}, 0, 361, "db832a3940cb9f10ad4463503ee53b3c22f77bdd"},
		{15, 0, 0, 236, {6560, 624}, 0, 600, "68f4586c2b1fd4b44f056a15fd4d95e465df1d83"},
		{16, 0, 2, 238, {4640, 944}, 0, 298, "d43bedc7e10e8a195647e7320780bacf9184a2e6"},
		{17, 0, 0, 240, {3200, 784}, 0, 600, "aed4f891e18eca32e529da1766dcaa4a889211e3"},
		{17, 1, 1, 241, {3584, 1136}, 0, 600, "c11bc595f23ae6119e27c8b3cb1565ebf2732aaf"},
		{18, 0, 3, 243, {288, 368}, 0, 600, "68a310d49948bea9ae3371862312f0198ea1476b"},
		{19, 0, 0, 244, {416, 96}, 0, 600, "6c97f5b39d83111987b3e8ac25f99b62ccafcf2a"},
		{20, 0, 1, 245, {160, 240}, 0, 600, "8f362ae1d3604f5467be5771f1999751d52290fb"},
		{20, 3, 2, 246, {4384, 528}, 0, 600, "8309b57c1ce4792aab155e0c2107ee49a955cf69"},
		{21, 0, 3, 247, {192, 304}, 0, 600, "08c3278208057fb3114a900b49cd1126e5f8a16c"},
		{21, 0, 3, 247, {6080, 336}, 0, 600, "8b5233c4d63589e553dd96178ad0399a708e0567"},
		{22, 0, 0, 248, {704, 240}, 0, 600, "1accb89f61bba89e3b50a79d65ac2b1bedf05f09"},
		{23, 0, 1, 249, {736, 368}, 0, 600, "17a7f2c405ffe862a13f4f8999c4fb0e86a86d6f"},
		{30, 0, 2, 250, {7520, 176}, 0, 600, "f1154059db40b85088e526b029e6a637e3eb2f80"},
		{31, 0, 0, 252, {2720, 944}, 0, 314, "ed8e1f45e8bb4c0dae6a91a7264cdaa8ae32e0ca"},
		{32, 0, 3, 255, {4192, 880}, 0, 600, "1697d99ed93c6ea27f9a5ed0209a67de73acfd8a"},
		{33, 0, 1, 257, {4512, 624}, 0, 298, "8c16cccbdf4052c15e10278676da3194d28d0802"},
		{34, 0, 3, 259, {6400, 1040}, 0, 600, "9da281748ed226402f8581c3e27a490af73ddb31"},
		{35, 0, 2, 262, {7104, 208}, 0, 600, "df913b929a1e4648db9c08f5909cc067c416ff9a"},
		{36, 0, 0, 264, {7584, 144}, 0, 277, "cf65e53fff4d2a932d8ef7614e9164c2a7e6a643"},
		{37, 0, 2, 266, {3424, 880}, 0, 222, "cb9f30dad71da978f698a304d4f322bc0056f3b2"},
		{38, 0, 1, 269, {2368, 1072}, 0, 600, "6293954f0f867433fd01d09459b3284624305fdb"},
		{39, 0, 3, 271, {416, 176}, 0, 600, "d57443fdac8975e27b338f7d047accb2ad804d15"},
		{40, 0, 0, 272, {480, 144}, 0, 600, "5c92dd8a885e4b43754f2090d9a88be6a5478111"},
		{41, 0, 1, 273, {160, 176}, 0, 600, "e2d0baf9db01eb1f33bbfad5691adf86f2bc66c4"},
		{50, 0, 2, 274, {6528, 848}, 0, 218, "c4d81fd96920c38bd09b9d9f21487089db5e3a94"},
		{51, 0, 0, 276, {7648, 720}, 0, 353, "f1fc770b30cb300425a8624622862389ae1386ec"},
		{52, 0, 1, 277, {5696, 1168}, 0, 600, "eb1da24b446bfa03bad3e6e25b15dd2412c24b8f"},
	});

	/** Holiday Hare 95's, made by its own program. */
	constexpr std::array ShownHolidayHareLevels = std::to_array<FShownLevel>({
		{50, 0, 2, 100, {-1, -1}, 0, 600, "15e8446719d8c0e7af4278597110c6700e547e4b"},
		{50, 1, 3, 101, {-1, -1}, 0, 600, "9ad5b9201c2354c0ec2ec8e402ccf7ff65751064"},
		{50, 2, 0, 102, {-1, -1}, 0, 600, "f652d22a1313542e44e380c9f0393011801c8e3e"},
		{51, 0, 1, 103, {-1, -1}, 0, 600, "76284c1c0e515600d2644d00feaba546422ba695"},
		{51, 1, 2, 104, {-1, -1}, 0, 600, "1b1b4d930d4e0068a4f398312d2d911c171ab8d5"},
		{50, 0, 0, 200, {7904, 1040}, 0, 600, "febf25bf6abef0f0389aa28469f18fe5a91b654c"},
		{51, 0, 3, 203, {4288, 1136}, 0, 600, "0fa0c6f6a8346f608dc8a824d44c56205f012985"},
	});

	void AddPicture(Tests::FOracleDigest& Digest, const FRaster& Raster, const FColourSet& Colours)
	{
		// At the left edge the original loses some pixels of sprites that are partly out of sight, and the port does not.
		constexpr std::size_t LeftOut = 4;
		const auto Width = static_cast<std::size_t>(Raster.Width);
		for (std::size_t Row = 0; Row < static_cast<std::size_t>(Raster.Height); ++Row)
		{
			Digest.AddBytes(std::span(Raster.Numbers).subspan(Row * Width + LeftOut, Width - LeftOut));
		}
		for (const FColour& Colour : Colours)
		{
			Digest.AddBytes(Colour);
		}
	}

	void CheckPictures(EEdition Edition, std::span<const FShownLevel> Levels)
	{
		const Tests::FJazz1Game Game = Tests::OpenJazz1(Edition);
		const auto State = std::make_unique<FPlayState>();
		const auto Output = std::make_unique<FPlayOutput>();
		FFrameLayout Layout;
		FRaster Raster{320, 200, std::vector<uint8>(320 * 200)};
		for (const FShownLevel& Shown : Levels)
		{
			CAPTURE(Shown.World, Shown.Number, Shown.Difficulty, Shown.Seed);
			const TResult<FPlayWorld> World = LoadPlayWorld(Game.Folder, Game.Tables, Shown.World, Shown.Number);
			REQUIRE(World);
			const TResult<FPlayArt> Art = LoadPlayArt(Game.Folder, World.Value());
			REQUIRE(Art);
			StartGame(*State, static_cast<EDifficulty>(Shown.Difficulty), Game.Tables.BlastAnimation);
			StartLevel(World.Value(), *State);
			State->Ticks = Shown.Ticks;
			if (Shown.Warp.X >= 0)
			{
				State->bWarps = true;
				State->WarpWait = 1;
				State->WarpTo = Shown.Warp;
			}
			const auto Picture = std::make_unique<FPlayPicture>(World.Value(), Art.Value());
			Picture->Begin(*State);
			Tests::FOracleDigest Digest;
			int32 Steps = 0;
			for (const uint16 Keys : Tests::PlayedKeys(Shown.Seed, AllSteps))
			{
				StepPlay(World.Value(), *State, {Keys}, *Output);
				if (IsPlayOver(*State))
				{
					break;
				}
				Picture->Step(*State, *Output);
				if (++Steps % ShownEvery == 0)
				{
					Layout.LayOut(Picture->Latest(), Picture->Previous(), 1.0, Picture->Sheet(), {});
					DrawQuads(Layout.AllQuads(), Picture->Sheet(), Raster);
					AddPicture(Digest, Raster, Picture->Latest().Colours.front());
				}
			}
			CHECK(Steps == Shown.Steps);
			CHECK(Digest.Hex() == Shown.Digest);
		}
	}
}

TEST_CASE("Every level looks as the original does, pixel by pixel", "[Jazz1][Oracle]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	CheckPictures(EEdition::Jazz1, ShownLevels);
}

TEST_CASE("Holiday Hare 95 looks as its own program does, pixel by pixel", "[Jazz1][Oracle]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::HolidayHare95);
	CheckPictures(EEdition::HolidayHare95, ShownHolidayHareLevels);
}
