#include "Jazz1/Picture/PlayPicture.h"
#include "Shell/GameShell.h"
#include "Support/GuestVisit.h"

#include <catch_amalgamated.hpp>

#include <algorithm>
#include <memory>
#include <set>
#include <string>

using namespace Carrotus;
using namespace Carrotus::Jazz1;
using Tests::FGuestLevel;
using Tests::Invite;
using Tests::SecondHeroes;

namespace
{
	namespace Kind
	{
		constexpr uint8 Life = 4;
		constexpr uint8 Checkpoint = 0x0a;
		constexpr uint8 EndSign = 0x1b;
	}

	constexpr int32 TileSize = 32;

	const FEvent& EventAt(const FLevel& Level, std::size_t Place)
	{
		return Level.Events[static_cast<std::size_t>((Level.Grid[Place] & Tile::EventMask) >> 8)];
	}

	/** A level with somebody in it, and its picture. */
	struct FSeenLevel
	{
		FSeenLevel(const Tests::FJazz1Game& Game, int32 World, int32 Number, std::shared_ptr<IGuest> Guest)
			: Visit(Game, World, Number, std::move(Guest)), Art(LoadPlayArt(Game.Folder, Visit.World.Value()))
		{
			REQUIRE(Art);
			Picture = std::make_unique<FPlayPicture>(Visit.World.Value(), Art.Value());
			Picture->SetGuest(*Visit.State, Visit.Guest.get());
			Picture->Begin(*Visit.State);
		}

		const FLevel& Level() const { return Visit.World.Value().Level; }

		void Step(int32 Keys = 0)
		{
			Visit.Step(Keys);
			Picture->Step(*Visit.State, *Visit.Output);
		}

		/** Looks at a tile without going there. */
		void LookAt(std::size_t Place)
		{
			FCamera& Camera = Visit.State->Camera;
			Camera.X = static_cast<int16>(std::clamp(static_cast<int32>(Place) / LevelRows * TileSize - 160, 0, LevelColumns * TileSize - PictureWidth));
			Camera.Y = static_cast<int16>(std::clamp(static_cast<int32>(Place) % LevelRows * TileSize - 80, 0, LevelRows * TileSize - PlayHeight));
			Picture->Begin(*Visit.State);
			Picture->Step(*Visit.State, Nothing);
		}

		/** What is drawn of the level itself on a tile, in the level's colours or a guest's. */
		std::vector<FFrameItem> ItemsOn(std::size_t Place, uint8 Colours) const
		{
			const int32 X = static_cast<int32>(Place) / LevelRows * TileSize;
			const int32 Y = static_cast<int32>(Place) % LevelRows * TileSize;
			std::vector<FFrameItem> Found;
			std::ranges::copy_if(Picture->Latest().Items, std::back_inserter(Found),
				[&](const FFrameItem& Item)
				{
					return Item.Kind == EFrameItem::Image && Item.Key == 0 && Item.Ink.Colours == Colours && Item.X >= X && Item.X < X + TileSize && Item.Y >= Y && Item.Y < Y + TileSize;
				});
			return Found;
		}

		FGuestLevel Visit;
		TResult<FPlayArt> Art;
		std::unique_ptr<FPlayPicture> Picture;
		FPlayOutput Nothing;
	};

	/** Puts a thing of a kind into the first gap of the second level, which is out of sight at its start. */
	void PutAhead(FSeenLevel& Seen, uint8 Wanted)
	{
		constexpr std::size_t Gap = 14 * LevelRows + 8;
		const auto Event = std::ranges::find(Seen.Level().Events, Wanted, &FEvent::Kind);
		REQUIRE(Event != Seen.Level().Events.end());
		uint16& Word = Seen.Visit.State->Grid[Gap];
		Word = static_cast<uint16>((Word & ~Tile::EventMask) | ((Event - Seen.Level().Events.begin()) << 8));
	}
}

