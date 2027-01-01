#include "Settings/PlayerSettings.h"
#include "Support/Jazz2Game.h"

#include <algorithm>
#include <catch_amalgamated.hpp>
#include <cstring>
#include <memory>

using namespace Carrotus;
using namespace Carrotus::Jazz2;

namespace
{
	/** A level played with some of the original's mistakes put right. */
	struct FFixedPlay
	{
		FFixedPlay(FPlayWorld InWorld, const FPlayFixes& Fixes, FDisplaySize Size = {640, 480}) : World(std::move(InWorld))
		{
			World.Fixes = Fixes;
			const std::array Entrants{FEntrant{}, FEntrant{.Character = Character::Spaz}};
			BeginLevel(World, *State, std::span(Entrants).first(static_cast<std::size_t>(World.PlayerCount)));
			FitViews(World, *State, Size.Width, Size.Height, true);
		}

		void Step(const FPlayerInput& Input = {}, FPlayRequest Request = {})
		{
			const std::array Inputs{Input, FPlayerInput{}};
			StepGame(World, *State, Output, std::span(Inputs).first(static_cast<std::size_t>(World.PlayerCount)), Request);
		}
		FPlayer& Player() { return State->Players[0]; }
		int32 CountParticles(uint8 Kind) const { return static_cast<int32>(std::ranges::count(State->Particles, Kind, &FParticle::Kind)); }

		FPlayWorld World;
		std::unique_ptr<FPlayState> State = std::make_unique<FPlayState>();
		FPlayOutput Output;
	};

	/** The numbers of the things that are not the same in both. */
	std::vector<std::size_t> Differing(const FPlayState& A, const FPlayState& B)
	{
		std::vector<std::size_t> Numbers;
		for (std::size_t Index = 0; Index < A.Objects.size(); ++Index)
		{
			if (std::memcmp(&A.Objects[Index], &B.Objects[Index], sizeof(FObject)) != 0)
			{
				Numbers.push_back(Index);
			}
		}
		return Numbers;
	}

	constexpr int32 StepsOfDeath = 0x15e;
}

TEST_CASE("With its fix a hundred gems bring the life they are announced with", "[Jazz2]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	const Tests::FJazz2Game Game = Tests::OpenJazz2(EEdition::Jazz2);
	// Full of gems, but played alone.
	FFixedPlay Original(Tests::LoadLevel(Game, "treasur1"), {});
	FFixedPlay Fixed(Tests::LoadLevel(Game, "treasur1"), {.bLifeForGems = true});
	Original.Player().Gems[0] = 99;
	Fixed.Player().Gems[0] = 99;
	const auto Life = [](FFixedPlay& Play) { return std::ranges::find(Play.Player().Messages, FMessage::Life, &FMessage::Kind); };
	int32 Taken = 0;
	int32 Told = 0;
	for (const FPlayerInput& Input : Tests::HeldKeys(7, 3000))
	{
		const int32 Before = Fixed.Player().Gems[0];
		Original.Step(Input);
		Fixed.Step(Input);
		REQUIRE(Fixed.Player().Gems[0] == Original.Player().Gems[0]);
		Taken += Fixed.Player().Gems[0] > Before ? 1 : 0;
		REQUIRE(Fixed.Player().Lives == Original.Player().Lives + (Taken > 0 ? 1 : 0));
		if (const auto Message = Life(Fixed); Message != Fixed.Player().Messages.end())
		{
			CHECK(Message->Time > FMessage::LifeEnds);
			CHECK(Message->Time <= 2 * FMessage::LifeArrives);
			++Told;
		}
	}
	// Those after the hundredth are gems like any other.
	CHECK(Taken > 1);
	CHECK(Told > FMessage::LifeArrives);
	CHECK(Told < 2 * FMessage::LifeArrives);
}

TEST_CASE("Spraying pepper turns others round, and with its fix nobody", "[Jazz2]")
{
	constexpr int8 Pepper = 8;
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	const Tests::FJazz2Game Game = Tests::OpenJazz2(EEdition::Jazz2);
	FFixedPlay Original(Tests::LoadLevel(Game, "carrot1"), {});
	FFixedPlay Fixed(Tests::LoadLevel(Game, "carrot1"), {.bPepperAlone = true});
	Fixed.Step({}, {.Cheat = ECheat::EverythingSafely});
	Fixed.Step({}, {.Weapon = Pepper});
	REQUIRE(Fixed.Player().Weapon == Pepper - 1);
	int32 Sprayed = 0;
	int32 Turned = 0;
	for (int32 Step = 0; Step < 600; ++Step)
	{
		// The same step is taken by both, so that nothing differs but what this one does.
		*Original.State = *Fixed.State;
		const FPlayerInput Input{.X = static_cast<int8>(Step % 200 < 100 ? -1 : 1), .bFire = true};
		Original.Step(Input);
		Fixed.Step(Input);
		Sprayed += static_cast<int32>(std::ranges::count(Fixed.State->Objects, EBehaviour::Pepper, &FObject::Behaviour));
		for (const std::size_t Index : Differing(*Original.State, *Fixed.State))
		{
			CAPTURE(Step, Index);
			CHECK((Index <= 0x10 || (Index > 0x1f0 && Index <= 0x210)));
			++Turned;
		}
	}
	CHECK(Sprayed > 100);
	CHECK(Turned > 0);
}

