#include "Support/Jazz2Game.h"

#include "Jazz2/Formats/DataLibrary.h"
#include "Jazz2/Formats/LanguageFile.h"
#include "Support/XorShift32.h"

#include <array>

namespace Carrotus::Tests
{
	namespace
	{
		std::vector<uint8> ReadWhole(const FGameFolder& Folder, const std::string& Name)
		{
			CAPTURE(Name);
			TResult<std::vector<uint8>> Bytes = Folder.Read(Name);
			REQUIRE(Bytes);
			return std::move(Bytes).Value();
		}

		template <typename T>
		T Need(TResult<T> Result)
		{
			REQUIRE(Result);
			return std::move(Result).Value();
		}
	}

	FJazz2Game OpenJazz2(EEdition Edition)
	{
		const FInstalledEdition* const Found = PlayerGames().Find(Edition);
		REQUIRE(Found != nullptr);
		const FGameFolder Folder(Found->Folder());
		return {Folder, Need(Jazz2::ReadProgramTables(ReadWhole(Folder, Found->Program.filename().string()))),
			Need(Jazz2::FAnimationLibrary::Open(ReadWhole(Folder, "Anims.j2a")))};
	}

	Jazz2::FPlayWorld LoadLevel(const FJazz2Game& Game, std::string_view Name, Jazz2::EGameMode Mode, int32 Difficulty, int32 PlayerCount,
		const std::function<void(Jazz2::FLevelFile&)>& Change, const std::array<std::shared_ptr<const Jazz2::FLook>, Jazz2::MostPlayers>& Looks)
	{
		constexpr int32 Goal = 10;
		Jazz2::FPlaySetup Setup;
		Setup.Level = Need(Jazz2::ReadLevelFile(ReadWhole(Game.Folder, std::string(Name) + ".j2l")));
		if (Change)
		{
			Change(Setup.Level);
		}
		Setup.Tileset = Need(Jazz2::ReadTileset(ReadWhole(Game.Folder, Setup.Level.Tileset)));
		Setup.Tables = Game.Tables;
		Setup.Mode = Mode;
		Setup.Difficulty = Difficulty;
		Setup.PlayerCount = PlayerCount;
		Setup.GemsToWin = Goal;
		Setup.Looks = Looks;
		(Setup.Level.bSplitsUpright ? Setup.ViewWidth : Setup.ViewHeight) /= PlayerCount;
		return Need(Jazz2::MakePlayWorld(std::move(Setup), Game.Animations));
	}

	std::vector<Jazz2::FPlayerInput> HeldKeys(uint32 Seed, std::size_t Steps)
	{
		constexpr std::array<int8, 4> Ways{1, 1, -1, 0};
		constexpr std::array<std::size_t, 6> Lengths{3, 6, 12, 20, 35, 50};
		FXorShift32 Dice(Seed);
		std::vector<Jazz2::FPlayerInput> Keys;
		int8 Way = 1;
		while (Keys.size() < Steps)
		{
			if (Dice.Below(100) < 15)
			{
				Way = Ways[Dice.Below(4)];
			}
			Jazz2::FPlayerInput Held{.X = Way};
			Held.bJump = Dice.Below(100) < 45;
			Held.bFire = Dice.Below(100) < 40;
			Held.bRun = Dice.Below(100) < 25;
			Held.bNextWeapon = Dice.Below(100) < 5;
			if (Dice.Below(100) < 10)
			{
				Held.Y = Dice.Below(2) == 0 ? -1 : 1;
			}
			Keys.insert(Keys.end(), Lengths[Dice.Below(6)], Held);
		}
		Keys.resize(Steps);
		return Keys;
	}

	Jazz2::FPlayArt ReadArt(const FJazz2Game& Game)
	{
		return Need(Jazz2::ReadPlayArt(Need(Jazz2::FDataLibrary::Open(ReadWhole(Game.Folder, "Data.j2d"))), Need(Jazz2::ReadLanguageFile(ReadWhole(Game.Folder, "English.j2s"))), true));
	}
}
