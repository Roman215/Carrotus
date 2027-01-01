#include "Guests/BonusGuest.h"
#include "Guests/GuestGames.h"
#include "Jazz1/Mods/HeroLook.h"
#include "Jazz2/Mods/Card.h"
#include "Jazz2/Mods/GameArt.h"
#include "Jazz2/Mods/GameSounds.h"
#include "Jazz2/Mods/Look.h"
#include "Jazz2/Picture/PlainPicture.h"
#include "Jazz2/Play/PlayWorld.h"
#include "Jazz2/Play/PlayerState.h"
#include "Mods/CharacterContent.h"
#include "Mods/ModFiles.h"
#include "Support/OwnCharacter.h"
#include "Support/PlayerGames.h"

#include <catch_amalgamated.hpp>

#include <algorithm>
#include <chrono>
#include <thread>

using namespace Carrotus;
using Mods::EPlaysLike;

namespace
{
	Mods::FHomes HomesOfPlayer()
	{
		const auto Find = [](EEdition Edition) {
			const FInstalledEdition* const Found = Tests::PlayerGames().Find(Edition);
			return Found != nullptr ? std::optional(*Found) : std::nullopt;
		};
		return {Find(EEdition::Jazz1), Find(EEdition::Jazz2)};
	}

	void WaitFor(const Mods::FPartsWork& Work)
	{
		while (!Work.IsOver())
		{
			std::this_thread::sleep_for(std::chrono::milliseconds(5));
		}
	}

	/** Somebody new, in a player's folder of their own. */
	void Make(const Tests::FScratchFolder& Player, const std::string& Key, EPlaysLike Base, const Mods::FHomes& Homes)
	{
		const std::unique_ptr<Mods::FPutOut> Work = Mods::PutOutCharacter(Mods::FolderOfCharacters(Player.Path) / Key, Key, Base, Homes);
		Work->Finish();
		REQUIRE_FALSE(Work->Failure());
	}

	/** The file a character has for one of the rabbit's pictures, whatever its title. */
	std::filesystem::path FileOf(const Mods::FCharacter& Who, const std::string& Picture)
	{
		const std::span<const Mods::FModFiles::FFile> Files = Who.Files->For("pictures/" + Picture);
		REQUIRE(Files.size() == 1);
		return Files[0].Path;
	}

	/** Paints all of one of those pictures pink. */
	void PaintPink(const Mods::FCharacter& Who, const Mods::FHomes& Homes, const std::string& Name)
	{
		for (const Mods::FContentPart& Part : Mods::CharacterContent(Who.Base, Homes))
		{
			for (Mods::FGamePicture& Picture : Part().Pictures)
			{
				if (Mods::FModFiles::Key(Picture.Name) != Mods::FModFiles::Key(Name))
				{
					continue;
				}
				constexpr int16 Any = 0xf0;
				Picture.OwnColours[Any] = Tests::Pink;
				std::ranges::replace_if(Picture.Pixels, [](int16 Pixel) { return Pixel != Mods::FGamePicture::Clear; }, Any);
				const std::vector<uint8> File = Mods::WriteFile(Picture);
				std::ofstream(FileOf(Who, Name), std::ios::binary).write(reinterpret_cast<const char*>(File.data()), static_cast<std::streamsize>(File.size()));
				return;
			}
		}
		FAIL("no picture of this name");
	}

	std::size_t FilesIn(const std::filesystem::path& Folder)
	{
		std::error_code Error;
		const std::filesystem::recursive_directory_iterator All(Folder, Error);
		return Error ? 0 : static_cast<std::size_t>(std::count_if(begin(All), end(All), [](const auto& Entry) { return Entry.is_regular_file(); }));
	}

	/** Makes a mod of all that is the player's of one character. */
	std::size_t Share(const Tests::FScratchFolder& Player, const Mods::FHomes& Homes, const std::string& Mod, std::size_t LeftOut = 0)
	{
		const Mods::FCast Cast = Mods::FCast::Find(Player.Path, {});
		const Mods::FSharing Work({Mods::ToShare(*Cast.Get(1), Homes, Player.Path, Mod)});
		WaitFor(Work.Work());
		CHECK_FALSE(Work.Failure());
		CHECK(Work.LeftOut().size() == LeftOut);
		return Work.Written();
	}

