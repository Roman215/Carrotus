#include "Jazz1/Bonus/BonusPicture.h"
#include "Jazz1/Formats/Recording.h"
#include "Support/BonusKeys.h"
#include "Support/Jazz1Game.h"
#include "Support/OracleDigest.h"

#include <memory>

using namespace Carrotus;
using namespace Carrotus::Jazz1;

namespace
{
	/** What happens while somebody plays. */
	enum class EHow : uint8
	{
		Played,
		Pause,
		Question,
		Leave,
		Won,
		/** By the game's own recording. */
		Recorded,
	};

	struct FPlayedStage
	{
		int32 Stage;
		int32 Difficulty;
		uint32 Seed;
		int32 FloorDetail;
		EHow How;
		std::size_t MostSteps;
		int32 Steps;
		std::string_view Digest;
	};

	/** The game's own recording of a bonus stage. */
	constexpr int32 RecordingNumber = 1;
	constexpr int32 HaltStep = 300;
	constexpr int32 AnswerStep = 340;
	constexpr int32 ShownEvery = 10;

	/** The original's values, made by the oracle. */
	constexpr std::array PlayedStages = std::to_array<FPlayedStage>({
		{0, 1, 300, 0, EHow::Played, 600, 600, "019679142b4dc608aaf74cfb65056949b3f3a9b0"},
		{1, 2, 301, 1, EHow::Pause, 600, 600, "40cf8f766904a8abba3fe804047a53990be3eac9"},
		{2, 3, 302, 2, EHow::Question, 600, 600, "032e09b9999ab1130152fab2654cf9ef362fb8fd"},
		{3, 0, 303, 0, EHow::Leave, 600, 404, "f8a3a963c70d5ec405b899637561d784a86b69f0"},
		{4, 1, 304, 1, EHow::Won, 600, 364, "488e56b7f3db935fb7793da451725f22894c4297"},
		{5, 2, 305, 2, EHow::Played, 600, 600, "b3fe1485f4d449cbc9f67c6660ac6adf8bd91f26"},
		{6, 3, 306, 0, EHow::Pause, 600, 600, "f9360acdcfb24186bd187dd3d4f6477de13b6f8b"},
		{7, 0, 307, 1, EHow::Question, 600, 600, "fea8f41615fffc40abdcabdd11f18a2f253d9d5f"},
		{8, 1, 308, 2, EHow::Leave, 600, 404, "3c4ae4e809f3ed7cf5a71dc492144e6cf1ea58d6"},
		{9, 2, 309, 0, EHow::Won, 600, 364, "35d9fbcf9932fdadba86b0aded29c8ec8b5a6b05"},
		{10, 3, 310, 1, EHow::Played, 600, 600, "36244689f8ab74a0cf4c20dc9344291be8cf4f1b"},
		{11, 0, 311, 2, EHow::Pause, 600, 600, "3b44678e12cfd45637f1a60a0c79c3d436d29cc0"},
		{12, 1, 312, 0, EHow::Question, 600, 600, "5e55686bf338ed137727361be65fb1ea8d3d782c"},
		{13, 2, 313, 1, EHow::Leave, 600, 404, "997315c47f6ca974840f3aefa26e6883eed8549d"},
		{14, 3, 314, 2, EHow::Won, 600, 364, "555eea0bb4c1db77d13273ad9a55643b5befba22"},
		{15, 0, 315, 0, EHow::Played, 600, 600, "04e85c9a05415055fdb5016747d66f2e3f940a8f"},
		{16, 1, 316, 1, EHow::Pause, 600, 600, "a10446bd3f78120a51bbc1f555232cb977b4e7cb"},
		{17, 2, 317, 2, EHow::Question, 600, 600, "b8cb2b8177e2d042877e6967feb4dc23cc2f4edd"},
		{18, 3, 318, 0, EHow::Leave, 600, 404, "a6fe93aecff257e4a434990c688a485b36d1b65b"},
		{19, 0, 319, 1, EHow::Won, 600, 364, "da2047db75c1ea539694d01ac17d06fd005fd490"},
		{20, 1, 320, 2, EHow::Played, 600, 600, "a9d8d8f73cbf67d77048cee56126adfd0733ea90"},
		{21, 2, 321, 0, EHow::Pause, 600, 600, "22ad32f2f9528c9fcbcbbb6c7d214d7cc3f6bbd1"},
		{22, 3, 322, 1, EHow::Question, 600, 600, "9e9ba00403388bdfed7b2330464f9b0cf5751e70"},
		{23, 0, 323, 2, EHow::Leave, 600, 404, "a1904b02fadc11fcd84a136f5e8a38a47387a161"},
		{24, 1, 324, 0, EHow::Won, 600, 364, "33e94ce567d94bd0cbbe1bbd17b0b78b4029c25c"},
		{25, 2, 325, 1, EHow::Played, 600, 600, "830aa37bbe936e4b335ca55bcadfe7236194465d"},
		{26, 3, 326, 2, EHow::Pause, 600, 600, "ae90f1e480b7e72bf3af5ff4bee72c28751ae06d"},
		{27, 0, 327, 0, EHow::Question, 600, 600, "77b66c4747b06f046585feb6fbf6313155463d0f"},
		{28, 1, 328, 1, EHow::Leave, 600, 404, "16d4c109a150b2f4bd7ec957a0066916a54f2b04"},
		{29, 2, 329, 2, EHow::Won, 600, 364, "bfa73f6556c08ad0b5fd22a0dd840bbf6f2e7133"},
		{20, 1, 420, 2, EHow::Played, 1500, 1095, "ad6555e0ec96a10472b34b43ce76445040f1817a"},
		{29, 1, 429, 2, EHow::Played, 1500, 1095, "c10980f3b7870055c231506f8fc9e30a1b7a0176"},
		{0, 1, 0, 2, EHow::Recorded, 6000, 3226, "61a3cc03aa4cc2cf6656051620cc61337d40fc4f"},
	});

