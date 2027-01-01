#include "Jazz2/Mods/GameArt.h"
#include "Jazz2/Mods/GameContent.h"
#include "Jazz2/Mods/GameSounds.h"
#include "Jazz2/Mods/ScreenArt.h"
#include "Jazz2/Play/PlayWorld.h"
#include "Library/GameFolder.h"
#include "Mods/ModFiles.h"
#include "Sound/Wave.h"

#include "Support/ContentCheck.h"
#include "Support/Jazz2Game.h"
#include "Support/PlayerGames.h"
#include "Support/ScratchFolder.h"

#include <catch_amalgamated.hpp>

#include <algorithm>
#include <array>
#include <format>

using namespace Carrotus;
using namespace Carrotus::Jazz2;

namespace
{
	std::string Text(const std::vector<uint8>& Bytes) { return {Bytes.begin(), Bytes.end()}; }

	FGameFolder With(const Tests::FScratchFolder& Files)
	{
		return FGameFolder(Tests::PlayerGames().Find(EEdition::Jazz2)->Folder(), Mods::FModFiles::Gather(std::array{Files.Path}));
	}

	/** Row by row, -1 where nothing is. */
	std::vector<int16> PixelsOf(const FAnimationSet& Set, const FSprite& Sprite)
	{
		std::vector<int16> Pixels(std::size_t{Sprite.Width} * Sprite.Height, Mods::FGamePicture::Clear);
		for (int32 Row = 0; Row < Sprite.Height; ++Row)
		{
			Set.EachRun(Sprite, Row, [&](int32 Column, std::span<const uint8> Run) { std::ranges::copy(Run, Pixels.begin() + Row * Sprite.Width + Column); });
		}
		return Pixels;
	}

	bool SameSpot(const FSpot& One, const FSpot& Other) { return One.X == Other.X && One.Y == Other.Y; }
}

TEST_CASE("All of the second game's pictures and colours can be put into files and back", "[Jazz2][Mods]")
{
	for (const EEdition Edition : {EEdition::Jazz2, EEdition::ChristmasChronicles})
	{
		const FInstalledEdition* const Found = Tests::PlayerGames().Find(Edition);
		if (Found == nullptr)
		{
			SKIP("the player's copy was not found");
		}
		const Tests::FContentCount Count = Tests::CheckContent(ContentOf(*Found));
		CHECK(Count.Pictures > 700);
		CHECK(Count.Palettes > 5);
		CHECK(Count.Others > 200);
	}
}

TEST_CASE("A figure painted larger is drawn so, and touched as before", "[Jazz2][Mods]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	constexpr std::size_t Stands = 0x1d;
	constexpr int16 Red = 0x18;
	TResult<FAnimationLibrary> Library = LoadAnimations(Folder);
	const TResult<FSetsColours> Colours = FSetsColours::Read(Folder);
	REQUIRE(Library);
	REQUIRE(Colours);
	const FAnimationSet Own = *Library->ReadSet(AnimationSet::Jazz).Value();
	FAnimationSet Set = Own;
	const FPictureList Pictures = PicturesOf(Set, AnimationSet::Jazz, Colours->Of(AnimationSet::Jazz));
	const auto Sheet = std::ranges::find(Pictures, NameOfPicture(AnimationSet::Jazz, Stands), &Mods::FGamePicture::Name);
	REQUIRE(Sheet != Pictures.end());
	REQUIRE(Sheet->Growth == Mods::EGrowth::AboutMiddle);

	// The cells grow by 10 on every side, and the second gets a frame of red.
	Mods::FGamePicture Large = *Mods::InSize(*Sheet, Sheet->Width + 20 * Sheet->Across, Sheet->Height + 20 * Sheet->Down);
	const int32 Width = Large.CellWidth();
	const int32 Height = Large.CellHeight();
	for (int32 Y = 0; Y < Height; ++Y)
	{
		for (int32 X = 0; X < Width; ++X)
		{
			if (X == 0 || Y == 0 || X == Width - 1 || Y == Height - 1)
			{
				Large.Pixels[static_cast<std::size_t>(Y * Large.Width + Width + X)] = Red;
			}
		}
	}
	const Tests::FScratchFolder Files("SecondArt");
	Files.Write(std::format("pictures/sprites/55-somebody/{}.png", Stands), Text(Mods::WriteFile(Large)));
	const FGameFolder Changed = With(Files);
	const TResult<FAnimationLibrary> Now = LoadAnimations(Changed);
	REQUIRE(Now);
	const std::shared_ptr<const FAnimationSet> Shown = Now->ReadSet(AnimationSet::Jazz).Value();
	CHECK(Changed.Mods()->Notes().empty());
	REQUIRE(Shown->Own != nullptr);
	CHECK(Now->ReadSet(AnimationSet::Spaz).Value()->Own == nullptr);

	const std::size_t First = Own.Animations[Stands].First;
	for (std::size_t Number = 0; Number < Own.Sprites.size(); ++Number)
	{
		const FSprite& Before = Own.Sprites[Number];
		const FSprite& After = Shown->Sprites[Number];
		if (Number == First + 1)
		{
			CHECK(After.Width == Width);
			CHECK(After.Height == Height);
			CHECK(SameSpot(After.Hot, {static_cast<int16>(-Width / 2), static_cast<int16>(-Height / 2)}));
			CHECK(PixelsOf(*Shown, After)[0] == Red);
			continue;
		}
		CHECK(SameSpot(After.Hot, Before.Hot));
		CHECK(PixelsOf(*Shown, After) == PixelsOf(Own, Before));
	}

	FAnimationBank Bank;
	REQUIRE(Bank.Load(Now.Value(), AnimationSet::Spaz));
	REQUIRE(Bank.Load(Now.Value(), AnimationSet::Jazz));
	REQUIRE(Bank.Load(Now.Value(), AnimationSet::Ammo));
	FAnimationBank OwnBank;
	REQUIRE(OwnBank.Load(Library.Value(), AnimationSet::Spaz));
	REQUIRE(OwnBank.Load(Library.Value(), AnimationSet::Jazz));
	REQUIRE(OwnBank.Load(Library.Value(), AnimationSet::Ammo));
	REQUIRE(Bank.FrameCount() == OwnBank.FrameCount());
	const int32 Larger = Bank.Animation(Bank.First(AnimationSet::Jazz) + static_cast<int32>(Stands)).FirstFrame + 1;
	for (int32 Number = 0; Number < Bank.FrameCount(); ++Number)
	{
		const FLoadedFrame& Frame = Bank.Frame(Number);
		const FLoadedFrame& Before = OwnBank.Frame(Number);
		CHECK((Frame.Width == Before.Width && Frame.Height == Before.Height && SameSpot(Frame.Hot, Before.Hot) && Frame.FirstBits == Before.FirstBits));
		const FLoadedFrame& Drawn = Bank.Drawn(Number);
		CHECK((Number == Larger ? Drawn.Width == Width : Drawn.Width == Before.Width));
	}
}

