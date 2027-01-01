#include "Jazz1/Formats/Recording.h"
#include "Support/Jazz1Game.h"
#include "Support/OracleDigest.h"
#include "Support/PlayedKeys.h"

#include <memory>

using namespace Carrotus;
using namespace Carrotus::Jazz1;

namespace
{
	struct FPlayedLevel
	{
		int32 World;
		int32 Number;
		int32 Difficulty;
		uint32 Seed;
		/** Where the game's own warp takes the player first; below 0 they start where the level does. */
		FPoint Warp;
		/** The clock where the level began, which a few things in it go by. */
		uint16 Ticks;
		/** Fewer than all where play leaves the level with the step after them. */
		int32 Steps;
		std::string_view Digest;
	};

	constexpr std::size_t AllSteps = 1000;

	/** The original's values, made by the oracle. */
	constexpr std::array PlayedLevels = std::to_array<FPlayedLevel>({
		{0, 0, 0, 1, {-1, -1}, 0, 1000, "9105ed600a3083f18f19eb7f754e2ed3cc298ce1"},
		{0, 1, 1, 2, {-1, -1}, 0, 1000, "ef6b9b299ec6218a20f55240c1186da72178c6d2"},
		{0, 2, 2, 3, {1184, 1744}, 0, 1000, "4658acc73bab7c6523046a2521452b86a3bc3f4a"},
		{1, 0, 3, 4, {-1, -1}, 0, 1000, "360e1b944a6e71164d1c3e70706609309b2d36e2"},
		{1, 1, 0, 5, {-1, -1}, 0, 1000, "fd71ce1c99356edaea426b63a2b60f9c2a13717b"},
		{2, 0, 1, 6, {-1, -1}, 0, 1000, "0f13a23c5021e79e351ca8aec6b392fab2ce3e20"},
		{2, 1, 2, 7, {-1, -1}, 0, 1000, "8e71e43c9a056533ba913cb94505e1e3821b58f9"},
		{2, 2, 3, 8, {-1, -1}, 0, 1000, "08752a9e40307488da6be06dfc62600732da399e"},
		{3, 0, 0, 9, {-1, -1}, 0, 1000, "75b2325a145a6f4f9d6f5323641667958e4ac520"},
		{3, 1, 1, 10, {-1, -1}, 0, 1000, "ec706276d05140b68c5a4a3bd68e91976513e600"},
		{4, 0, 2, 11, {-1, -1}, 0, 1000, "f0b459142b9580fe3f6c7dcc75d523872536b1a9"},
		{4, 1, 3, 12, {-1, -1}, 0, 1000, "5a11000d8fbd0b4c57e1b48354fef585fd81812f"},
		{4, 2, 0, 13, {-1, -1}, 0, 1000, "59176188a16c84d4eb6079459ac35a3f35500cfc"},
		{5, 0, 1, 14, {-1, -1}, 0, 1000, "6b6d43ecb01bfc73292ec8773c37f1bdb4b97cf3"},
		{5, 1, 2, 15, {-1, -1}, 0, 1000, "d33eeabd9e61efeb8a1b77e542e3a664d7300e9d"},
		{6, 0, 3, 16, {-1, -1}, 0, 1000, "02389f21f5d71085f2c94da38ecc9709f96f4026"},
		{6, 1, 0, 17, {-1, -1}, 0, 1000, "8158c0973f90913c1a359171c4f639cf89aae7c7"},
		{7, 0, 1, 18, {-1, -1}, 0, 1000, "ce884f252ff391f24b601b89f38db7c63fd4bc9f"},
		{7, 1, 2, 19, {-1, -1}, 0, 1000, "8e34430a578f93cd60181d66fc2af9460ca89263"},
		{7, 2, 3, 20, {-1, -1}, 0, 1000, "80ef3f62ffce1eb2494b9dc21de95d99a1bf56ec"},
		{8, 0, 0, 21, {-1, -1}, 0, 1000, "97ba062959dd7b8cf550f2f2dcb616be8c0fb39c"},
		{8, 1, 1, 22, {-1, -1}, 0, 1000, "cd57da729ef2cbb3c7857b9f4c44bf7630ddfcc3"},
		{9, 0, 2, 23, {-1, -1}, 0, 1000, "42958bf926528717d70a4cb6076001ed8789b76e"},
		{9, 1, 3, 24, {-1, -1}, 0, 1000, "5ca1b72e89d3ee57dce8fdb6d9fa57cc4ab91676"},
		{10, 0, 0, 25, {-1, -1}, 0, 1000, "e557e169b245444c369c115f65f5388ae5401e28"},
		{10, 1, 1, 26, {-1, -1}, 0, 1000, "2711b9168e8ef3c85184b54f5caf11a5d38333dd"},
		{10, 2, 2, 27, {-1, -1}, 0, 1000, "74fc25cf68fc934d91a3d701ee6642f692149f92"},
		{11, 0, 3, 28, {-1, -1}, 0, 1000, "7a71caa29d131d7c5e10c7d2a8d9bedaa54b4326"},
		{11, 1, 0, 29, {-1, -1}, 0, 1000, "2c3c0e29ec1fe13244f6e52c0d1fa7ad7cb8fa53"},
		{12, 0, 1, 30, {-1, -1}, 0, 1000, "a06f5a4cccf9749d068628b82d01cf077a4505f4"},
		{12, 1, 2, 31, {-1, -1}, 0, 1000, "891f4fc080c4f08898106ac9bfeb4db90f2dd18d"},
		{12, 2, 3, 32, {-1, -1}, 0, 1000, "a6cdc2720af803f29c06dda18b1a9b080c44db50"},
		{13, 0, 0, 33, {-1, -1}, 0, 1000, "98fa2e2acef9fa1917364d12d27a793c937f66ad"},
		{13, 1, 1, 34, {-1, -1}, 0, 1000, "6ddeceaac65a694e032ec378c53059cdd8bea55a"},
		{14, 0, 2, 35, {-1, -1}, 0, 1000, "66a022139ae8794eb91075619200bce5f5419930"},
		{14, 1, 3, 36, {-1, -1}, 0, 1000, "6a964705f66a03038061e7c05a6081e417e19bfb"},
		{15, 0, 0, 37, {-1, -1}, 0, 1000, "0f54f006edd10dbfa425b4aa483c6961a5a301f6"},
		{15, 1, 1, 38, {-1, -1}, 0, 1000, "b80582848f558bd64c4a39de28508f2b75b70f4b"},
		{16, 0, 2, 39, {-1, -1}, 0, 1000, "f0499bde437827d50fae89240ea16d0c5f89304b"},
		{16, 1, 3, 40, {-1, -1}, 0, 1000, "598a970fcc813cb1c09e3ea9f1f5a6e74cab3359"},
		{17, 0, 0, 41, {3200, 784}, 0, 1000, "cb6c4a00503ec724c8e9b1d5ac35d68915384128"},
		{17, 1, 1, 42, {3584, 1136}, 0, 1000, "7ad2ea25bcf0c54dc6e010ae59941138e366cff3"},
		{17, 2, 2, 43, {-1, -1}, 0, 1000, "156bb0acbb504acb106b5416f067ce24ee62f37e"},
		{18, 0, 3, 44, {288, 368}, 0, 1000, "9094840691551fbb43673f0ec58d09828e680ef9"},
		{19, 0, 0, 45, {416, 80}, 0, 1000, "6442c3145eeeb5833b3b6a513db7c6fd6605bbe3"},
		{20, 0, 1, 46, {96, 240}, 0, 1000, "7b5da38a6ce4dfac562af9227406b5edfdaadd01"},
		{20, 3, 2, 47, {4384, 528}, 0, 1000, "0d394f47b404e9fc594c80ab993095804f34e54a"},
		{21, 0, 3, 48, {192, 304}, 0, 1000, "af541742a2316fe50841990d430a20439e5e7acc"},
		{22, 0, 0, 49, {704, 240}, 0, 1000, "70bc10ce7ab461f9604b2ce17bbb77f78bec8434"},
		{23, 0, 1, 50, {736, 368}, 0, 1000, "e146b2621e860c7a7eaedf601a25948950566130"},
		{30, 0, 2, 51, {-1, -1}, 0, 1000, "5b8013ea0082153d224bc62fce94c7eace3f8de8"},
		{30, 1, 3, 52, {-1, -1}, 0, 1000, "0f6c8f0c1e47c7397f09a689e34363ef8b342ef7"},
		{31, 0, 0, 53, {-1, -1}, 0, 1000, "7f8778fcc85d641090eda30e50916b3728e13ec4"},
		{31, 1, 1, 54, {-1, -1}, 0, 1000, "69ce969829212d2b03e7aac017119d76668bca4f"},
		{31, 2, 2, 55, {-1, -1}, 0, 1000, "3bde9ad7cdfedf21767552db07edbc035bd25756"},
		{32, 0, 3, 56, {-1, -1}, 0, 1000, "cff4d484ddae8a75e1bdc721b6ea86ee62ac8cc8"},
		{32, 1, 0, 57, {-1, -1}, 0, 1000, "f44c7b6596d2da0e344d5484bfadd9d5788194b6"},
		{33, 0, 1, 58, {-1, -1}, 0, 1000, "3d18c3506fcb9ef92513e8358056e1adc3d7b877"},
		{33, 1, 2, 59, {-1, -1}, 0, 1000, "eaa4268b7bcb7dc65306dad3c1a0213c57a2a9b5"},
		{34, 0, 3, 60, {-1, -1}, 0, 1000, "e2105f790ed78e7c8f3d7a397f436eb790911ade"},
		{34, 1, 0, 61, {-1, -1}, 0, 1000, "20e1640f54befaa69722ca419de027adeb1781dd"},
		{34, 2, 1, 62, {-1, -1}, 0, 1000, "4296c65511483150ee42fc9cd985ee92aeac9484"},
		{35, 0, 2, 63, {-1, -1}, 0, 1000, "4bb5c62062ed9ff05dc568b478d51470876d9723"},
		{35, 1, 3, 64, {-1, -1}, 0, 1000, "34ab9628fac26e6a87d62d635d4463a48740251b"},
		{36, 0, 0, 65, {-1, -1}, 0, 1000, "905549453127784f9662b3c75b703b2e80b4db11"},
		{36, 1, 1, 66, {-1, -1}, 0, 1000, "70da590095124e22a49d618a24738148426e2f75"},
		{37, 0, 2, 67, {-1, -1}, 0, 1000, "5f364a457251c3dad1698a38797994da71b0e2cc"},
		{37, 1, 3, 68, {-1, -1}, 0, 1000, "9995f3a4dbce2970d4fb6a9f7e9367db13a84c92"},
		{37, 2, 0, 69, {-1, -1}, 0, 1000, "2b9f4e2b83e455fe68da1346a85e187922e12973"},
		{38, 0, 1, 70, {-1, -1}, 0, 1000, "c96e7c0c3fda0e5735554a27126aded1b00b4c3c"},
		{38, 1, 2, 71, {-1, -1}, 0, 1000, "40b5780eaeb601f688bc9d0ef08c83153a38f981"},
		{39, 0, 3, 72, {416, 176}, 0, 1000, "40b9de2ae7fee010020b5ded67a256a36366f034"},
		{40, 0, 0, 73, {480, 144}, 0, 1000, "15e7b1d1bb7457724c48edab0c5ed97fc285c036"},
		{41, 0, 1, 74, {128, 176}, 0, 1000, "ff4c32c47dc430e0db90f0fd91929aa4a254cbbb"},
		{50, 0, 2, 75, {-1, -1}, 0, 1000, "52b7b263f92f0bad17cced1dd4ef79ffaed75619"},
		{50, 1, 3, 76, {-1, -1}, 0, 1000, "152f04f04567b241efb4dc50e4198cbc83bd57d9"},
		{51, 0, 0, 77, {-1, -1}, 0, 1000, "6b1826b58394b0bbe862013c48fe2673086dc652"},
		{52, 0, 1, 78, {-1, -1}, 0, 1000, "f63001ef4292af72b3a5b37e46d4483ae929b73c"},
		{0, 0, 1, 1, {7328, 496}, 0, 247, "4a199078097fe3d481f7622904f85aab3cbbdb1d"},
		{1, 0, 0, 4, {7488, 624}, 0, 298, "590f4570f5ed16eaa9ad99c36925b832f4c07f16"},
		{2, 0, 2, 6, {3040, 1872}, 0, 465, "1507cb88326f7bb43116658ecebdf8dbffa6afbd"},
		{3, 0, 1, 9, {512, 848}, 0, 1000, "d95942ece2a69e4d9ab2f87045f6d3dee55aba45"},
		{4, 0, 3, 11, {544, 912}, 0, 1000, "c370f51e839c5b1bb6a510e8b61d1b984ef9a0bf"},
		{5, 0, 2, 14, {3552, 912}, 0, 1000, "63962c41154c8ffbad1669218bee7591a70e8d42"},
		{6, 0, 0, 16, {5024, 464}, 0, 310, "a2432e98f82da6892cc5271a5c01c2603f0669d8"},
		{7, 0, 2, 18, {3808, 208}, 0, 253, "72c5b810a4d8836a36de0e57f6f6e81fe7b53251"},
		{8, 0, 1, 21, {4416, 528}, 0, 291, "8c3f84bf57d829eaedf8bffb0e860adfbe3c6d4a"},
		{9, 0, 3, 23, {7840, 48}, 0, 1000, "bcd04a8543b0f2440f48a62db03d229ce25b4c74"},
		{10, 0, 1, 25, {4416, 80}, 0, 232, "1d9fb35b0c42c111b670ff500e962355a1b8b795"},
		{11, 0, 0, 28, {4640, 944}, 0, 299, "9f9c38fc38a951ec1b362a89cf246f5ee2437c80"},
		{12, 0, 2, 30, {7520, 1744}, 0, 1000, "8a980d6dc4e9ceb0300641bfd7706a83c7ede78d"},
		{13, 0, 1, 33, {5824, 1392}, 0, 1000, "30fa582db2c8726d91223977ea72bcf1449558ad"},
		{14, 0, 3, 35, {4480, 1296}, 0, 267, "bc00839a57957ec2b42a9ce8ee3fc678a21af5e6"},
		{15, 0, 1, 37, {6560, 624}, 0, 1000, "076ae7a4f7e21e3790abe8baa6d06dc8e21341b7"},
		{16, 0, 3, 39, {4640, 944}, 0, 303, "092ca7398ec3046a0d256573f0a80aa97c0cb16b"},
		{21, 0, 0, 48, {6080, 336}, 0, 1000, "81d4522491dd77cf4fe1c451dec9556057e45db5"},
		{30, 0, 3, 51, {7520, 176}, 0, 224, "4bdbf6babab9bbbd01739818b328708c6a7893bb"},
		{31, 0, 1, 53, {2720, 944}, 0, 907, "e1b3e53b50c6196b8b452618d290c03f2cab4758"},
		{32, 0, 0, 56, {4192, 880}, 0, 270, "d3a142efd99b958891dd458e76f2e37aaea80f9c"},
		{33, 0, 2, 58, {4512, 624}, 0, 286, "2834eacccf8b70fdec0be0ea2a16a4ceec1d22e7"},
		{34, 0, 0, 60, {6400, 1040}, 0, 265, "344e7837795ee85bc4d51f5652e377d12c658f6d"},
		{35, 0, 3, 63, {7104, 208}, 0, 1000, "090f60014077653c6f60a5ac6d143b82dbda696d"},
		{36, 0, 1, 65, {7584, 144}, 0, 289, "40603133bafc45c6d3db842c99e2e76dfe7995b5"},
		{37, 0, 3, 67, {3424, 880}, 0, 347, "f78ca873c2b8f2c470fa7a5ba113469394a5ef01"},
		{38, 0, 2, 70, {2368, 1072}, 0, 322, "4d4558e86b58f1fac099770b63570d2059a33f46"},
		{50, 0, 3, 75, {6528, 848}, 0, 427, "8acb1e81c82304b0dbf2bfa51ee6639fbf732bff"},
		{51, 0, 1, 77, {7648, 720}, 0, 224, "8b81a2e47e9680c25318acee217fb74cce81b3e6"},
		{52, 0, 2, 78, {5696, 1168}, 0, 1000, "f3a550de489ed444ebde4f9cf69caf93846f35ce"},
	});

