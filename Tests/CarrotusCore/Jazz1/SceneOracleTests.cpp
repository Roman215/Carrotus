#include "Jazz1/Scene/ScenePlayer.h"
#include "Support/OracleDigest.h"
#include "Support/PlayerGames.h"
#include "Support/XorShift32.h"

#include <algorithm>

using namespace Carrotus;
using namespace Carrotus::Jazz1;

namespace
{
	struct FShownScene
	{
		EEdition Edition;
		std::string_view Name;
		/** What the keys are drawn from; nobody presses any where it is 0. */
		uint32 Seed;
		/** Fewer than all where the scene is over before. */
		int32 Pictures;
		std::string_view Digest;
	};

	constexpr int32 AllPictures = 4000;
	/** With the keys of this seed a tune plays already as the scene begins. */
	constexpr uint32 SeedWithMusic = 2;

	/** The original's values, made by the oracle. */
	constexpr std::array ShownScenes = std::to_array<FShownScene>({
		{EEdition::Jazz1, "BONUS.0SC", 0, 435, "c6a57d3cb5c267a29a3ff5318c685204a38ea84b"},
		{EEdition::Jazz1, "BONUS.0SC", 1, 435, "c6a57d3cb5c267a29a3ff5318c685204a38ea84b"},
		{EEdition::Jazz1, "BONUS.0SC", 2, 435, "61ee6a37edab2c042031cbf14853305fddecf34f"},
		{EEdition::Jazz1, "BONUS.0SC", 3, 435, "c6a57d3cb5c267a29a3ff5318c685204a38ea84b"},
		{EEdition::Jazz1, "CHEAT.0SC", 0, 1500, "d00b30170907a8c19aacc79a76bc272cfdd22db5"},
		{EEdition::Jazz1, "CHEAT.0SC", 1, 185, "29dbb6dbc036cca1117e9a7144c67cc29a19ab4b"},
		{EEdition::Jazz1, "CHEAT.0SC", 2, 154, "e78f9269c8859ae0c92be4305936c48881e323f2"},
		{EEdition::Jazz1, "CHEAT.0SC", 3, 123, "b6ec1521812b8fe00c6e2eaba1d51082b89f215b"},
		{EEdition::Jazz1, "CONTINUE.0SC", 0, 1500, "ebadbd606ab0d92d20096f037263bbb5e8884958"},
		{EEdition::Jazz1, "CONTINUE.0SC", 1, 482, "dc4ad495dc49f0ed12fca3b9fd1ad54c6bf49418"},
		{EEdition::Jazz1, "CONTINUE.0SC", 2, 581, "7bc08ed06ab32dabff8dff7e9a7352a90475a8dd"},
		{EEdition::Jazz1, "CONTINUE.0SC", 3, 351, "cd6b1309c6dd1bf19cda4f4ef76a2bce1ff60fe8"},
		{EEdition::Jazz1, "END.0SC", 0, 1500, "df8f121ea1a65a416c27d49a57d829ed368b492f"},
		{EEdition::Jazz1, "END.0SC", 1, 185, "3a6e78fe2b1fa7d7118ad4c459cda566c37c6f2d"},
		{EEdition::Jazz1, "END.0SC", 2, 154, "b0680e011563a7961a9e4dbdfde3ec6badd768d7"},
		{EEdition::Jazz1, "END.0SC", 3, 123, "8fb0ec198e85b148e3a3ba3b244c8c1677f20513"},
		{EEdition::Jazz1, "ENDE1.0SC", 0, 1500, "4480f5089378032643b138b40435c68c1a158e64"},
		{EEdition::Jazz1, "ENDE1.0SC", 1, 629, "e9b240ce8e0dab6a74d8582c6102327cc9a18a1b"},
		{EEdition::Jazz1, "ENDE1.0SC", 2, 602, "71b9b1f9a33b29a94bb856a94d283d6509f8bf8e"},
		{EEdition::Jazz1, "ENDE1.0SC", 3, 1018, "43da758c9381e0401aa1654ead71d01b323d0821"},
		{EEdition::Jazz1, "ENDE2.0SC", 0, 1500, "28f9040ca4ae085cfc106d943ef9fb6cd61310bb"},
		{EEdition::Jazz1, "ENDE2.0SC", 1, 1558, "524c8d211a5235fbcf5daa7d89e842abea4b8c7f"},
		{EEdition::Jazz1, "ENDE2.0SC", 2, 602, "e8eb619b8201d5473e9e88b2e9b75d6e99b25a94"},
		{EEdition::Jazz1, "ENDE2.0SC", 3, 1296, "ccd2ff24450eec148b9d2b16e65fbe2bdba96394"},
		{EEdition::Jazz1, "ENDE3.0SC", 0, 1500, "4de610c12733790e90f7db83ac6879ece9346b01"},
		{EEdition::Jazz1, "ENDE3.0SC", 1, 2181, "c0529a6d411398fdf1cf4dd703b78d0205f84384"},
		{EEdition::Jazz1, "ENDE3.0SC", 2, 602, "27c775aba01ac4574165f5b4f1e5d3199df3593f"},
		{EEdition::Jazz1, "ENDE3.0SC", 3, 4000, "fe2277c880691b010125588a5193dc4906baa00f"},
		{EEdition::Jazz1, "ENDE4.0SC", 0, 1500, "42b4132cfcff2a529e184cafb65e4a9a76c32d6d"},
		{EEdition::Jazz1, "ENDE4.0SC", 1, 1639, "57e10ccf668edf22fc5532fadffe2a455917837d"},
		{EEdition::Jazz1, "ENDE4.0SC", 2, 602, "dd2fb38373936312efd0ad07ab37f321c224e94f"},
		{EEdition::Jazz1, "ENDE4.0SC", 3, 2096, "d83da1ea9d69ebc1bc0ded3baddcd8dc98ef223e"},
		{EEdition::Jazz1, "ENDE5.0SC", 0, 1500, "fbd6d5684e7745a4851ccd87a1927a5360b2f776"},
		{EEdition::Jazz1, "ENDE5.0SC", 1, 1840, "99c32fa279adc532495adc8fb8451ad6a5d238bd"},
		{EEdition::Jazz1, "ENDE5.0SC", 2, 602, "5d5fb195403efde456d8924d2c39601feec9fd89"},
		{EEdition::Jazz1, "ENDE5.0SC", 3, 1086, "fbe5603cda94069aa0fd5a0ac027de4a3fd8b13f"},
		{EEdition::Jazz1, "ENDE6.0SC", 0, 1500, "327b49367b97c0cc15076faeff157876aa70cdbf"},
		{EEdition::Jazz1, "ENDE6.0SC", 1, 3503, "bd3d3d15c1d97673f0b4c9266312687fb7100e52"},
		{EEdition::Jazz1, "ENDE6.0SC", 2, 602, "b2aede35a1b879a118236f38437e29bfe120cc34"},
		{EEdition::Jazz1, "ENDE6.0SC", 3, 3750, "c33caf37d39b9ceaaee2bd60b0b92eebb112d091"},
		{EEdition::Jazz1, "ENDE7.0SC", 0, 1500, "9d702378fadf84a4b80683907cad458013e38d14"},
		{EEdition::Jazz1, "ENDE7.0SC", 1, 629, "d9af46b52e766de811f0beadbc02ab953d3395e1"},
		{EEdition::Jazz1, "ENDE7.0SC", 2, 602, "921388d07fc657b1173f999597080d8f637afecb"},
		{EEdition::Jazz1, "ENDE7.0SC", 3, 1018, "82153aab0c7e6889c15bce7ce09befbe73b37516"},
		{EEdition::Jazz1, "ENDE8.0SC", 0, 1500, "ac377d276af2c20cb6de7ba8e5f0a5d7e3c3a8e4"},
		{EEdition::Jazz1, "ENDE8.0SC", 1, 629, "c5dfd9cd62e036445613f0466cf02ca8bd7bfd18"},
		{EEdition::Jazz1, "ENDE8.0SC", 2, 602, "7a9d87d8d70da04af91a872945bd50eee9f2fa59"},
		{EEdition::Jazz1, "ENDE8.0SC", 3, 1018, "7a2ca7a9554a4eaa7d93f99af5cd71e9376b2c64"},
		{EEdition::Jazz1, "ENDE9.0SC", 0, 1500, "7bff667c12498f2c90b9117b1f2e00b856d15b49"},
		{EEdition::Jazz1, "ENDE9.0SC", 1, 1674, "179b3df79916c3a5cbbb318e9e4704fecfe920e7"},
		{EEdition::Jazz1, "ENDE9.0SC", 2, 602, "e80fd743efa498b90e9e5ad7931bcf7391d7a184"},
		{EEdition::Jazz1, "ENDE9.0SC", 3, 2096, "b7fa36be8ed6c3ec863a42e2d292686bb90792d0"},
		{EEdition::Jazz1, "ENDEX.0SC", 0, 1500, "dbb0c7a208eb8bbab177263c7c705617dc334cc8"},
		{EEdition::Jazz1, "ENDEX.0SC", 1, 1674, "782d2685d593674bb4fefd795256a51bd60791d2"},
		{EEdition::Jazz1, "ENDEX.0SC", 2, 602, "f81f83f77f7454468c2350736d5f806fb925f5b2"},
		{EEdition::Jazz1, "ENDEX.0SC", 3, 2096, "96bd04cccc349b2fe75b6d31e133e4c6eae324ac"},
		{EEdition::Jazz1, "ENDLEVEL.0SC", 0, 435, "5d402a25f001ab633fb63c99b649d3417873552b"},
		{EEdition::Jazz1, "ENDLEVEL.0SC", 1, 435, "5d402a25f001ab633fb63c99b649d3417873552b"},
		{EEdition::Jazz1, "ENDLEVEL.0SC", 2, 435, "183d576baecee18cc901a04c2f6b9222be4aa3ea"},
		{EEdition::Jazz1, "ENDLEVEL.0SC", 3, 435, "5d402a25f001ab633fb63c99b649d3417873552b"},
		{EEdition::Jazz1, "INSTRUCT.0SC", 0, 1500, "2dbcfdf8b33069d77b4436af8abeab6f20fe3f28"},
		{EEdition::Jazz1, "INSTRUCT.0SC", 1, 2870, "1409e6e958477b47a358d89fbcb9bb7486b59352"},
		{EEdition::Jazz1, "INSTRUCT.0SC", 2, 661, "c968c2329b1a7826ba42931d8d592acfde1a3cfd"},
		{EEdition::Jazz1, "INSTRUCT.0SC", 3, 3098, "a6361bec81aa33dcbe67295834942e3d7aa333ab"},
		{EEdition::Jazz1, "ORDER.0SC", 0, 1500, "584641c8aba9ccb31427e63910e20e608910696d"},
		{EEdition::Jazz1, "ORDER.0SC", 1, 629, "e1476adf49b0daead30b6b8390ccdc77b3dd83cb"},
		{EEdition::Jazz1, "ORDER.0SC", 2, 661, "258d4fd59d45130cfa97b628cb760b5c5dfcd39e"},
		{EEdition::Jazz1, "ORDER.0SC", 3, 1296, "c1e51da946e5599ecafc261c8d18e853ef6f5020"},
		{EEdition::Jazz1, "STARTUP.0SC", 0, 1500, "c9f44e0d3ed46293f9293352f3a79d528fda1ca2"},
		{EEdition::Jazz1, "STARTUP.0SC", 1, 2123, "e28597b4c4d87fa769fc8412bfbd6b36895d53a6"},
		{EEdition::Jazz1, "STARTUP.0SC", 2, 596, "238ca80163bd8b4f6edafd2e7a103a2ac5c80618"},
		{EEdition::Jazz1, "STARTUP.0SC", 3, 2096, "272b95435595bc6a35ae1298a33f044cf131bef8"},
		{EEdition::HolidayHare95, "BONUS.0SC", 0, 435, "c6a57d3cb5c267a29a3ff5318c685204a38ea84b"},
		{EEdition::HolidayHare95, "BONUS.0SC", 1, 435, "c6a57d3cb5c267a29a3ff5318c685204a38ea84b"},
		{EEdition::HolidayHare95, "BONUS.0SC", 2, 435, "61ee6a37edab2c042031cbf14853305fddecf34f"},
		{EEdition::HolidayHare95, "BONUS.0SC", 3, 435, "c6a57d3cb5c267a29a3ff5318c685204a38ea84b"},
		{EEdition::HolidayHare95, "CHEAT.0SC", 0, 1500, "d00b30170907a8c19aacc79a76bc272cfdd22db5"},
		{EEdition::HolidayHare95, "CHEAT.0SC", 1, 185, "29dbb6dbc036cca1117e9a7144c67cc29a19ab4b"},
		{EEdition::HolidayHare95, "CHEAT.0SC", 2, 154, "e78f9269c8859ae0c92be4305936c48881e323f2"},
		{EEdition::HolidayHare95, "CHEAT.0SC", 3, 123, "b6ec1521812b8fe00c6e2eaba1d51082b89f215b"},
		{EEdition::HolidayHare95, "CONTINUE.0SC", 0, 1500, "ebadbd606ab0d92d20096f037263bbb5e8884958"},
		{EEdition::HolidayHare95, "CONTINUE.0SC", 1, 482, "dc4ad495dc49f0ed12fca3b9fd1ad54c6bf49418"},
		{EEdition::HolidayHare95, "CONTINUE.0SC", 2, 581, "7bc08ed06ab32dabff8dff7e9a7352a90475a8dd"},
		{EEdition::HolidayHare95, "CONTINUE.0SC", 3, 351, "cd6b1309c6dd1bf19cda4f4ef76a2bce1ff60fe8"},
		{EEdition::HolidayHare95, "END.0SC", 0, 1500, "df8f121ea1a65a416c27d49a57d829ed368b492f"},
		{EEdition::HolidayHare95, "END.0SC", 1, 185, "3a6e78fe2b1fa7d7118ad4c459cda566c37c6f2d"},
		{EEdition::HolidayHare95, "END.0SC", 2, 154, "b0680e011563a7961a9e4dbdfde3ec6badd768d7"},
		{EEdition::HolidayHare95, "END.0SC", 3, 123, "8fb0ec198e85b148e3a3ba3b244c8c1677f20513"},
		{EEdition::HolidayHare95, "ENDEX.0SC", 0, 1500, "1f2cc3d4cc105033a6b73e2c253d59fabfd1eaaf"},
		{EEdition::HolidayHare95, "ENDEX.0SC", 1, 281, "d4c6c7e5a671ade91453ad6d2009185d75a10b89"},
		{EEdition::HolidayHare95, "ENDEX.0SC", 2, 602, "ac6544900c145580dadd3a84679ba38790d0b978"},
		{EEdition::HolidayHare95, "ENDEX.0SC", 3, 619, "e1971bab13e5aaca07fbe7dc2d6fbc63c46d160a"},
		{EEdition::HolidayHare95, "INSTRUCT.0SC", 0, 1500, "7678c3ac20f4ab616769f6828f6d12e3c8e95de3"},
		{EEdition::HolidayHare95, "INSTRUCT.0SC", 1, 3054, "83fd673d9041eb4c3cd52d727a363daf735bc049"},
		{EEdition::HolidayHare95, "INSTRUCT.0SC", 2, 661, "58444b5fe58d5ecc1f7cccadad70b4bf26e48a4f"},
		{EEdition::HolidayHare95, "INSTRUCT.0SC", 3, 3192, "270989075feb77e79dcb209a67cc6a1f62145875"},
		{EEdition::HolidayHare95, "ORDER.0SC", 0, 1500, "6b9f76683e6af52bd3bf4287be60fcf55fb2d8cc"},
		{EEdition::HolidayHare95, "ORDER.0SC", 1, 3054, "6d144658f805cf8c2e2679830195f46281545f7b"},
		{EEdition::HolidayHare95, "ORDER.0SC", 2, 661, "964e144affe44487fca312c97ebf3e3046bca2e0"},
		{EEdition::HolidayHare95, "ORDER.0SC", 3, 3192, "5dce7ebdf9ae8f6c3526814869b6cff986f13323"},
		{EEdition::HolidayHare95, "STARTUP.0SC", 0, 1500, "65ff8bda4ffc05cbe2f7e90e74908e2cdfd558d9"},
		{EEdition::HolidayHare95, "STARTUP.0SC", 1, 281, "7429f76eb11fdd95c152e75fd71fb7ee1cb4bc41"},
		{EEdition::HolidayHare95, "STARTUP.0SC", 2, 661, "701e3f44065b511a37ad1b101e07f9c424780943"},
		{EEdition::HolidayHare95, "STARTUP.0SC", 3, 619, "7a5057c147057992c52b144b9ffd930fcae028b8"},
	});