TEST_CASE("Tiles, screens and colours of files stand in for the second game's", "[Jazz2][Mods]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	constexpr std::string_view File = "Castle1.j2t";
	TResult<FTileset> Tileset = LoadTileset(Folder, File);
	REQUIRE(Tileset);
	const FTileset Own = Tileset.Value();
	const Tests::FScratchFolder Files("SecondTiles");

	// The third pixel of the eleventh tile, which begins the second row, is painted, and the fourth cleared.
	Mods::FGamePicture Sheet = PicturesOf(Tileset.Value(), File, Own.Colours)[0];
	const auto Place = static_cast<std::size_t>(TileSize * Sheet.Width);
	Sheet.Pixels[Place + 2] = 0x22;
	Sheet.Pixels[Place + 3] = Mods::FGamePicture::Clear;
	Files.Write("pictures/tilesets/castle1.png", Text(Mods::WriteFile(Sheet)));
	Tileset->Colours[7] = {1, 2, 3};
	Files.Write("palettes/tilesets/castle1.png", Text(Mods::WriteFile(PalettesOf(Tileset.Value(), File)[0])));

	const TResult<FDataLibrary> Data = LoadData(Folder);
	REQUIRE(Data);
	FScreenArt Screens = FScreenArt::Read(Data.Value());
	FPictureList Pictures = PicturesOf(Screens);
	const auto Loading = std::ranges::find(Pictures, "screens/loading", &Mods::FGamePicture::Name);
	REQUIRE(Loading != Pictures.end());
	const auto Letters = std::ranges::find(Pictures, "menu/background-large", &Mods::FGamePicture::Name);
	REQUIRE(Letters != Pictures.end());
	Loading->Pixels[5] = Loading->Pixels[5] == 9 ? int16{8} : int16{9};
	Files.Write("pictures/screens/loading.png", Text(Mods::WriteFile(*Loading)));
	std::ranges::fill(Letters->Pixels, Mods::FGamePicture::Clear);
	Files.Write("pictures/menu/background-large.png", Text(Mods::WriteFile(*Letters)));

	const FGameFolder Changed = With(Files);
	const TResult<FTileset> Now = LoadTileset(Changed, File);
	REQUIRE(Now);
	CHECK(Now->Colours[7] == FColour{1, 2, 3});
	constexpr std::size_t Tile = 10;
	for (std::size_t Number = 0; Number < Own.Tiles.size(); ++Number)
	{
		std::array<uint8, TileSize * TileSize> Pixels = Own.Tiles[Number].Pixels;
		FTile::FBits Shown = Own.Tiles[Number].Shown;
		if (Number == Tile)
		{
			Pixels[2] = 0x22;
			Shown[0] = (Shown[0] | 1u << 2) & ~(1u << 3);
		}
		CHECK(Now->Tiles[Number].Pixels == Pixels);
		CHECK(Now->Tiles[Number].Shown == Shown);
		CHECK(Now->Tiles[Number].Solid == Own.Tiles[Number].Solid);
	}

	const TResult<FDataLibrary> NewData = LoadData(Changed);
	REQUIRE(NewData);
	const FScreenPicture Before = ReadPicture(Data.Value(), "Picture.Loading").Value();
	const FScreenPicture After = ReadPicture(NewData.Value(), "Picture.Loading").Value();
	CHECK(After.Width == Before.Width);
	CHECK(After.Colours == Before.Colours);
	CHECK(After.Pixels[5] == static_cast<uint8>(Loading->Pixels[5]));
	CHECK(std::equal(After.Pixels.begin() + 6, After.Pixels.end(), Before.Pixels.begin() + 6));
	CHECK(std::ranges::all_of(NewData->Read("Menu.Texture.128x128").Value(), [](uint8 Pixel) { return Pixel == 0; }));
	CHECK(NewData->Read("Menu.Texture.16x16").Value() == Data->Read("Menu.Texture.16x16").Value());
	CHECK(Changed.Mods()->Notes().empty());
}

