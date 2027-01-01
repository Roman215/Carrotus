#include "Library/GameFolder.h"
#include "Library/GameLibrary.h"
#include "Mods/GamePicture.h"
#include "Mods/ModFiles.h"
#include "Mods/PlayersMods.h"
#include "Mods/PutOut.h"
#include "Mods/Sharing.h"

#include "Support/PlayerGames.h"
#include "Support/ScratchFolder.h"

#include <catch_amalgamated.hpp>

#include <algorithm>
#include <array>
#include <chrono>
#include <thread>

using namespace Carrotus;

namespace
{
	void WaitFor(const Mods::FPartsWork& Work)
	{
		std::size_t Done = 0;
		while (!Work.IsOver())
		{
			CHECK(Work.PartsDone() >= Done);
			Done = Work.PartsDone();
			std::this_thread::sleep_for(std::chrono::milliseconds(5));
		}
	}

	std::size_t FilesIn(const std::filesystem::path& Folder)
	{
		std::error_code Error;
		const std::filesystem::recursive_directory_iterator All(Folder, Error);
		return Error ? 0 : static_cast<std::size_t>(std::count_if(begin(All), end(All), [](const auto& Entry) { return Entry.is_regular_file(); }));
	}

	std::string ReasonOf(const std::optional<FError>& Failure) { return Failure ? Failure->Message : std::string(); }

	std::string Text(std::span<const uint8> Bytes) { return {Bytes.begin(), Bytes.end()}; }
}

TEST_CASE("The folders of mods count in the order of their names, and the player's own files last", "[Mods]")
{
	const Tests::FScratchFolder Player("PlayersMods");
	CHECK(Mods::NamesOfMods(Player.Path).empty());
	Player.Write("Mods/winter/jazz1/sounds/a.wav", "x");
	Player.Write("Mods/Autumn/jazz2/sounds/a.wav", "x");
	Player.Write("Mods/Zebra/read me.txt", "x");
	Player.Write("Mods/.hidden/jazz1/sounds/a.wav", "x");
	Player.Write("Mods/files not used.txt", "x");
	CHECK(Mods::NamesOfMods(Player.Path) == std::vector<std::string>{"Autumn", "winter", "Zebra"});

	Mods::FModOptions Options;
	const std::filesystem::path Of = Player.Path / "Mods";
	const std::filesystem::path Own = Player.Path / "Assets" / "jazz1";
	CHECK(Mods::FoldersFor(EEdition::Jazz1, Player.Path, Options) == std::vector{Of / "Autumn" / "jazz1", Of / "winter" / "jazz1", Of / "Zebra" / "jazz1", Own});
	Options.Turn("winter");
	Options.bOwnFiles = false;
	CHECK(Mods::FoldersFor(EEdition::Jazz1, Player.Path, Options) == std::vector{Of / "Autumn" / "jazz1", Of / "Zebra" / "jazz1"});
	Options.Turn("winter");
	CHECK(Options.IsOn("winter"));
	CHECK(Mods::FoldersFor(EEdition::Jazz1, {}, Options).empty());
}

TEST_CASE("Work on parts can be stopped, and says how far it is", "[Mods]")
{
	std::atomic<int32> Done = 0;
	bool bEnded = false;
	const auto Parts = [] { return std::vector<Mods::FContentPart>(64, [] { return Mods::FContent(); }); };
	{
		const Mods::FPartsWork Work({Parts, [&Done](const Mods::FContent&) { ++Done; }, [&bEnded] { bEnded = true; }});
		WaitFor(Work);
		CHECK(Work.PartsDone() == 64);
		CHECK(Work.PartCount() == 64);
	}
	CHECK(Done == 64);
	CHECK(bEnded);

	Done = 0;
	bEnded = false;
	{
		const Mods::FPartsWork Work({Parts,
			[&Done](const Mods::FContent&) {
				++Done;
				std::this_thread::sleep_for(std::chrono::milliseconds(20));
			},
			[&bEnded] { bEnded = true; }});
	}
	CHECK(Done < 64);
	CHECK_FALSE(bEnded);
}

