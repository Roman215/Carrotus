#include "Jazz2/Mods/GameArt.h"
#include "Jazz2/Mods/Look.h"
#include "Jazz2/Play/Game.h"
#include "Mods/Characters.h"
#include "Mods/ModFiles.h"
#include "Sound/Wave.h"

#include "Support/Jazz2Game.h"
#include "Support/OwnCharacter.h"
#include "Support/PlayerGames.h"
#include "Support/ScratchFolder.h"

#include <catch_amalgamated.hpp>

#include <algorithm>
#include <format>

using namespace Carrotus;
using namespace Carrotus::Jazz2;

namespace
{
	constexpr int32 JazzVoice = 57;

	/** What was otherwise with a look than without. */
	struct FSeen
	{
		int32 Pictures = 0;
		int32 OwnWords = 0;
		int32 UsualWords = 0;
	};
}

TEST_CASE("Who wears a look plays as without one, but is seen and heard as themselves", "[Jazz2][Mods]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	const Tests::FJazz2Game Game = Tests::OpenJazz2(EEdition::Jazz2);
	const Tests::FScratchFolder Files("Look");
	Tests::WriteCharacter(Files, "Pink", Mods::EPlaysLike::Jazz);
	Tests::WritePink(Files, Game, "Pink", AnimationSet::Jazz);
	Tests::WritePink(Files, Game, "Pink", AnimationSet::Explosions, std::array{FaceOf(Character::Jazz)});
	const std::shared_ptr<const FAnimationSet> Voice = Game.Animations.ReadSet(JazzVoice).Value();
	Sound::FWave Wave;
	Wave.Rate = 22050;
	Wave.Values = {1, 2, 3};
	for (std::size_t Number = 0; Number < Voice->Samples.size(); ++Number)
	{
		Files.Write(std::format("Characters/Pink/sounds/{}/{}.wav", JazzVoice, Number), Tests::TextOf(Sound::WriteWave(Wave)));
	}
	const Mods::FCast Cast = Mods::FCast::Find(Files.Path, {});
	REQUIRE(Cast.Count() == 1);
	TResult<FLook> Read = ReadLook(FSetsColours::Read(Game.Folder).Value(), Game.Animations, *Cast.Get(1));
	REQUIRE(Read);
	CHECK(Cast.Get(1)->Files->Notes().empty());
	CHECK(Read->Colours.AtNumbers().count() == 1);
	REQUIRE(Read->Sets.size() == 3);
	Read->FirstSample = 5000;
	const auto FirstOfVoice = static_cast<int32>(Voice->FirstSample);
	const auto EndOfVoice = static_cast<int32>(Voice->FirstSample + Voice->Samples.size());
	const auto Look = std::make_shared<const FLook>(std::move(Read.Value()));
	CHECK(Look->SampleFor(FirstOfVoice - 1) == std::nullopt);
	CHECK(Look->SampleFor(EndOfVoice) == std::nullopt);
	const int32 FirstOfOwn = Look->SampleFor(FirstOfVoice).value();
	CHECK(Look->Samples()[static_cast<std::size_t>(FirstOfOwn - Look->FirstSample) + 2].Values == Wave.Values);

	// Only the second of the two is ever hurt.
	constexpr std::size_t Steps = 6000;
	const std::array Keys{Tests::HeldKeys(5, Steps), Tests::HeldKeys(11, Steps)};
	const std::array Entrants{FEntrant{.Character = Character::Jazz}, FEntrant{.Character = Character::Jazz}};
	const FPlayWorld Plain = Tests::LoadLevel(Game, "Castle1", EGameMode::Cooperative, 1, 2);
	std::array<FPlayState, 2> States;
	std::array<FPlayOutput, 2> Outputs;
	const auto PlayBoth = [&](const FPlayWorld& Dressed) {
		BeginLevel(Plain, States[0], Entrants);
		BeginLevel(Dressed, States[1], Entrants);
		FSeen Seen;
		for (std::size_t Step = 0; Step < Steps; ++Step)
		{
			const std::array Inputs{Keys[0][Step], Keys[1][Step]};
			StepGame(Plain, States[0], Outputs[0], Inputs);
			StepGame(Dressed, States[1], Outputs[1], Inputs);
			REQUIRE(FRandomNumbers(States[0].Random).Next() == FRandomNumbers(States[1].Random).Next());
			REQUIRE(Outputs[0].Pictures.size() == Outputs[1].Pictures.size());
			for (std::size_t Index = 0; Index < Outputs[0].Pictures.size(); ++Index)
			{
				const int32 Usual = Outputs[0].Pictures[Index].Frame;
				const int32 Shown = Outputs[1].Pictures[Index].Frame;
				if (Usual != Shown)
				{
					REQUIRE(Shown == Dressed.Bank.Seen(1, Usual));
					REQUIRE(Dressed.Bank.LookOf(Shown) == 1);
					REQUIRE(Dressed.Bank.LookOf(Usual) == 0);
					++Seen.Pictures;
				}
			}
			REQUIRE(Outputs[0].Sounds.size() == Outputs[1].Sounds.size());
			for (std::size_t Index = 0; Index < Outputs[0].Sounds.size(); ++Index)
			{
				const FSoundOrder& Usual = Outputs[0].Sounds[Index];
				const FSoundOrder& Heard = Outputs[1].Sounds[Index];
				if (Usual.Kind == FSoundOrder::EKind::Starts && Usual.Sample >= FirstOfVoice && Usual.Sample < EndOfVoice)
				{
					const bool bOwn = Heard.Sample == FirstOfOwn + Usual.Sample - FirstOfVoice;
					REQUIRE((bOwn || Heard.Sample == Usual.Sample));
					++(bOwn ? Seen.OwnWords : Seen.UsualWords);
				}
				else
				{
					REQUIRE(Heard.Sample == Usual.Sample);
				}
			}
		}
		for (std::size_t Index = 0; Index < Entrants.size(); ++Index)
		{
			const FPlayer& One = States[0].Players[Index];
			const FPlayer& Other = States[1].Players[Index];
			CHECK((One.X == Other.X && One.Y == Other.Y && One.Score == Other.Score && One.Frame == Other.Frame));
		}
		CHECK(Seen.Pictures > 1000);
		return Seen;
	};
	const FSeen OnFirst = PlayBoth(Tests::LoadLevel(Game, "Castle1", EGameMode::Cooperative, 1, 2, {}, {Look, nullptr}));
	CHECK(OnFirst.OwnWords == 0);
	CHECK(OnFirst.UsualWords > 0);
	const FPlayWorld Dressed = Tests::LoadLevel(Game, "Castle1", EGameMode::Cooperative, 1, 2, {}, {nullptr, Look});
	CHECK(Dressed.Wears == std::array<int32, MostPlayers>{0, 1});
	const FSeen OnSecond = PlayBoth(Dressed);
	CHECK(OnSecond.OwnWords == OnFirst.UsualWords);
	CHECK(OnSecond.UsualWords == 0);

	// Drawn, they are seen in their colour, and the other is not.
	FPlayPicture Picture(Dressed, Tests::ReadArt(Game));
	Picture.Step(States[1], Outputs[1]);
	const FFrame& Frame = Picture.Latest();
	const auto IsPink = [](const FColourSet& Set) { return std::ranges::any_of(Set, [](const FColour& Each) { return Each == Tests::Pink; }); };
	CHECK(std::ranges::count_if(Frame.Colours, IsPink) == 1);
}