	/** The same with every cheat typed on the way, the last of which leaves the level. */
	constexpr std::array CheatedLevels = std::to_array<FPlayedLevel>({
		{0, 0, 1, 1, {-1, -1}, 0, 890, "7e93017cea928d0aadde0245ba12dbf95bb52f1c"},
		{4, 1, 2, 2, {-1, -1}, 0, 890, "d4cb1c5ffe8592626da43593e00150e01b2003ee"},
		{8, 0, 0, 3, {-1, -1}, 0, 890, "60618abfc8622031e98eef82f570aea772233849"},
		{2, 1, 3, 4, {-1, -1}, 0, 890, "623005eb61eb3adc845726275882d6538283a367"},
	});

	/** Holiday Hare 95's, made by its own program. */
	constexpr std::array HolidayHareLevels = std::to_array<FPlayedLevel>({
		{50, 0, 0, 1, {-1, -1}, 0, 1000, "134f094c0fa75c988c002f0fad8aab2e710d5dc3"},
		{50, 1, 1, 2, {-1, -1}, 0, 1000, "c8c36e50edbc38dff85cd496902203fd8fbc6d34"},
		{50, 2, 2, 3, {-1, -1}, 0, 1000, "3486a3276be76de7589aecf21a1f5b93d639ef93"},
		{51, 0, 3, 4, {-1, -1}, 0, 1000, "ee63214c77737ccefcb694e0785ae702863154f1"},
		{51, 1, 0, 5, {-1, -1}, 0, 1000, "ac6632b106221533d5a4363c604686423be19f3b"},
		{50, 0, 1, 1, {7904, 1040}, 0, 1000, "fa43de519c21f66fffd3bbf8a033b61d6bbc9305"},
		{51, 0, 0, 4, {4288, 1136}, 0, 1000, "723ee731cc9c652412c1e52cffa0d6ecd4046182"},
	});