	struct FPress
	{
		uint16 Key = 0;
		int32 First = 0;
		int32 Last = 0;
	};

	/** Keys somebody presses one after another, some of them for long. */
	std::vector<FPress> DrawPresses(uint32 Seed)
	{
		namespace K = SceneKey;
		constexpr std::array<uint16, 16> Keys{K::Space, K::Down, K::Right, K::PageDown, K::Enter, K::Space, K::Right, K::Enter,
			K::Up, K::Left, K::PageUp, K::N, K::Y, K::Z, K::Down, K::Escape};
		constexpr std::array<int32, 4> Lengths{1, 1, 2, 90};

		std::vector<FPress> Presses;
		Tests::FXorShift32 Dice(Seed);
		for (int32 At = 0; Seed != 0 && At < AllPictures;)
		{
			FPress Press;
			Press.First = At + 1 + static_cast<int32>(Dice.Below(200));
			Press.Key = Keys[Dice.Below(16)];
			At = Press.First + Lengths[Dice.Below(4)] - 1;
			Press.Last = At;
			Presses.push_back(Press);
		}
		return Presses;
	}

	FSceneInput KeysAt(const std::vector<FPress>& Presses, int32 Picture)
	{
		FSceneInput Input;
		for (const FPress& Press : Presses)
		{
			const bool bIsHeld = Picture >= Press.First && Picture <= Press.Last;
			Input.Held |= bIsHeld ? Press.Key : uint16{0};
			Input.Pressed |= Picture == Press.First ? Press.Key : uint16{0};
		}
		return Input;
	}

