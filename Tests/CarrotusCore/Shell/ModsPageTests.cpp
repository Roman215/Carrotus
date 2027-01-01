#include "Jazz1/Shell/Shell.h"
#include "Jazz2/Shell/Shell.h"
#include "Library/GameLibrary.h"
#include "Mods/Characters.h"
#include "Mods/PlayersMods.h"
#include "Presentation/ImageSheet.h"

#include "Support/PlayerGames.h"
#include "Support/ScratchFolder.h"
#include "Support/ShellRun.h"

#include <catch_amalgamated.hpp>

#include <chrono>
#include <map>
#include <thread>

using namespace Carrotus;

namespace
{
	/** A game at its main menu, with a folder for the player's mods. */
	struct FAtMenus
	{
		Tests::FScratchFolder Player{"ModsPage"};
		Tests::FMadeUpHost Host;
		std::unique_ptr<Tests::FShellRun> Run;
		const bool bIsFirst;

		explicit FAtMenus(const FInstalledEdition& Installed) : bIsFirst(Installed.Edition == EEdition::Jazz1)
		{
			Player.Write("Mods/Winter/jazz1/sounds/a.wav", "x");
			Player.Write("Mods/Winter/jazz2/sounds/a.wav", "x");
			Host.Player = Player.Path;
			Host.Lent = {Installed};
			const FGameEntry Entry{.Game = Installed.Edition, .bToMenus = true};
			auto Shell = bIsFirst ? Jazz1::FShell::Open(Installed, Host, Entry) : Jazz2::FShell::Open(Installed, Host, Entry);
			REQUIRE(Shell);
			Run = std::make_unique<Tests::FShellRun>(std::move(Shell.Value()), Host);
			Run->Step(300);
			if (!bIsFirst)
			{
				// Past its title.
				Run->Tap("Enter", 200);
			}
		}

		void Down(int32 Times)
		{
			for (int32 Time = 0; Time < Times; ++Time)
			{
				Run->Tap("Down", 30);
			}
		}

		void OpenMods()
		{
			// Options is the fourth line of both games, and Mods the last there but for the way back.
			Down(3);
			Run->Tap("Enter", 200);
			Run->Tap("Up", 30);
			Run->Tap("Up", 30);
			Run->Tap("Enter", 200);
		}

		/** The page is there meanwhile. */
		bool WaitForFile(const std::filesystem::path& File)
		{
			for (int32 Wait = 0; Wait < 600 && !std::filesystem::exists(File); ++Wait)
			{
				std::this_thread::sleep_for(std::chrono::milliseconds(100));
				Run->Step(1);
			}
			return std::filesystem::exists(File);
		}
	};
}

TEST_CASE("The page for mods turns them on and off, and the game opens anew when it is left", "[Jazz1][Jazz2][Mods]")
{
	for (const EEdition Edition : {EEdition::Jazz1, EEdition::Jazz2})
	{
		const FInstalledEdition* const Installed = Tests::PlayerGames().Find(Edition);
		if (Installed == nullptr)
		{
			SKIP("the player's copy was not found");
		}
		FAtMenus Game(*Installed);
		Game.OpenMods();
		// The last line but for the way back is the only mod.
		Game.Run->Tap("Up", 30);
		Game.Run->Tap("Up", 30);
		Game.Run->Tap("Enter", 30);
		CHECK(Game.Host.Chosen.ModOptions.Off == std::vector<std::string>{"Winter"});
		Game.Run->Tap("Enter", 30);
		CHECK(Game.Host.Chosen.ModOptions.Off.empty());
		Game.Run->Tap("Up", 30);
		Game.Run->Tap("Left", 30);
		CHECK_FALSE(Game.Host.Chosen.ModOptions.bOwnFiles);
		CHECK_FALSE(Game.Host.WentTo);
		Game.Run->Tap("Escape", 60);
		REQUIRE(Game.Host.WentTo);
		CHECK(Game.Host.WentTo->Game == Edition);
		CHECK(Game.Host.WentTo->bToMenus);
	}
}

TEST_CASE("The page for mods leads to the editor", "[Jazz1][Jazz2][Mods][Editor]")
{
	for (const EEdition Edition : {EEdition::Jazz1, EEdition::Jazz2})
	{
		const FInstalledEdition* const Installed = Tests::PlayerGames().Find(Edition);
		if (Installed == nullptr)
		{
			SKIP("the player's copy was not found");
		}
		FAtMenus Game(*Installed);
		Game.OpenMods();
		Game.Run->Tap("Enter", 30);
		REQUIRE(Game.Host.WentTo);
		REQUIRE(Game.Host.WentTo->Editor);
		CHECK(Game.Host.WentTo->Editor->Home == Edition);
	}
}