	constexpr std::array CheatedHolidayHareLevels = std::to_array<FPlayedLevel>({
		{50, 1, 1, 1, {-1, -1}, 0, 890, "e3c5fb26ce9bd910c24bad4b0a2872c2d3c071ea"},
	});

	struct FRecordedLevel
	{
		int32 Recording;
		uint16 Ticks;
		int32 Steps;
		std::string_view Digest;
	};

	/** The game's own recordings, those of levels. */
	constexpr std::array RecordedLevels = std::to_array<FRecordedLevel>({
		{2, 0, 4183, "d307ba655b2ecf41bb5a18ef44d1106aa83fb7cc"},
		{3, 0, 4107, "6111d733ca1e81dedf343fe4c6b6795b04ef33ed"},
		{4, 0, 4107, "cfece087044754f363eeb7ab33a8af8433420579"},
	});

	/** As the original marks what is not simply a sprite. */
	int32 ShiftOf(const FPicture& Picture)
	{
		return Picture.Kind == EPicture::Sprite ? Picture.Shift : 0x100 - static_cast<int32>(Picture.Kind);
	}

	void AddStep(Tests::FOracleDigest& Digest, const FPlayState& State, const FPlayOutput& Output)
	{
		Digest.Add({static_cast<int32>(State.RandomSeed), State.Player.X, State.Player.Y, State.Player.Health,
			static_cast<int32>(State.Player.Score), State.Camera.X, State.Camera.Y, State.WaterY});
		for (std::size_t Index = 0; Index < static_cast<std::size_t>(Output.PictureCount); ++Index)
		{
			const FPicture& Picture = Output.Pictures[Index];
			Digest.Add({Picture.Column, Picture.Y, Picture.Sprite, ShiftOf(Picture), Picture.Mode});
		}
	}

