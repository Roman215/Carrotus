#include "Guests/BonusGuest.h"
#include "Jazz1/Bonus/BonusPicture.h"
#include "Support/BonusKeys.h"
#include "Support/Jazz1Game.h"

#include <algorithm>
#include <catch_amalgamated.hpp>
#include <memory>

using namespace Carrotus;
using namespace Carrotus::Jazz1;

namespace
{
	constexpr int32 StageCount = 30;
	/** Jazz's pictures come first. */
	constexpr std::size_t PictureCount = 0x2e;

	bool IsGuestColour(int32 Number) { return Number >= static_cast<int32>(FBonusWorld::GuestColours) && Number < static_cast<int32>(FBonusWorld::GuestColours) + 16; }

	std::ptrdiff_t PaintedPixels(const FBonusSprite& Sprite)
	{
		return std::ranges::count_if(Sprite.Pixels, [](int16 Pixel) { return Pixel >= 0; });
	}

	/** The row the feet are in. */
	int32 LowestRow(const FBonusSprite& Sprite)
	{
		const auto Last = std::find_if(Sprite.Pixels.rbegin(), Sprite.Pixels.rend(), [](int16 Pixel) { return Pixel >= 0; });
		return static_cast<int32>(Sprite.Pixels.rend() - Last - 1) / Sprite.Width;
	}
}

TEST_CASE("Spaz and Lori have a picture for each that Jazz has in the bonus stages", "[Jazz1][Guest]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	const EHero Hero = GENERATE(EHero::Spaz, EHero::Lori);
	const TResult<FBonusWorld> Jazz = LoadBonusWorld(Folder, 0);
	REQUIRE(Jazz);
	FBonusWorld World = Jazz.Value();
	ShowInBonusStage(Hero, World);
	CHECK(World.bHasGuest);

	int32 Pictures = 0;
	for (std::size_t Number = 0; Number < World.Sprites.Sprites.size(); ++Number)
	{
		CAPTURE(Number);
		const FBonusSprite& His = Jazz.Value().Sprites.Sprites[Number];
		const FBonusSprite& Theirs = World.Sprites.Sprites[Number];
		if (Number >= PictureCount || PaintedPixels(His) < 200)
		{
			CHECK((Theirs.Pixels == His.Pixels));
			continue;
		}
		++Pictures;
		CHECK((Theirs.Pixels != His.Pixels));
		CHECK(PaintedPixels(Theirs) > 1000);
		CHECK(std::ranges::any_of(Theirs.Pixels, IsGuestColour));
		CHECK(std::abs(LowestRow(Theirs) - LowestRow(His)) <= 14);
	}
	CHECK(Pictures == 43);
}

TEST_CASE("Either game's Jazz is seen in the bonus stages as he always was", "[Jazz1][Guest]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	const TResult<FBonusWorld> Jazz = LoadBonusWorld(Folder, 0);
	REQUIRE(Jazz);
	for (const EHero Hero : {EHero::Jazz, EHero::SecondJazz})
	{
		FBonusWorld World = Jazz.Value();
		ShowInBonusStage(Hero, World);
		CHECK_FALSE(World.bHasGuest);
		CHECK(World.Ground.Colours == Jazz.Value().Ground.Colours);
		CHECK(World.Sprites.Sprites[0].Pixels == Jazz.Value().Sprites.Sprites[0].Pixels);
	}
}

TEST_CASE("No bonus stage paints with the colours that a guest brings", "[Jazz1][Guest]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	for (int32 Stage = 0; Stage < StageCount; ++Stage)
	{
		CAPTURE(Stage);
		const TResult<FBonusWorld> World = LoadBonusWorld(Folder, Stage);
		REQUIRE(World);
		CHECK(std::ranges::none_of(World.Value().Ground.Tiles, IsGuestColour));
		CHECK(std::ranges::none_of(World.Value().Ground.Horizon, IsGuestColour));
		CHECK(std::ranges::none_of(World.Value().Sprites.Sprites, [](const FBonusSprite& Sprite) { return std::ranges::any_of(Sprite.Pixels, IsGuestColour); }));
	}
}

TEST_CASE("A guest's colours stand still while the stage's go round, and the stage is played as with Jazz", "[Jazz1][Guest]")
{
	constexpr std::size_t StageRing = 0xe0;
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	const Tests::FJazz1Game Game = Tests::OpenJazz1(EEdition::Jazz1);
	const TResult<FBonusWorld> Jazz = LoadBonusWorld(Folder, 0);
	REQUIRE(Jazz);
	FBonusWorld World = Jazz.Value();
	ShowInBonusStage(EHero::Lori, World);
	FBonusPicture Hers(World, Game.Tables.BonusWords);
	FBonusPicture His(Jazz.Value(), Game.Tables.BonusWords);
	const auto State = std::make_unique<FBonusState>();
	const auto Output = std::make_unique<FBonusOutput>();
	StartBonus(World, EDifficulty::Medium, *State, *Output);
	Hers.Begin(*State, *Output);
	His.Begin(*State, *Output);

	constexpr int32 AfterFade = 150;
	FColourSet Before{};
	FCanvas One;
	FCanvas Other;
	int32 Step = 0, Turned = 0;
	for (const uint16 Keys : Tests::BonusKeys(5, 400))
	{
		StepBonus(World, *State, {Keys}, *Output);
		Hers.Step(*State, *Output);
		His.Step(*State, *Output);
		if (++Step < AfterFade)
		{
			continue;
		}
		const FColourSet Now = Hers.Colours();
		if (Step > AfterFade)
		{
			CHECK(std::equal(Now.begin() + FBonusWorld::GuestColours, Now.begin() + FBonusWorld::GuestColours + 16, Before.begin() + FBonusWorld::GuestColours));
			Turned += Now[StageRing] != Before[StageRing] ? 1 : 0;
		}
		Before = Now;
		Hers.Draw(1.0, One);
		His.Draw(1.0, Other);
		// Beside the player both see the same.
		constexpr int32 ColumnsBeside = 100;
		bool bSame = true;
		for (int32 Row = 0; Row < One.Height; ++Row)
		{
			const auto First = static_cast<std::ptrdiff_t>(Row) * One.Width;
			bSame = bSame && std::equal(One.Numbers.begin() + First, One.Numbers.begin() + First + ColumnsBeside, Other.Numbers.begin() + First);
		}
		CHECK(bSame);
	}
	CHECK(Turned > 20);
}