TEST_CASE("The page for mods puts a game's content out and makes a mod of what is the player's", "[Jazz1][Jazz2][Mods]")
{
	for (const EEdition Edition : {EEdition::Jazz1, EEdition::Jazz2})
	{
		const FInstalledEdition* const Installed = Tests::PlayerGames().Find(Edition);
		if (Installed == nullptr)
		{
			SKIP("the player's copy was not found");
		}
		FAtMenus Game(*Installed);
		Game.Player.Write("Assets/" + std::string(EditionOf(Edition).Key) + "/words/" + (Edition == EEdition::Jazz1 ? "planets.txt" : "english.txt"),
			Edition == EEdition::Jazz1 ? "000 = \"Carrotus\"\n" : "text.003 = \"Carrotus\"\n");
		Game.OpenMods();
		Game.Down(3);
		Game.Run->Tap("Enter", 30);
		const std::filesystem::path Shared = Mods::FolderOfMod(Game.Player.Path, "My Mod", Edition);
		REQUIRE(Game.WaitForFile(Shared / "words"));
		CHECK_FALSE(Game.Host.WentTo);
		// The next line shows the folder, and the one after it reads all files again.
		Game.Down(1);
		Game.Run->Tap("Enter", 30);
		CHECK(Game.Host.WasShown == Game.Player.Path);
		Game.Down(1);
		Game.Run->Tap("Enter", 30);
		CHECK(Game.Host.WentTo);
	}
}

TEST_CASE("Long names and values stay on the page for mods, and clear of each other", "[Jazz2][Mods]")
{
	const FInstalledEdition* const Installed = Tests::PlayerGames().Find(EEdition::Jazz2);
	if (Installed == nullptr)
	{
		SKIP("the player's copy was not found");
	}
	FAtMenus Game(*Installed);
	Game.Player.Write("Mods/A Mod with a Rather Long Name of Its Own/jazz2/sounds/a.wav", "x");
	constexpr int32 Width = 640;
	Game.Run->Game->SetArea({Width * 2, 720});
	Game.OpenMods();
	Game.Down(2);
	Game.Run->Tap("Enter", 30);
	REQUIRE(Game.WaitForFile(Mods::FolderOfCharacters(Game.Player.Path) / "My Character" / "character.txt"));
	Game.Run->Step(60);
	// Letters are what is small there. Each row has them side by side, between the headline and the foot, which reach the edge as the original's do.
	std::map<int32, std::map<int32, int32>> Letters;
	for (const FFrameItem& Item : Game.Run->Game->Latest().Items)
	{
		constexpr int32 LargestLetter = 32;
		constexpr int32 Headline = 100;
		constexpr int32 Foot = 320;
		const FImageSheet::FPlace Shown = Item.Image == FFrameItem::None ? FImageSheet::FPlace{} : Game.Run->Game->Sheet().Place(Item.Image);
		const int32 Y = (Item.Y >> 16) + Item.OffsetY;
		if (Shown.Width > 0 && Shown.Width < LargestLetter && Shown.Height < LargestLetter && Y >= Headline && Y < Foot)
		{
			const int32 X = (Item.X >> 16) + Item.OffsetX;
			Letters[Y + Shown.Height][X] = X + Shown.Width;
		}
	}
	// They stand on one line, but for tails and shadows, which go down less far than the next row.
	constexpr int32 LowestTail = 15;
	std::vector<std::map<int32, int32>> Rows;
	int32 Line = 0;
	for (const auto& [Bottom, Across] : Letters)
	{
		if (Rows.empty() || Bottom > Line + LowestTail)
		{
			Rows.emplace_back();
			Line = Bottom;
		}
		Rows.back().insert(Across.begin(), Across.end());
	}
	CHECK(Rows.size() == 10);
	for (const std::map<int32, int32>& Row : Rows)
	{
		CAPTURE(&Row - Rows.data());
		CHECK(Row.rbegin()->second <= Width);
		// Two letters of a word may share a column or two, and those of the chosen line sway.
		constexpr int32 Close = 5;
		for (auto Letter = std::next(Row.begin()); Letter != Row.end(); ++Letter)
		{
			CHECK(Letter->first >= std::prev(Letter)->second - Close);
		}
	}
}

TEST_CASE("The page for mods makes characters that play like a rabbit there is", "[Jazz1][Jazz2][Mods]")
{
	for (const EEdition Edition : {EEdition::Jazz1, EEdition::Jazz2})
	{
		const FInstalledEdition* const Installed = Tests::PlayerGames().Find(Edition);
		if (Installed == nullptr)
		{
			SKIP("the player's copy was not found");
		}
		const bool bIsFirst = Edition == EEdition::Jazz1;
		FAtMenus Game(*Installed);
		Game.OpenMods();
		Game.Down(2);
		Game.Run->Tap("Enter", 30);
		const std::filesystem::path Folder = Mods::FolderOfCharacters(Game.Player.Path);
		REQUIRE(Game.WaitForFile(Folder / "My Character" / "character.txt"));
		Game.Run->Step(30);
		CHECK_FALSE(Game.Host.WentTo);
		// The next one: first the line says again whom it would play like, then somebody else. With the first game alone there is only its Jazz.
		Game.Run->Tap("Right", 30);
		Game.Run->Tap("Right", 30);
		Game.Run->Tap("Enter", 1);
		// Whoever leaves the page at once gets it as well.
		Game.Run->Tap("Escape", 60);
		REQUIRE(Game.Host.WentTo);
		const Mods::FCast Cast = Mods::FCast::Find(Game.Player.Path, {});
		REQUIRE(Cast.Count() == 2);
		CHECK(Cast.Get(1)->Name == "My Character");
		CHECK(Cast.Get(1)->Base == (bIsFirst ? Mods::EPlaysLike::FirstJazz : Mods::EPlaysLike::Jazz));
		CHECK(Cast.Get(2)->Key == "My Character 2");
		CHECK(Cast.Get(2)->Base == (bIsFirst ? Mods::EPlaysLike::FirstJazz : Mods::EPlaysLike::Spaz));
	}
}