TEST_CASE("Sounds, songs and words of files stand in for the second game's", "[Jazz2][Mods]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	const Tests::FJazz2Game Game = Tests::OpenJazz2(EEdition::Jazz2);
	const std::shared_ptr<const FAnimationSet> Own = Game.Animations.ReadSet(AnimationSet::Ammo).Value();
	const Tests::FScratchFolder Files("SecondSounds");
	Sound::FWave Wave;
	Wave.Rate = 44100;
	Wave.Sides = 2;
	Wave.Values = {100, 300, -200, -400, 32767, 32767};
	Files.Write("sounds/000-weapons/002.wav", Text(Sound::WriteWave(Wave)));
	Files.Write("music/castle.wav", Text(Sound::WriteWave(Wave)));
	Files.Write("music/carrotus.wav", "no sound");
	Files.Write("words/english.txt", "text.003 = \"Gr\xc3\xb6\xc3\x9f" "e\\n\\x02@2\"\nlevel.castle1.00 = \"Hello\"\n");

	const FGameFolder Changed = With(Files);
	const TResult<FAnimationLibrary> Library = LoadAnimations(Changed);
	REQUIRE(Library);
	const std::shared_ptr<const FAnimationSet> Now = Library->ReadSet(AnimationSet::Ammo).Value();
	const FSample& Sample = Now->Samples[2];
	CHECK(Sample.Values == std::vector<int16>{200, -300, 32767});
	CHECK(Sample.Rate == 44100);
	CHECK(Sample.GameRate == Own->Samples[2].Rate);
	CHECK(Sample.bLoops == Own->Samples[2].bLoops);
	CHECK(Now->Samples[3].Values == Own->Samples[3].Values);

	// Play counts how long a sound lasts by the game's own.
	FAnimationBank Bank;
	REQUIRE(Bank.Load(Library.Value(), AnimationSet::Ammo));
	const std::vector<FSampleLength> Lengths = Bank.SampleLengths();
	CHECK(Lengths[Own->FirstSample + 2].Count == Own->Samples[2].Values.size());

	const TResult<FModule> Song = LoadSong(Changed, "Castle", Game.Tables.AmigaTuning);
	REQUIRE(Song);
	CHECK(Song->Instead != nullptr);
	// What cannot be used is told, and the game's own is heard.
	const TResult<FModule> OwnSong = LoadSong(Changed, "carrotus.j2b", Game.Tables.AmigaTuning);
	REQUIRE(OwnSong);
	CHECK(OwnSong->Instead == nullptr);
	REQUIRE(Changed.Mods()->Notes().size() == 1);
	CHECK(Changed.Mods()->Notes()[0].find("carrotus.wav") != std::string::npos);

	const TResult<FLanguageFile> Words = LoadLanguage(Changed, "english");
	const TResult<FLanguageFile> OwnWords = LoadLanguage(Folder, "english");
	REQUIRE(Words);
	REQUIRE(OwnWords);
	CHECK(Words->Texts[3] == "Gr\xf6\xdf" "e\n\x02@2");
	CHECK(Words->Texts[4] == OwnWords->Texts[4]);
}

TEST_CASE("All words of the second game can be put into files and back", "[Jazz2][Mods]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	for (const std::string& File : Folder.Names(".j2s"))
	{
		CAPTURE(File);
		TResult<FLanguageFile> Own = LoadLanguage(Folder, File.substr(0, File.size() - 4));
		REQUIRE(Own);
		const std::vector<uint8> Bytes = Mods::WriteWords("# words\n", WordsOf(Own.Value()));
		FLanguageFile Back = Own.Value();
		Back.Texts.fill("?");
		for (FLanguageFile::FLevelTexts& Level : Back.Levels)
		{
			std::ranges::for_each(Level.Texts, [](auto& Each) { Each.second = "?"; });
		}
		Mods::ReadWords(Bytes, WordsOf(Back));
		CHECK(Back.Texts == Own->Texts);
		REQUIRE(Back.Levels.size() == Own->Levels.size());
		for (std::size_t Index = 0; Index < Back.Levels.size(); ++Index)
		{
			CHECK(Back.Levels[Index].Texts == Own->Levels[Index].Texts);
		}
	}
}