TEST_CASE("Checkpoints and ends of levels show the face of who plays", "[Jazz1][Jazz2][Guests]")
{
	CARROTUS_REQUIRE_EDITION(SecondFolder, EEdition::Jazz2);
	const EEdition Edition = GENERATE(EEdition::Jazz1, EEdition::HolidayHare95);
	CARROTUS_REQUIRE_EDITION(Folder, Edition);
	const Tests::FJazz1Game Game = Tests::OpenJazz1(Edition);
	const std::shared_ptr<IGuest> Lori = Invite(EHero::Lori);
	int32 Signs = 0;
	std::set<std::string> Others;
	for (int32 World = 0; World <= 52; ++World)
	{
		for (int32 Number = 0; Folder.Has("level" + std::to_string(Number) + (World < 10 ? ".00" : ".0") + std::to_string(World)); ++Number)
		{
			CAPTURE(World, Number);
			FSeenLevel Seen(Game, World, Number, Lori);
			std::set<int32> Known;
			for (std::size_t Place = 0; Place < Seen.Level().Grid.size(); ++Place)
			{
				const uint8 Kind = EventAt(Seen.Level(), Place).Kind;
				if ((Kind != Kind::Checkpoint && Kind != Kind::EndSign) || !Known.insert(Seen.Level().Grid[Place] & Tile::BlockMask).second)
				{
					continue;
				}
				Seen.LookAt(Place);
				if (Seen.ItemsOn(Place, IGuest::OwnColours).size() == 1)
				{
					++Signs;
				}
				else
				{
					Others.insert(std::to_string(World) + "-" + std::to_string(Number));
				}
			}
		}
	}
	const bool bFirst = Edition == EEdition::Jazz1;
	CHECK(Signs == (bFirst ? 68 : 5));
	// One checkpoint stands where the level has no sign.
	CHECK(Others == (bFirst ? std::set<std::string>{"21-0"} : std::set<std::string>{}));
}

TEST_CASE("Jazz's face is left where he plays himself", "[Jazz1][Jazz2][Guests]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	CARROTUS_REQUIRE_EDITION(SecondFolder, EEdition::Jazz2);
	constexpr int32 PosterBlock = 0x35;
	const Tests::FJazz1Game Game = Tests::OpenJazz1(EEdition::Jazz1);
	FSeenLevel Seen(Game, 0, 0, Invite(EHero::Lori));
	const auto PlaceOf = [&Seen](auto Is)
	{
		const std::vector<uint16>::difference_type Place = std::ranges::find_if(Seen.Level().Grid, Is) - Seen.Level().Grid.begin();
		return static_cast<std::size_t>(Place);
	};
	const std::size_t Sign = PlaceOf([&Seen](uint16 Word) { return Seen.Level().Events[static_cast<std::size_t>((Word & Tile::EventMask) >> 8)].Kind == Kind::EndSign; });
	const std::size_t Poster = PlaceOf([](uint16 Word) { return (Word & Tile::BlockMask) == PosterBlock; });
	const auto PictureOf = [&Seen](std::size_t Place)
	{
		Seen.LookAt(Place);
		const std::vector<FFrameItem> Items = Seen.ItemsOn(Place, IGuest::LevelColours);
		REQUIRE(Items.size() == 1);
		return Items.front().Image;
	};
	const int32 SignOfLori = PictureOf(Sign);
	const int32 PosterOfLori = PictureOf(Poster);
	Seen.Picture->SetGuest(*Seen.Visit.State, nullptr);
	CHECK(PictureOf(Sign) != SignOfLori);
	CHECK(PictureOf(Poster) != PosterOfLori);
	CHECK(Seen.ItemsOn(Sign, IGuest::OwnColours).empty());
	// His pictures come before all others on the sheet.
	CHECK(PictureOf(Sign) < FBlocks::Count);
	CHECK(PictureOf(Poster) < FBlocks::Count);
	Seen.Picture->SetGuest(*Seen.Visit.State, Seen.Visit.Guest.get());
	CHECK(PictureOf(Sign) == SignOfLori);
}

TEST_CASE("Another life looks like who takes it", "[Jazz1][Jazz2][Guests]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	CARROTUS_REQUIRE_EDITION(SecondFolder, EEdition::Jazz2);
	const Tests::FJazz1Game Game = Tests::OpenJazz1(EEdition::Jazz1);
	for (const EHero Hero : Tests::All)
	{
		CAPTURE(static_cast<int32>(Hero));
		FSeenLevel Seen(Game, 0, 1, Invite(Hero));
		PutAhead(Seen, Kind::Life);
		for (int32 Count = 0; Count < 400; ++Count)
		{
			Seen.Step(Seen.Visit.Player().X < 310 ? PlayKey::Right : 0);
		}
		const FPlayWorld& World = Seen.Visit.World.Value();
		const auto Life = std::ranges::find(World.Level.Events, Kind::Life, &FEvent::Kind);
		const int32 Sprite = World.Level.Animations[Life->AnimationLeft].Sprites[0];
		const std::span<const FPicture> Pictures = std::span(Seen.Visit.Output->Pictures).first(static_cast<std::size_t>(Seen.Visit.Output->PictureCount));
		const auto Shown = std::ranges::find_if(Pictures, [&](const FPicture& Each) { return Each.Kind == EPicture::Sprite && Each.Sprite == Sprite; });
		REQUIRE(Shown != Pictures.end());
		const std::vector<FFrameItem>& Items = Seen.Picture->Latest().Items;
		const auto Drawn = std::ranges::find(Items, Shown->Key, &FFrameItem::Key);
		REQUIRE(Drawn != Items.end());
		CHECK(Drawn->Ink.Colours == (Hero == EHero::Jazz ? IGuest::LevelColours : IGuest::OwnColours));
	}
}