	/** A level as the player's copy has it, played with given keys. */
	class FOraclePlay
	{
	public:
		FOraclePlay(const Tests::FJazz1Game& Game, int32 World, int32 Number, EDifficulty Difficulty, uint16 Ticks, std::vector<uint8> Demo = {})
			: World(LoadPlayWorld(Game.Folder, Game.Tables, World, Number)),
			  State(std::make_unique<FPlayState>()),
			  Output(std::make_unique<FPlayOutput>())
		{
			REQUIRE(this->World);
			this->World->Demo = std::move(Demo);
			StartGame(*State, Difficulty, Game.Tables.BlastAnimation);
			StartLevel(this->World.Value(), *State);
			State->Ticks = Ticks;
		}

		void Warp(FPoint To)
		{
			State->bWarps = true;
			State->WarpWait = 1;
			State->WarpTo = To;
		}

		/** Plays on until the keys end or play leaves the level. */
		void Play(std::span<const uint16> Script)
		{
			for (uint16 Keys : Script)
			{
				const std::optional<ECheat> Cheat = Tests::TakeCheat(Keys);
				StepPlay(World.Value(), *State, {Keys, Cheat.has_value()}, *Output);
				if (IsPlayOver(*State))
				{
					break;
				}
				if (Cheat)
				{
					ApplyCheat(World.Value(), *State, *Cheat, *Output);
					// The pause they are typed in lets go of every key.
					State->HeldKeys = 0;
					State->KeysDown = 0;
				}
				AddStep(Digest, *State, *Output);
				++Steps;
			}
		}

