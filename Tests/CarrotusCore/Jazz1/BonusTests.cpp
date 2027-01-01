#include "Jazz1/Bonus/BonusPicture.h"
#include "Support/BonusKeys.h"
#include "Support/Jazz1Game.h"

#include <algorithm>
#include <memory>

using namespace Carrotus;
using namespace Carrotus::Jazz1;

namespace
{
	constexpr int32 StageCount = 30;

	std::vector<uint8> Middle(const FCanvas& Canvas)
	{
		std::vector<uint8> Numbers;
		for (int32 Row = 0; Row < Canvas.Height; ++Row)
		{
			const auto From = Canvas.Numbers.begin() + static_cast<std::ptrdiff_t>(Row) * Canvas.Width + (Canvas.Width - PictureWidth) / 2;
			Numbers.insert(Numbers.end(), From, From + PictureWidth);
		}
		return Numbers;
	}
}

TEST_CASE("Every bonus stage of the first game can be read", "[Jazz1]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	for (int32 Number = 0; Number < StageCount; ++Number)
	{
		CAPTURE(Number);
		const TResult<FBonusWorld> World = LoadBonusWorld(Folder, Number);
		REQUIRE(World);
		const FBonusMap& Map = World.Value().Map;
		CHECK(Map.Seconds > 0);
		CHECK(Map.Gems > 0);
		for (std::size_t Kind = 1; Kind < Map.Kinds.size(); ++Kind)
		{
			const bool bPlaced = std::find(Map.Objects.begin(), Map.Objects.end(), static_cast<uint8>(Kind)) != Map.Objects.end();
			const FBonusAnimation& Animation = Map.Animations[Map.Kinds[Kind].Animation];
			for (std::size_t Frame = 0; bPlaced && Frame < Animation.FrameCount; ++Frame)
			{
				REQUIRE(Animation.Sprites[Frame] < World.Value().Sprites.Sprites.size());
				CHECK(World.Value().Sprites.Sprites[Animation.Sprites[Frame]].bScaled);
			}
		}
	}
	CHECK_FALSE(LoadBonusWorld(Folder, StageCount));
}

TEST_CASE("A wide view of a bonus stage has the original's in its middle", "[Jazz1]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	const bool bWholeGround = GENERATE(false, true);
	const Tests::FJazz1Game Game = Tests::OpenJazz1(EEdition::Jazz1);
	TResult<FBonusWorld> World = LoadBonusWorld(Folder, 0);
	REQUIRE(World);
	// What stands half beyond the original's edge is whole in the wide view.
	std::fill(World.Value().Map.Objects.begin(), World.Value().Map.Objects.end(), uint8{0});
	FBonusPicture Narrow(World.Value(), Game.Tables.BonusWords);
	FBonusPicture Wide(World.Value(), Game.Tables.BonusWords);
	const auto State = std::make_unique<FBonusState>();
	const auto Output = std::make_unique<FBonusOutput>();
	StartBonus(World.Value(), EDifficulty::Medium, *State, *Output);
	Wide.SetWidth(710);
	Narrow.SetWholeGround(bWholeGround);
	Wide.SetWholeGround(bWholeGround);
	Narrow.Begin(*State, *Output);
	Wide.Begin(*State, *Output);
	FCanvas One;
	FCanvas Other;
	int32 Step = 0;
	for (const uint16 Keys : Tests::BonusKeys(5, 800))
	{
		StepBonus(World.Value(), *State, {Keys}, *Output);
		Narrow.Step(*State, *Output);
		Wide.Step(*State, *Output);
		// Words that are wiped away have a longer way to go in the wide view.
		if (++Step % 25 != 0 || Output->Wipe > 0)
		{
			continue;
		}
		CAPTURE(Step);
		for (const double Alpha : {1.0, 0.5})
		{
			Narrow.Draw(Alpha, One);
			Wide.Draw(Alpha, Other);
			REQUIRE(One.Width == PictureWidth);
			REQUIRE(Other.Width == 710);
			CHECK(Middle(Other) == One.Numbers);
		}
	}
}

TEST_CASE("With its fix the ground of a bonus stage is right to the horizon, and the same at the player's feet", "[Jazz1]")
{
	constexpr int32 FirstNearRow = 160;
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	const Tests::FJazz1Game Game = Tests::OpenJazz1(EEdition::Jazz1);
	const TResult<FBonusWorld> World = LoadBonusWorld(Folder, 0);
	REQUIRE(World);
	FBonusPicture Original(World.Value(), Game.Tables.BonusWords);
	FBonusPicture Fixed(World.Value(), Game.Tables.BonusWords);
	Fixed.SetWholeGround(true);
	const auto State = std::make_unique<FBonusState>();
	const auto Output = std::make_unique<FBonusOutput>();
	StartBonus(World.Value(), EDifficulty::Medium, *State, *Output);
	Original.Begin(*State, *Output);
	Fixed.Begin(*State, *Output);
	FCanvas One;
	FCanvas Other;
	int32 Changed = 0;
	for (const uint16 Keys : Tests::BonusKeys(5, 800))
	{
		StepBonus(World.Value(), *State, {Keys}, *Output);
		Original.Step(*State, *Output);
		Fixed.Step(*State, *Output);
		Original.Draw(1.0, One);
		Fixed.Draw(1.0, Other);
		REQUIRE(One.Numbers.size() == Other.Numbers.size());
		const auto Near = static_cast<std::ptrdiff_t>(FirstNearRow) * PictureWidth;
		CHECK(std::equal(One.Numbers.begin() + Near, One.Numbers.end(), Other.Numbers.begin() + Near));
		Changed += One.Numbers != Other.Numbers ? 1 : 0;
	}
	CHECK(Changed > 0);
}