	/** The one there is in the mods. */
	Mods::FCast OfMods(const Tests::FScratchFolder& Player) { return Mods::FCast::Find(Player.Path, {.bOwnFiles = false}); }
}

TEST_CASE("A new character has all that is a rabbit's of the second game, and looks like that one until it is painted", "[Jazz1][Jazz2][Mods]")
{
	const Mods::FHomes Homes = HomesOfPlayer();
	if (!Homes.First || !Homes.Second)
	{
		SKIP("the player's copies were not found");
	}
	const EPlaysLike Base = GENERATE(EPlaysLike::Jazz, EPlaysLike::Spaz, EPlaysLike::Lori);
	const Tests::FScratchFolder Player("NewCharacter");
	Make(Player, "Somebody", Base, Homes);
	const FGameFolder Folder(Homes.Second->Folder());
	const TResult<Jazz2::FAnimationLibrary> Library = Jazz2::LoadAnimations(Folder);
	const TResult<Jazz2::FSetsColours> Colours = Jazz2::FSetsColours::Read(Folder);
	REQUIRE(Library);
	REQUIRE(Colours);
	const Mods::FCast Cast = Mods::FCast::Find(Player.Path, {});
	REQUIRE(Cast.Count() == 1);
	const Mods::FCharacter& Who = *Cast.Get(1);
	CHECK(Who.Base == Base);
	CHECK(Who.Name == "Somebody");
	CHECK(FilesIn(Who.Folder) > 90);

	const TResult<Jazz2::FLook> Look = ReadLook(Colours.Value(), Library.Value(), Who);
	REQUIRE(Look);
	CHECK(Look->Colours.AtNumbers().none());
	const auto IsOwn = [&](const Jazz2::FLook& Of) {
		bool bSame = true;
		for (const Jazz2::FLook::FSet& Set : Of.Sets)
		{
			const std::shared_ptr<const Jazz2::FAnimationSet> Own = Library->ReadSet(Set.Number).Value();
			for (std::size_t Animation = 0; Animation < Own->Animations.size(); ++Animation)
			{
				for (std::size_t Frame = 0; Frame < Own->Animations[Animation].Count; ++Frame)
				{
					const Jazz2::FPlainPicture One = Jazz2::PlainPictureOf(*Own, static_cast<int32>(Animation), Frame);
					const Jazz2::FPlainPicture Other = Jazz2::PlainPictureOf(*Set.Shown, static_cast<int32>(Animation), Frame);
					bSame = bSame && One.Width == Other.Width && One.HotX == Other.HotX && One.HotY == Other.HotY && One.Pixels == Other.Pixels;
				}
			}
			bSame = bSame && std::equal(Own->Samples.begin(), Own->Samples.end(), Set.Shown->Samples.begin(), Set.Shown->Samples.end(),
				[](const Jazz2::FSample& One, const Jazz2::FSample& Other) { return One.Values == Other.Values && One.Rate == Other.Rate; });
		}
		return bSame;
	};
	CHECK(IsOwn(Look.Value()));
	// The menus show the figure, as they do for one who has no pictures for them.
	const TResult<Jazz2::FCard> Card = ReadCard(Colours.Value(), Library.Value(), Who);
	REQUIRE(Card);
	CHECK_FALSE(Card->Turning.bIsPainted);
	CHECK_FALSE(Card->Difficulties.bIsPainted);
	CHECK(Card->NamePictures.Pictures.empty());
	TResult<Jazz1::FBonusWorld> Stage = Jazz1::LoadBonusWorld(FGameFolder(Homes.First->Folder()), 0);
	REQUIRE(Stage);
	Jazz1::FBonusWorld Theirs = Stage.Value();
	Jazz1::FBonusWorld Heros = Stage.Value();
	ShowInBonusStage(Who, FGameFolder(Homes.First->Folder()), Theirs);
	ShowInBonusStage(Guests::HeroOf(Who), Heros);
	CHECK(Theirs.bHasGuest == Heros.bHasGuest);
	CHECK(Theirs.Sprites.Sprites[0].Pixels == Heros.Sprites.Sprites[0].Pixels);
	CHECK(Theirs.Ground.Colours == Heros.Ground.Colours);

	// Nothing of it is the player's yet.
	CHECK(Share(Player, Homes, "Nothing") == 0);
	CHECK_FALSE(std::filesystem::exists(Player.Path / "Mods" / "Nothing"));

	constexpr std::size_t Stands = 0x3d;
	const int32 Set = Jazz2::RabbitOf(Who);
	PaintPink(Who, Homes, Jazz2::NameOfPicture(Set, Stands));
	PaintPink(Who, Homes, "bonus");
	std::filesystem::copy_file(FileOf(Who, "bonus"), Who.Folder / "pictures" / "sprites" / "nobody.png");
	CHECK(Share(Player, Homes, "Shared", 1) == 3);
	const Mods::FCast Shared = OfMods(Player);
	REQUIRE(Shared.Count() == 1);
	CHECK(Shared.Get(1)->Name == "Somebody");
	CHECK(Shared.Get(1)->Base == Base);
	// It looks as it does in the player's own folder.
	const Mods::FCast Again = Mods::FCast::Find(Player.Path, {});
	const TResult<Jazz2::FLook> Painted = ReadLook(Colours.Value(), Library.Value(), *Again.Get(1));
	const TResult<Jazz2::FLook> FromMod = ReadLook(Colours.Value(), Library.Value(), *Shared.Get(1));
	REQUIRE(Painted);
	REQUIRE(FromMod);
	CHECK_FALSE(IsOwn(Painted.Value()));
	CHECK_FALSE(IsOwn(FromMod.Value()));
	const auto StandingOf = [&](const Jazz2::FLook& Of) {
		const std::shared_ptr<const Jazz2::FAnimationSet> Shown = Of.Find(Set);
		REQUIRE(Shown);
		const FColourSet Colouring = Of.Colours.In({});
		std::vector<FColour> Seen;
		for (const auto Pixel : Jazz2::PlainPictureOf(*Shown, static_cast<int32>(Stands), 0).Pixels)
		{
			Seen.push_back(Colouring[static_cast<std::size_t>(Pixel)]);
		}
		return Seen;
	};
	CHECK((StandingOf(Painted.Value()) == StandingOf(FromMod.Value())));
	CHECK(std::ranges::count(StandingOf(FromMod.Value()), Tests::Pink) > 200);
	Jazz1::FBonusWorld Pink = Stage.Value();
	ShowInBonusStage(*Shared.Get(1), FGameFolder(Homes.First->Folder()), Pink);
	CHECK(Pink.bHasGuest);
	CHECK(Tests::HasPink([&] { FColourSet Full = Pink.Ground.Colours; std::ranges::for_each(Full, [](FColour& Each) { std::ranges::for_each(Each, [](uint8& Part) { Part *= 4; }); }); return Full; }()));
}