		Tests::FOracleDigest Digest;
		int32 Steps = 0;

	private:
		TResult<FPlayWorld> World;
		std::unique_ptr<FPlayState> State;
		std::unique_ptr<FPlayOutput> Output;
	};

	void CheckPlay(EEdition Edition, std::span<const FPlayedLevel> Levels, const auto& KeysOf)
	{
		const Tests::FJazz1Game Game = Tests::OpenJazz1(Edition);
		for (const FPlayedLevel& Played : Levels)
		{
			CAPTURE(Played.World, Played.Number, Played.Difficulty);
			FOraclePlay Run(Game, Played.World, Played.Number, static_cast<EDifficulty>(Played.Difficulty), Played.Ticks);
			if (Played.Warp.X >= 0)
			{
				Run.Warp(Played.Warp);
			}
			Run.Play(KeysOf(Played.Seed, AllSteps));
			CHECK(Run.Steps == Played.Steps);
			CHECK(Run.Digest.Hex() == Played.Digest);
		}
	}
}

TEST_CASE("Every level plays as the original does, step by step", "[Jazz1][Oracle]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	CheckPlay(EEdition::Jazz1, PlayedLevels, Tests::PlayedKeys);
}

TEST_CASE("Every cheat does to a level what it does in the original", "[Jazz1][Oracle]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	CheckPlay(EEdition::Jazz1, CheatedLevels, Tests::CheatedKeys);
}