TEST_CASE("With its fix it still snows after a death", "[Jazz2]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::ChristmasChronicles);
	const Tests::FJazz2Game Game = Tests::OpenJazz2(EEdition::ChristmasChronicles);
	const bool bFixed = GENERATE(false, true);
	FFixedPlay Playing(Tests::LoadLevel(Game, "xmas1"), {.bSnowGoesOn = bFixed});
	const auto PlayOn = [&Playing](int32 Steps)
	{
		for (int32 Step = 0; Step < Steps; ++Step)
		{
			Playing.Step();
		}
	};
	PlayOn(300);
	CHECK(Playing.CountParticles(ParticleKind::Snowflake) > 50);
	Playing.Step({}, {.Cheat = ECheat::Die});
	CHECK(Playing.Player().Health == 0);
	PlayOn(StepsOfDeath + 600);
	REQUIRE(Playing.Player().Health > 0);
	const int32 Flakes = Playing.CountParticles(ParticleKind::Snowflake);
	CHECK((bFixed ? Flakes > 50 : Flakes == 0));
}

TEST_CASE("It snows as thickly in a wide view of a level", "[Jazz2]")
{
	constexpr FDisplaySize Narrow{640, 480};
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::ChristmasChronicles);
	const Tests::FJazz2Game Game = Tests::OpenJazz2(EEdition::ChristmasChronicles);
	const auto Snow = [&Game](FDisplaySize Size)
	{
		FFixedPlay Playing(Tests::LoadLevel(Game, "xmas1"), {}, Size);
		int32 Flakes = 0;
		int32 Most = 0;
		for (int32 Step = 0; Step < 600; ++Step)
		{
			Playing.Step({.X = static_cast<int8>(Step / 100 % 2)});
			Flakes += Step >= 300 ? Playing.CountParticles(ParticleKind::Snowflake) : 0;
			Most = std::max(Most, static_cast<int32>(Playing.State->Particles.size()) - Playing.CountParticles(0));
		}
		// Other things need some of them too.
		CHECK(Most < FPlayState::MostParticles * 3 / 4);
		return static_cast<double>(Flakes) / (Size.Width * Size.Height);
	};
	const double Usual = Snow(Narrow);
	CHECK(Usual > 0.0);
	for (const FDisplaySize Size : {FDisplaySize{1706, 480}, FDisplaySize{1120, 480}})
	{
		CAPTURE(Size.Width);
		const double Wide = Snow(Size);
		CHECK(Wide > Usual * 0.75);
		CHECK(Wide < Usual * 1.25);
	}
}

TEST_CASE("With its fix who dies lets go of the flag", "[Jazz2]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	const Tests::FJazz2Game Game = Tests::OpenJazz2(EEdition::Jazz2);
	const bool bFixed = GENERATE(false, true);
	FFixedPlay Playing(Tests::LoadLevel(Game, "capture1", EGameMode::CaptureTheFlag, 1, 2), {.bFlagDrops = bFixed});
	Playing.Step();
	FPlayer& P = Playing.Player();
	REQUIRE(P.Team != Playing.State->Players[1].Team);
	const auto Others = static_cast<std::size_t>(1 - P.Team);
	// Bases are awake wherever the players are.
	for (int32 Step = 0; Step < 10 && Playing.State->FlagHolders[Others] == 0; ++Step)
	{
		const FObject& Base = Playing.State->Objects[static_cast<std::size_t>(Playing.State->FlagBases[Others])];
		REQUIRE(Base.Behaviour == EBehaviour::FlagBase);
		P.X = Base.HomeX;
		P.Y = Base.HomeY;
		Playing.Step();
	}
	REQUIRE(Playing.State->FlagHolders[Others] == ObjectMaker::FirstPlayer);
	P.Health = 0;
	for (int32 Step = 0; Step < 10; ++Step)
	{
		Playing.Step();
	}
	CHECK(P.DeathTime > 0);
	// Nor does the flag they lie beside go back to them.
	CHECK((Playing.State->FlagHolders[Others] == 0) == bFixed);
}