TEST_CASE("What a game has is put out, and shared again without anything of the game's", "[Jazz1][Jazz2][Mods]")
{
	for (const EEdition Edition : {EEdition::HolidayHare95, EEdition::ChristmasChronicles})
	{
		const FInstalledEdition* const Installed = Tests::PlayerGames().Find(Edition);
		if (Installed == nullptr)
		{
			SKIP("the player's copy was not found");
		}
		const bool bIsFirst = Edition == EEdition::HolidayHare95;
		const Tests::FScratchFolder Player("PutOut");
		const std::filesystem::path Out = Mods::FolderPutOut(Player.Path, Edition);
		const std::filesystem::path Own = Mods::FolderOfOwnFiles(Player.Path, Edition);
		{
			const Mods::FPutOut Work(*Installed, Out);
			WaitFor(Work.Work());
			CHECK(ReasonOf(Work.Failure()) == "");
			CHECK(Work.Written() == FilesIn(Out));
			CHECK(Work.Written() > 300);
		}
		// What is there stays: somebody may have painted in it.
		const std::string Painted = bIsFirst ? "original/words/menus.txt" : "original/words/english.txt";
		const std::string Folder = "Assets/" + std::string(EditionOf(Edition).Key) + "/";
		const std::string Words = Player.Read(Folder + Painted).value();
		Player.Write(Folder + Painted, "mine");
		{
			const Mods::FPutOut Work(*Installed, Out);
			WaitFor(Work.Work());
			CHECK(Work.Written() == 2);
		}
		CHECK(Player.Read(Folder + Painted) == "mine");

		// All of it as own files, which are no other than the game's: there is nothing to share.
		Player.Write(Folder + Painted, Words);
		std::filesystem::copy(Out, Own, std::filesystem::copy_options::recursive);
		std::filesystem::remove(Own / "sheets.txt");
		Mods::FToShare ToShared = Mods::ToShare(*Installed, Player.Path, "Shared");
		CHECK(ToShared.From == Own);
		ToShared.To = Player.Path / "Shared";
		{
			const Mods::FSharing Work({ToShared});
			WaitFor(Work.Work());
			CHECK(ReasonOf(Work.Failure()) == "");
			CHECK(Work.Written() == 0);
			CHECK(Work.LeftOut().empty());
			CHECK_FALSE(std::filesystem::exists(Player.Path / "Shared"));
		}

		// One picture changed, one word, a file with a name the game does not know, and a whole file of the game's.
		const std::shared_ptr<const Mods::FModFiles> Files = Mods::FModFiles::Gather(std::array{Own});
		const std::vector<Mods::FContentPart> Parts = Mods::ContentOf(*Installed);
		const Mods::FContent Part = Parts[bIsFirst ? 0 : 55]();
		REQUIRE(!Part.Pictures.empty());
		const Mods::FGamePicture& Was = Part.Pictures[0];
		Mods::FGamePicture Is = Was;
		const auto Solid = std::ranges::find_if(Is.Pixels, [](int16 Pixel) { return Pixel != Mods::FGamePicture::Clear; });
		REQUIRE(Solid != Is.Pixels.end());
		*Solid = *Solid == 0x20 ? int16{0x21} : int16{0x20};
		Player.Write(Folder + "pictures/" + Is.Name + ".png", Text(Mods::WriteFile(Is)));
		const std::string WordsFile = bIsFirst ? "words/menus.txt" : "words/english.txt";
		const std::size_t Line = Words.find(" = \"");
		const std::size_t Start = Words.rfind('\n', Line) + 1;
		const std::string Name = Words.substr(Start, Line - Start);
		Player.Write(Folder + WordsFile, "# mine\n" + Name + " = \"Carrots\"\n" + Words.substr(Words.find('\n', Line) + 1));
		Player.Write(Folder + "pictures/sprites/nobody.png", Text(Mods::WriteFile(Is)));
		const std::string Whole = bIsFirst ? "files/panel.000" : "files/anims.j2a";
		Player.Write(Folder + Whole, "whole");
		Player.Write(Folder + "files/mine.lev", "my own");
		{
			const Mods::FSharing Work({ToShared});
			WaitFor(Work.Work());
			CHECK(ReasonOf(Work.Failure()) == "");
			CHECK(Work.Written() == 3);
			CHECK(FilesIn(Player.Path / "Shared") == 3);
			REQUIRE(Work.LeftOut().size() == 2);
			CHECK(Work.LeftOut()[0].find("cannot be given") != std::string::npos);
			CHECK(Work.LeftOut()[1].find("nobody.png") != std::string::npos);
		}
		CHECK(Player.Read("Shared/files/mine.lev") == "my own");
		CHECK(Player.Read("Shared/" + WordsFile) == Name + " = \"Carrots\"\n");
		const std::shared_ptr<const Mods::FModFiles> Shared = Mods::FModFiles::Gather(std::array{Player.Path / "Shared"});
		const std::optional<Mods::FGamePicture> Back = Shared->Laid(Was);
		REQUIRE(Back);
		CHECK(Back->Pixels == Is.Pixels);
	}
}