	FBonusInput InputOf(EHow How, int32 Step, uint16 Keys)
	{
		FBonusInput Input;
		Input.Keys = Keys;
		const bool bAsks = How == EHow::Question || How == EHow::Leave;
		Input.bPauses = Step == HaltStep && How == EHow::Pause;
		Input.bGivesUp = Step == HaltStep && bAsks;
		Input.bAnyKey = Step == AnswerStep && (bAsks || How == EHow::Pause);
		Input.bYes = Input.bAnyKey && How == EHow::Leave;
		return Input;
	}

	void AddState(Tests::FOracleDigest& Digest, const FBonusState& S)
	{
		Digest.Add({static_cast<int32>(S.X), static_cast<int32>(S.Y), S.Angle, S.Turn, S.Speed, S.Height, S.Rise, S.Gems, S.SecondsLeft,
			S.Leaving, S.PlayerSprite, IsBonusOver(S) ? -1 : static_cast<int32>(S.End)});
	}
}

TEST_CASE("Every bonus stage plays and looks as the original's does", "[Jazz1][Oracle]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	const Tests::FJazz1Game Game = Tests::OpenJazz1(EEdition::Jazz1);
	const auto State = std::make_unique<FBonusState>();
	const auto Output = std::make_unique<FBonusOutput>();
	FCanvas Canvas;
	for (const FPlayedStage& Played : PlayedStages)
	{
		CAPTURE(Played.Stage, Played.Difficulty, Played.Seed);
		TResult<FBonusWorld> World = LoadBonusWorld(Folder, Played.Stage);
		REQUIRE(World);
		std::vector<uint16> Script = Tests::BonusKeys(Played.Seed, Played.MostSteps);
		if (Played.How == EHow::Recorded)
		{
			World->Demo = ReadRecording(Folder.Read(RecordingFile(RecordingNumber)).Value()).Value().Keys;
			Script.assign(Played.MostSteps, 0);
		}
		FBonusPicture Picture(World.Value(), Game.Tables.BonusWords);
		Picture.SetFloorDetail(static_cast<EFloorDetail>(Played.FloorDetail));
		StartBonus(World.Value(), static_cast<EDifficulty>(Played.Difficulty), *State, *Output);
		Picture.Begin(*State, *Output);
		Tests::FOracleDigest Digest;
		int32 Steps = 0;
		for (const uint16 Keys : Script)
		{
			if (Steps == HaltStep && Played.How == EHow::Won)
			{
				State->Gems = World.Value().Map.Gems;
			}
			StepBonus(World.Value(), *State, InputOf(Played.How, Steps, Keys), *Output);
			Picture.Step(*State, *Output);
			AddState(Digest, *State);
			if (++Steps % ShownEvery == 0)
			{
				Picture.Draw(1.0, Canvas);
				Digest.AddBytes(Canvas.Numbers);
				for (const FColour& Colour : Picture.Colours())
				{
					Digest.AddBytes(Colour);
				}
			}
			if (IsBonusOver(*State))
			{
				break;
			}
		}
		CHECK(Steps == Played.Steps);
		CHECK(Digest.Hex() == Played.Digest);
	}
}