TEST_CASE("A new character that plays like the first game's Jazz has all that is his there", "[Jazz1][Mods]")
{
	const Mods::FHomes Homes = HomesOfPlayer();
	if (!Homes.First)
	{
		SKIP("the player's copy was not found");
	}
	const Tests::FScratchFolder Player("NewFirstJazz");
	Make(Player, "Somebody", EPlaysLike::FirstJazz, Homes);
	const FGameFolder Folder(Homes.First->Folder());
	const Mods::FCast Cast = Mods::FCast::Find(Player.Path, {});
	REQUIRE(Cast.Count() == 1);
	const Mods::FCharacter& Who = *Cast.Get(1);
	CHECK(FilesIn(Who.Folder) > 150);
	const TResult<Jazz1::FHeroLook> Look = Jazz1::ReadHeroLook(Folder, *Who.Files);
	REQUIRE(Look);
	CHECK(Look->Sprites.empty());
	CHECK(Look->OnPanel.empty());
	CHECK(Look->InStage.empty());
	CHECK_FALSE(Look->Difficulties);
	CHECK(Look->Sounds.size() == 6);
	CHECK(Look->Colours.AtNumbers().none());

	CHECK(Share(Player, Homes, "Nothing") == 0);
	PaintPink(Who, Homes, "sprites/shared/000");
	PaintPink(Who, Homes, "bonus/sprites/000");
	CHECK(Share(Player, Homes, "Shared") == 3);
	const TResult<Jazz1::FHeroLook> FromMod = Jazz1::ReadHeroLook(Folder, *OfMods(Player).Get(1)->Files);
	REQUIRE(FromMod);
	CHECK(FromMod->Sprites.size() == 1);
	CHECK(FromMod->InStage.size() == 1);
	CHECK(FromMod->Sounds.empty());
	CHECK(FromMod->Difficulties);
	CHECK(Tests::HasPink(FromMod->ColoursInFull.In({})));
}