TEST_CASE("Holiday Hare 95 plays as its own program does, step by step", "[Jazz1][Oracle]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::HolidayHare95);
	CheckPlay(EEdition::HolidayHare95, HolidayHareLevels, Tests::PlayedKeys);
	CheckPlay(EEdition::HolidayHare95, CheatedHolidayHareLevels, Tests::CheatedKeys);
}

TEST_CASE("The game's own recordings play as in the original, to their ends", "[Jazz1][Oracle]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	const Tests::FJazz1Game Game = Tests::OpenJazz1(EEdition::Jazz1);
	constexpr std::size_t MostSteps = 6000;
	for (const FRecordedLevel& Recorded : RecordedLevels)
	{
		CAPTURE(Recorded.Recording);
		TResult<FRecording> Recording = ReadRecording(Folder.Read(RecordingFile(Recorded.Recording)).Value());
		REQUIRE(Recording);
		REQUIRE_FALSE(Recording->IsBonusStage());
		FOraclePlay Run(Game, Recording->World, Recording->Level, EDifficulty::Medium, Recorded.Ticks, std::move(Recording->Keys));
		Run.Play(std::vector<uint16>(MostSteps));
		CHECK(Run.Steps == Recorded.Steps);
		CHECK(Run.Digest.Hex() == Recorded.Digest);
	}
}
