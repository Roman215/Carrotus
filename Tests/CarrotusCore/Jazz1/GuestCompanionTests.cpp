#include "Jazz1/Picture/PlayPicture.h"
#include "Support/GuestRange.h"

#include <catch_amalgamated.hpp>

#include <algorithm>
#include <memory>
#include <vector>

using namespace Carrotus;
using namespace Carrotus::Jazz1;

namespace
{
	/** From the first column and row to those behind the last. */
	struct FExtent
	{
		int32 Left = 1 << 20;
		int32 Top = 1 << 20;
		int32 Right = -(1 << 20);
		int32 Bottom = -(1 << 20);

		void Take(const FExtent& Other)
		{
			Left = std::min(Left, Other.Left);
			Top = std::min(Top, Other.Top);
			Right = std::max(Right, Other.Right);
			Bottom = std::max(Bottom, Other.Bottom);
		}
	};

	/** Where the pictures of some sprites are in this step. */
	std::vector<FExtent> PicturesOf(const Tests::FGuestLevel& Visit, std::initializer_list<uint8> Animations)
	{
		const FPlayWorld& World = Visit.World.Value();
		std::vector<FExtent> Found;
		for (const FPicture& Picture : std::span(Visit.Output->Pictures).first(static_cast<std::size_t>(Visit.Output->PictureCount)))
		{
			const bool bIsOne = Picture.Kind == EPicture::Sprite && std::ranges::any_of(Animations, [&](uint8 Animation)
			{
				const auto& Sprites = World.Level.Animations[Animation].Sprites;
				return std::ranges::find(Sprites, Picture.Sprite) != Sprites.end();
			});
			if (bIsOne)
			{
				const int32 X = Picture.Column * PixelsPerColumn + Picture.Shift;
				Found.push_back({X, Picture.Y, X + World.Sprites.Width(Picture.Sprite) * PixelsPerColumn, Picture.Y + World.Sprites.Height(Picture.Sprite)});
			}
		}
		return Found;
	}

	/** Who plays, from ear to toe; the largest of their pictures. */
	FExtent BodyOf(const Tests::FGuestLevel& Visit, const FImageSheet& Sheet)
	{
		std::vector<FFrameItem> Items;
		Visit.Guest->Show(Items);
		FExtent Body;
		int32 Most = 0;
		for (const FFrameItem& Item : Items)
		{
			if (Item.Kind != EFrameItem::Image)
			{
				continue;
			}
			const FImageSheet::FPlace Size = Sheet.Place(Item.Image);
			if (Size.Width * Size.Height > Most)
			{
				Most = Size.Width * Size.Height;
				Body = {Item.X + Item.OffsetX, Item.Y + Item.OffsetY, Item.X + Item.OffsetX + Size.Width, Item.Y + Item.OffsetY + Size.Height};
			}
		}
		REQUIRE(Most > 0);
		return Body;
	}
}

TEST_CASE("A shield goes around whoever plays, and the bird flies over their head", "[Jazz1][Jazz2][Guests]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	CARROTUS_REQUIRE_EDITION(SecondFolder, EEdition::Jazz2);
	const Tests::FJazz1Game Game = Tests::OpenJazz1(EEdition::Jazz1);
	for (const EHero Hero : Tests::SecondHeroes)
	{
		for (const EPlayStyle Style : {EPlayStyle::FirstGame, EPlayStyle::SecondGame})
		{
			CAPTURE(static_cast<int32>(Hero), static_cast<int32>(Style));
			const std::shared_ptr<IGuest> Guest = Tests::OpenAny(Hero, Style);
			FImageSheet Sheet;
			Guest->PutOn(Sheet);
			Tests::FGuestLevel Visit(Game, 0, 1, Guest);
			const FLevel& Level = Visit.World.Value().Level;
			Visit.PutAt(Tests::Flat);
			Visit.State->Player.ShieldHits = 4;
			Visit.State->Player.Bird = 1000;
			Visit.StepAlone(PlayKey::Right, 4);
			Visit.StepAlone(0, 100);
			FExtent Shield;
			FExtent Body;
			for (int32 Step = 0; Step < 64; ++Step)
			{
				Visit.StepAlone();
				const std::vector<FExtent> Orbs = PicturesOf(Visit, {Level.FullShieldAnimation});
				REQUIRE(Orbs.size() == 4);
				std::ranges::for_each(Orbs, [&Shield](const FExtent& Orb) { Shield.Take(Orb); });
				Body.Take(BodyOf(Visit, Sheet));
				const std::vector<FExtent> Birds = PicturesOf(Visit, {Level.BirdLeft, Level.BirdRight});
				REQUIRE(Birds.size() == 1);
				// It bobs up and down, and its feet may touch an ear.
				CHECK(Birds[0].Bottom <= Body.Top + 8);
			}
			CAPTURE(Shield.Left, Shield.Top, Shield.Right, Shield.Bottom, Body.Left, Body.Top, Body.Right, Body.Bottom);
			CHECK(Shield.Left < Body.Left);
			CHECK(Shield.Top < Body.Top);
			CHECK(Shield.Right > Body.Right);
			CHECK(Shield.Bottom > Body.Bottom);
		}
	}
}

TEST_CASE("The bird over a guest fires from where it is seen and hits what Jazz's would", "[Jazz1][Jazz2][Guests]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	CARROTUS_REQUIRE_EDITION(SecondFolder, EEdition::Jazz2);
	const Tests::FJazz1Game Game = Tests::OpenJazz1(EEdition::Jazz1);
	for (const EHero Hero : {EHero::Jazz, EHero::Lori})
	{
		CAPTURE(static_cast<int32>(Hero));
		// Jazz with the second game's weapons is a guest too, but looks as ever.
		Tests::FGuestRange Range(Game, Hero, EPlayStyle::FirstGame, 0);
		FPlayState& State = *Range.Visit.State;
		State.Player.Bird = 1000;
		State.Player.bBirdSees = true;
		const FLevel& Level = Range.Visit.World.Value().Level;
		int32 Raised = 0;
		int32 Shots = 0;
		for (int32 Step = 0; Step < 200; ++Step)
		{
			const auto CountOfShots = [&State] { return std::ranges::count_if(State.Shots, [](const FShot& Shot) { return Shot.Sprite != 0; }); };
			const auto Before = CountOfShots();
			Range.Step(Step % 20 < 10 ? PlayKey::Fire : 0, 1, 48);
			for (const FShot& Shot : State.Shots)
			{
				if (Shot.Sprite != 0 && CountOfShots() > Before && Shot.Owner == 0 && (Shot.Flags & FShot::KindMask) == Level.BirdShotKind)
				{
					++Shots;
					Raised = std::max<int32>(Raised, Shot.RowsRaised);
				}
			}
		}
		CHECK(Shots > 0);
		CHECK(Range.Taken > 0);
		CHECK(Raised == (Hero == EHero::Jazz ? 0 : GuestHeight::HeadAbove - 2));
	}
}
