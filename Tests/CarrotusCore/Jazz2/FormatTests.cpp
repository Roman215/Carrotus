#include "Jazz2/Formats/AnimationLibrary.h"
#include "Jazz2/Formats/DataLibrary.h"
#include "Jazz2/Formats/EpisodeFile.h"
#include "Jazz2/Formats/LanguageFile.h"
#include "Jazz2/Formats/LevelFile.h"
#include "Jazz2/Formats/ProgramTables.h"
#include "Jazz2/Formats/Tileset.h"
#include "Jazz2/Sound/Module.h"

#include "Foundation/Crc32.h"
#include "Support/PlayerGames.h"

#include <catch_amalgamated.hpp>

#include <algorithm>
#include <functional>

using namespace Carrotus;
using namespace Carrotus::Jazz2;

// The checksums here are those of a second reader, written on its own.

namespace
{
	/** A checksum over many pieces as if they stood in one row. */
	class FRunningSum
	{
	public:
		template <typename T>
		void Add(const T* First, std::size_t Count)
		{
			const auto* const Start = reinterpret_cast<const uint8*>(First);
			Bytes.insert(Bytes.end(), Start, Start + Count * sizeof(T));
		}

		uint32 Value() const { return Crc32(Bytes); }

	private:
		std::vector<uint8> Bytes;
	};

	std::vector<uint8> ReadWhole(const FGameFolder& Folder, std::string_view Name)
	{
		TResult<std::vector<uint8>> Bytes = Folder.Read(Name);
		REQUIRE(Bytes);
		return std::move(Bytes).Value();
	}

	/** Runs Check with every file of one kind and returns how many there are. */
	std::size_t EachFile(const FGameFolder& Folder, std::string_view Ending, const std::function<void(std::span<const uint8>)>& Check)
	{
		const std::vector<std::string> Names = Folder.Names(Ending);
		for (const std::string& Name : Names)
		{
			CAPTURE(Name);
			Check(ReadWhole(Folder, Name));
		}
		return Names.size();
	}
}

TEST_CASE("Every level of Jazz Jackrabbit 2 can be read", "[Jazz2]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	FRunningSum Tiles;
	FRunningSum Events;
	std::size_t WithTileset = 0;
	const std::size_t Count = EachFile(Folder, ".j2l", [&](std::span<const uint8> Bytes)
	{
		const TResult<FLevelFile> Level = ReadLevelFile(Bytes);
		REQUIRE(Level);
		for (const FLayer& Layer : Level->Layers)
		{
			for (const uint16 Group : Layer.Groups)
			{
				Tiles.Add(Level->Groups[Group].data(), 4);
			}
		}
		Events.Add(Level->Events.data(), Level->Events.size());
		CHECK(Level->FirstAnimated + static_cast<int32>(Level->AnimatedTiles.size()) == TileNumbers - (Level->FirstAnimated < OldTileNumbers ? TileNumbers - OldTileNumbers : 0));
		WithTileset += Folder.Has(Level->Tileset) ? 1 : 0;
	});
	CHECK(Count == 93);
	// One of the players' levels that came along names a tileset that did not.
	CHECK(WithTileset + 1 == Count);
	CHECK(Tiles.Value() == 0x20393ff0);
	CHECK(Events.Value() == 0xb20422c8);
}

TEST_CASE("The song of every level of Jazz Jackrabbit 2 can be read", "[Jazz2]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	const FAmigaTuning Tuning = ReadProgramTables(ReadWhole(Folder, "Jazz2.exe")).Value().AmigaTuning;
	EachFile(Folder, ".j2l", [&](std::span<const uint8> Bytes)
	{
		const std::string Music = ReadLevelFile(Bytes).Value().Music;
		CAPTURE(Music);
		if (!Music.empty())
		{
			CHECK(ReadModule(ReadWhole(Folder, Music.find('.') != std::string::npos ? Music : Music + ".j2b"), Tuning));
		}
	});
}

TEST_CASE("Every tileset of Jazz Jackrabbit 2 can be read", "[Jazz2]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	FRunningSum Pixels;
	FRunningSum Shown;
	FRunningSum Solid;
	std::size_t TileCount = 0;
	const std::size_t Count = EachFile(Folder, ".j2t", [&](std::span<const uint8> Bytes)
	{
		const TResult<FTileset> Set = ReadTileset(Bytes);
		REQUIRE(Set);
		TileCount += Set->Tiles.size();
		for (const FTile& Tile : Set->Tiles)
		{
			Pixels.Add(Tile.Pixels.data(), Tile.Pixels.size());
			Shown.Add(Tile.Shown.data(), Tile.Shown.size());
			Solid.Add(Tile.Solid.data(), Tile.Solid.size());
		}
		const FTile Turned = Flipped(Set->Tiles.back());
		CHECK(Turned.Pixels[31] == Set->Tiles.back().Pixels[0]);
		CHECK((Turned.Solid[5] >> 31) == (Set->Tiles.back().Solid[5] & 1));
		CHECK(Flipped(Turned).Shown == Set->Tiles.back().Shown);
	});
	CHECK(Count == 54);
	CHECK(TileCount == 35750);
	CHECK(Pixels.Value() == 0x612ab784);
	CHECK(Shown.Value() == 0x0e130b3a);
	CHECK(Solid.Value() == 0x33251701);
}

