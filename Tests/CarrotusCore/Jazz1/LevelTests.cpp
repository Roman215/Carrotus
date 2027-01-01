#include "Jazz1/Play/Play.h"

#include "Support/Jazz1Game.h"

#include <charconv>

using namespace Carrotus;
using namespace Carrotus::Jazz1;

namespace
{
	struct FLevelName
	{
		int32 Number = 0;
		int32 World = 0;
	};

	/** The levels a folder has files of: LEVELn.www. */
	std::vector<FLevelName> LevelsIn(const FGameFolder& Folder)
	{
		constexpr std::size_t NumberAt = 5;
		constexpr std::size_t WorldAt = 7;
		std::vector<FLevelName> Levels;
		for (const std::string& Name : Folder.Names())
		{
			FLevelName Level;
			const char* const End = Name.data() + Name.size();
			if (Name.starts_with("level") && Name.size() == WorldAt + 3 && Name[WorldAt - 1] == '.'
				&& std::from_chars(Name.data() + WorldAt, End, Level.World).ptr == End)
			{
				Level.Number = Name[NumberAt] - '0';
				Levels.push_back(Level);
			}
		}
		return Levels;
	}

	void CheckLevels(const FGameFolder& Folder, const FProgramTables& Tables, std::size_t Count)
	{
		std::size_t Read = 0;
		std::size_t WithMusic = 0;
		for (const FLevelName& Name : LevelsIn(Folder))
		{
			CAPTURE(Name.World, Name.Number);
			const TResult<FPlayWorld> World = LoadPlayWorld(Folder, Tables, Name.World, Name.Number);
			if (!World)
			{
				// One file lies there under a name that is not its own, and the original refuses it as well.
				CHECK(World.Error().Message.ends_with("the file belongs to another level"));
				continue;
			}
			++Read;
			const FLevel& Level = World.Value().Level;
			CHECK(Level.StartColumn >= 0);
			CHECK(Level.StartY >= 0);
			CHECK(Level.JumpSpeed != 0);
			WithMusic += Folder.Has(Level.Music) ? 1 : 0;
			for (const FShotKind& Kind : Level.ShotKinds)
			{
				CHECK(Kind.HitAnimation < 128);
			}
		}
		CHECK(Read == Count);
		// One level nothing leads to names a tune that is not there.
		CHECK(WithMusic + 1 >= Read);
	}
}

TEST_CASE("Every level of Jazz Jackrabbit can be read with its sprites", "[Jazz1]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	const Tests::FJazz1Game Game = Tests::OpenJazz1(EEdition::Jazz1);
	CheckLevels(Folder, Game.Tables, 78);
}

TEST_CASE("Every level of Holiday Hare 95 can be read with its sprites", "[Jazz1]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::HolidayHare95);
	const Tests::FJazz1Game Game = Tests::OpenJazz1(EEdition::HolidayHare95);
	CheckLevels(Folder, Game.Tables, 5);
}

TEST_CASE("A file that is no level is refused with a reason", "[Jazz1]")
{
	const std::vector<uint8> Nothing(100, 0);
	const TResult<FLevel> Level = ReadLevel(Nothing, 0, 0);
	REQUIRE_FALSE(Level);
	CHECK(Level.Error().Message == "level 0 of world 0: not a level of the version this game reads");
}