	/** Takes in every change on the screen and all that is asked of the music, with the picture it comes in. */
	class FSceneWatch
	{
	public:
		void Watch(const FScenePlayer& Scene, int32 Picture)
		{
			for (const std::string_view Tune : Scene.Music())
			{
				Digest.Add({Picture, 0, static_cast<int32>(Tune.size())});
				Digest.AddBytes({reinterpret_cast<const uint8*>(Tune.data()), Tune.size()});
			}
			if (!std::ranges::equal(Scene.Pixels(), Pixels))
			{
				CHECK(Scene.HavePixelsChanged());
				Pixels.assign(Scene.Pixels().begin(), Scene.Pixels().end());
				Digest.Add({Picture, 1});
				Digest.AddBytes(Pixels);
			}
			if (const FColourSet Now = Scene.Colours(); Now != Colours)
			{
				Colours = Now;
				Digest.Add({Picture, 2});
				for (const FColour& Colour : Colours)
				{
					Digest.AddBytes(Colour);
				}
			}
		}

		std::string End(const FScenePlayer& Scene)
		{
			Digest.Add({Scene.IsOver(), Scene.HasSaidYes(), Scene.DoesMusicPlay()});
			return Digest.Hex();
		}

	private:
		Tests::FOracleDigest Digest;
		std::vector<uint8> Pixels = std::vector<uint8>(std::size_t{FScenePlayer::Width} * FScenePlayer::Height);
		FColourSet Colours{};
	};