TEST_CASE("Every sprite and sample of Jazz Jackrabbit 2 can be read", "[Jazz2]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	const TResult<FAnimationLibrary> Library = FAnimationLibrary::Open(ReadWhole(Folder, "Anims.j2a"));
	REQUIRE(Library);
	CHECK(Library->SetCount() == 118);
	if (GENERATE(false, true))
	{
		Library->ReadAll();
	}

	FRunningSum Pixels;
	FRunningSum Places;
	FRunningSum Sounds;
	std::array<std::size_t, 5> Counts{};
	for (int32 Number = 0; Number < Library->SetCount(); ++Number)
	{
		CAPTURE(Number);
		const TResult<std::shared_ptr<const FAnimationSet>> Read = Library->ReadSet(Number);
		REQUIRE(Read);
		const FAnimationSet& Set = *Read.Value();
		Counts[0] += Set.Animations.size();
		Counts[1] += Set.Sprites.size();
		Counts[2] += Set.Samples.size();
		for (const FSprite& Sprite : Set.Sprites)
		{
			Counts[3] += Sprite.bTranslucent ? 1 : 0;
			Counts[4] += Sprite.bTouchable ? 1 : 0;
			Places.Add(&Sprite.Width, 2);
			Places.Add(&Sprite.Cold, 3);
			for (int32 Row = 0; Row < Sprite.Height; ++Row)
			{
				std::vector<uint8> Line(Sprite.Width);
				Set.EachRun(Sprite, Row, [&Line](int32 Column, std::span<const uint8> Run) { std::copy(Run.begin(), Run.end(), Line.begin() + Column); });
				Pixels.Add(Line.data(), Line.size());
			}
		}
		for (const FSample& Sample : Set.Samples)
		{
			CHECK(Sample.Rate > 3000);
			CHECK(Sample.Rate <= 44100);
			Sounds.Add(Sample.Values.data(), Sample.Values.size());
		}
	}
	CHECK(Counts == std::array<std::size_t, 5>{839, 7090, 513, 419, 5410});
	CHECK(Pixels.Value() == 0x3df098d8);
	CHECK(Places.Value() == 0x0742d71b);
	CHECK(Sounds.Value() == 0x2e82fb57);
	CHECK_FALSE(Library->ReadSet(118));
	// Levels share what has been unpacked.
	CHECK(Library->ReadSet(3).Value() == Library->ReadSet(3).Value());
}

TEST_CASE("The data library of Jazz Jackrabbit 2 gives its things by name", "[Jazz2]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	const TResult<FDataLibrary> Library = FDataLibrary::Open(ReadWhole(Folder, "Data.j2d"));
	REQUIRE(Library);
	FRunningSum All;
	const std::vector<std::string> Names = Library->Names();
	for (const std::string& Name : Names)
	{
		CAPTURE(Name);
		const TResult<std::vector<uint8>> Thing = Library->Read(Name);
		REQUIRE(Thing);
		All.Add(Thing->data(), Thing->size());
	}
	CHECK(Names.size() == 32);
	CHECK(All.Value() == 0x7e5143d7);
	CHECK(Library->Read("menu.palette"));
	CHECK_FALSE(Library->Read("Menu"));
}

TEST_CASE("The words and episodes of Jazz Jackrabbit 2 can be read", "[Jazz2]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	const std::size_t Languages = EachFile(Folder, ".j2s", [](std::span<const uint8> Bytes)
	{
		const TResult<FLanguageFile> Language = ReadLanguageFile(Bytes);
		REQUIRE(Language);
		CHECK(std::count_if(Language->Texts.begin(), Language->Texts.end(), [](const std::string& Text) { return Text.empty(); }) < 40);
		CHECK_FALSE(Language->Levels.empty());
		for (const FLanguageFile::FLevelTexts& Level : Language->Levels)
		{
			CAPTURE(Level.Level);
			CHECK_FALSE(Level.Texts.empty());
		}
	});
	CHECK(Languages == 7);

	FRunningSum Pictures;
	std::size_t WithLevel = 0;
	const std::size_t Episodes = EachFile(Folder, ".j2e", [&](std::span<const uint8> Bytes)
	{
		const TResult<FEpisodeFile> Episode = ReadEpisodeFile(Bytes);
		REQUIRE(Episode);
		WithLevel += Folder.Has(Episode->FirstLevel) ? 1 : 0;
		for (const FEpisodePicture* Picture : {&Episode->Picture, &Episode->Title, &Episode->TitleUnlit})
		{
			Pictures.Add(Picture->Pixels.data(), Picture->Pixels.size());
		}
	});
	CHECK(Episodes == 7);
	// One begins with a level that the player is to make.
	CHECK(WithLevel == 6);
	CHECK(Pictures.Value() == 0x8e278c96);
}