	void CheckScenes(const FGameFolder& Folder, EEdition Edition)
	{
		for (const FShownScene& Shown : ShownScenes)
		{
			if (Shown.Edition != Edition)
			{
				continue;
			}
			CAPTURE(Shown.Name, Shown.Seed);
			TResult<FScenePlayer> Scene = FScenePlayer::Open(Folder, Shown.Name, Shown.Seed == SeedWithMusic);
			REQUIRE(Scene);
			const std::vector<FPress> Presses = DrawPresses(Shown.Seed);
			FSceneWatch Watch;
			for (int32 Picture = 1; Picture <= Shown.Pictures; ++Picture)
			{
				REQUIRE_FALSE(Scene->IsOver());
				Scene->Step(KeysAt(Presses, Picture));
				Watch.Watch(Scene.Value(), Picture);
			}
			CHECK(Watch.End(Scene.Value()) == Shown.Digest);
		}
	}
}

TEST_CASE("Every scene of Jazz Jackrabbit is shown as the original shows it", "[Jazz1][Oracle]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	CheckScenes(Folder, EEdition::Jazz1);
}

TEST_CASE("Every scene of Holiday Hare 95 is shown as the original shows it", "[Jazz1][Oracle]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::HolidayHare95);
	CheckScenes(Folder, EEdition::HolidayHare95);
}
