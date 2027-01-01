#include "Jazz1/Shell/Shell.h"
#include "Jazz2/Shell/Shell.h"
#include "Library/GameLibrary.h"
#include "Shell/UpdateCheck.h"
#include "Shell/WebPages.h"

#include "Support/PlayerGames.h"
#include "Support/ShellRun.h"

#include <catch_amalgamated.hpp>

using namespace Carrotus;

namespace
{
	/** The web with one answer in it, which it gives when it is let. */
	class FMadeUpWeb final : public IWebPages
	{
	public:
		uint32 Ask(const std::string& Address) override
		{
			Asked.push_back(Address);
			return bReaches ? static_cast<uint32>(Asked.size()) : 0;
		}
		std::optional<FWebAnswer> TakeAnswer(uint32 Number) override { return Number == Asked.size() && bAnswers ? std::optional(Answer) : std::nullopt; }
		void Open(const std::string& Address) override { Opened.push_back(Address); }

		std::vector<std::string> Asked;
		std::vector<std::string> Opened;
		FWebAnswer Answer;
		bool bReaches = true;
		bool bAnswers = true;
	};

	FWebAnswer Release(const std::string& Tag) { return {200, "{\"url\": \"x\", \"tag_name\" : \"" + Tag + "\", \"body\": \"a \\\"tag_name\\\": \\\"v9\\\"\"}"}; }

	/** A game with its main menu before it. */
	std::unique_ptr<Tests::FShellRun> AtMainMenu(const FInstalledEdition& Installed, Tests::FMadeUpHost& Host)
	{
		const bool bIsFirst = Installed.Edition == EEdition::Jazz1;
		const FGameEntry Entry{.Game = Installed.Edition, .bToMenus = true};
		auto Shell = bIsFirst ? Jazz1::FShell::Open(Installed, Host, Entry) : Jazz2::FShell::Open(Installed, Host, Entry);
		REQUIRE(Shell);
		auto Run = std::make_unique<Tests::FShellRun>(std::move(Shell.Value()), Host);
		Run->Step(300);
		if (!bIsFirst)
		{
			// Past its title.
			Run->Tap("Enter", 200);
		}
		return Run;
	}
}

TEST_CASE("A release is newer by its numbers, not by its letters", "[Updates]")
{
	struct FCase
	{
		std::string Runs;
		std::string Tag;
		EUpdateState State;
		std::string Newer;
	};
	const FCase Cases[] = {
		{"0.9.0", "v0.9.1", EUpdateState::Older, "0.9.1"},
		{"0.9.0", "0.10.0", EUpdateState::Older, "0.10.0"},
		{"0.9.0", "v1.0", EUpdateState::Older, "1.0.0"},
		{"0.9.0", "v0.9.0.1", EUpdateState::Older, "0.9.0.1"},
		{"0.9.0", "v0.9.0", EUpdateState::Newest, ""},
		{"0.10.0", "v0.9.9", EUpdateState::Newest, ""},
		{"0.9.0", "nightly", EUpdateState::Failed, ""},
		{"0.9.0", "v0.9.x", EUpdateState::Failed, ""},
		{"0.9.0", "v1.2.3.4.5", EUpdateState::Failed, ""},
	};
	for (const FCase& Case : Cases)
	{
		CAPTURE(Case.Runs, Case.Tag);
		FMadeUpWeb Web;
		Web.Answer = Release(Case.Tag);
		std::vector<std::string> Told;
		FUpdateCheck Updates(Case.Runs, &Web, [&Told](const std::string& Line) { Told.push_back(Line); });
		CHECK(Updates.State() == EUpdateState::Unknown);
		Updates.Ask();
		CHECK(Updates.State() == Case.State);
		CHECK(Updates.Newer() == Case.Newer);
		CHECK(Told.size() == 1);
	}
}

TEST_CASE("Whoever is offline, or asks before there is a release, plays on", "[Updates]")
{
	std::vector<std::string> Told;
	const auto Log = [&Told](const std::string& Line) { Told.push_back(Line); };
	FMadeUpWeb Web;
	for (const FWebAnswer& Answer : {FWebAnswer{}, FWebAnswer{404, "{\"message\": \"Not Found\"}"}, FWebAnswer{200, "{}"}, FWebAnswer{200, "{\"tag_name\""}, FWebAnswer{200, "{\"tag_name\": \"v0.9"}})
	{
		CAPTURE(Answer.Body);
		Web.Answer = Answer;
		FUpdateCheck Updates("0.9.0", &Web, Log);
		Updates.Ask();
		CHECK(Updates.State() == EUpdateState::Failed);
		CHECK(Updates.Newer().empty());
	}
	Web.bReaches = false;
	FUpdateCheck Unreached("0.9.0", &Web, Log);
	Unreached.Ask();
	CHECK(Unreached.State() == EUpdateState::Failed);
	// Without the web there is only the version.
	FUpdateCheck Alone("0.9.0", nullptr, Log);
	Alone.Ask();
	Alone.OpenPage();
	CHECK(Alone.State() == EUpdateState::Unknown);
	CHECK_FALSE(Alone.MayAsk());
}

TEST_CASE("GitHub is asked once at a time", "[Updates]")
{
	FMadeUpWeb Web;
	Web.bAnswers = false;
	FUpdateCheck Updates("0.9.0", &Web, [](const std::string&) {});
	Updates.Ask();
	Updates.Ask();
	CHECK(Web.Asked == std::vector<std::string>{std::string(FUpdateCheck::ReleaseAddress)});
	CHECK(Updates.State() == EUpdateState::Asking);
	Web.Answer = Release("v0.9.0");
	Web.bAnswers = true;
	CHECK(Updates.State() == EUpdateState::Newest);
	Updates.Ask();
	CHECK(Web.Asked.size() == 2);
}

TEST_CASE("Both games' titles show the port's mark where a version is told, and nothing else of them changes", "[Jazz1][Jazz2][Updates]")
{
	for (const EEdition Edition : {EEdition::Jazz1, EEdition::Jazz2})
	{
		const FInstalledEdition* const Installed = Tests::PlayerGames().Find(Edition);
		if (Installed == nullptr)
		{
			SKIP("the player's copy was not found");
		}
		CAPTURE(EditionOf(Edition).Title);
		Tests::FMadeUpHost Plain, Told, News;
		FMadeUpWeb Web;
		Web.Answer = Release("v0.9.1");
		FUpdateCheck Same("0.9.0", nullptr, [](const std::string&) {});
		FUpdateCheck Newer("0.9.0", &Web, [](const std::string&) {});
		Newer.Ask();
		Told.Version = &Same;
		News.Version = &Newer;
		const auto Without = AtMainMenu(*Installed, Plain);
		const auto With = AtMainMenu(*Installed, Told);
		const auto WithNews = AtMainMenu(*Installed, News);
		// In the first game it is one picture more; in the second one, its shadow and its letters are pictures of their own.
		const std::size_t More = With->Game->Latest().Items.size() - Without->Game->Latest().Items.size();
		CHECK(More >= (Edition == EEdition::Jazz1 ? 1 : 5));
		CHECK(WithNews->Game->Latest().Items.size() >= With->Game->Latest().Items.size());
		// It has colours of its own.
		CHECK(With->Game->Latest().Colours.size() == Without->Game->Latest().Colours.size() + 1);
		// Shown for as long as the player likes, it is always the same picture.
		const uint32 Sheet = With->Game->SheetNumber();
		const int32 Images = With->Game->Sheet().ImageCount();
		With->Step(500);
		CHECK(With->Game->SheetNumber() == Sheet);
		CHECK(With->Game->Sheet().ImageCount() == Images);
	}
}

TEST_CASE("On a touched screen the first title's mark is out of the fingers' way", "[Jazz1][Updates]")
{
	const FInstalledEdition* const Installed = Tests::PlayerGames().Find(EEdition::Jazz1);
	if (Installed == nullptr)
	{
		SKIP("the player's copy was not found");
	}
	FUpdateCheck Same("0.9.0", nullptr, [](const std::string&) {});
	Tests::FMadeUpHost Host, Touched;
	Host.Version = Touched.Version = &Same;
	Touched.bTouched = true;
	const auto Below = AtMainMenu(*Installed, Host), Above = AtMainMenu(*Installed, Touched);
	const FFrame& Frame = Below->Game->Latest();
	const FFrameItem& There = Frame.Items.back();
	const FFrameItem& Here = Above->Game->Latest().Items.back();
	CHECK(There.X < Frame.Width / 4);
	CHECK(There.Y > Frame.Height / 2);
	CHECK(Here.X > Frame.Width / 2);
	CHECK(Here.Y < Frame.Height / 4);
}

TEST_CASE("The page for updates asks, leads to the newer version, and turns the question at the start off", "[Jazz1][Jazz2][Updates]")
{
	for (const EEdition Edition : {EEdition::Jazz1, EEdition::Jazz2})
	{
		const FInstalledEdition* const Installed = Tests::PlayerGames().Find(Edition);
		if (Installed == nullptr)
		{
			SKIP("the player's copy was not found");
		}
		CAPTURE(EditionOf(Edition).Title);
		Tests::FMadeUpHost Host;
		FMadeUpWeb Web;
		FUpdateCheck Updates("0.9.0", &Web, [](const std::string&) {});
		Host.Version = &Updates;
		const auto Run = AtMainMenu(*Installed, Host);
		// Options is the fourth line of both games, and Updates the last there but for the way back.
		for (int32 Time = 0; Time < 3; ++Time)
		{
			Run->Tap("Down", 30);
		}
		Run->Tap("Enter", 200);
		Run->Tap("Up", 30);
		Run->Tap("Up", 30);
		Run->Tap("Enter", 200);
		CHECK(Web.Asked.empty());
		Web.Answer = Release("v0.9.1");
		Run->Tap("Enter", 30);
		CHECK(Web.Asked.size() == 1);
		CHECK(Updates.State() == EUpdateState::Older);
		CHECK(Web.Opened.empty());
		Run->Tap("Enter", 30);
		CHECK(Web.Asked.size() == 1);
		CHECK(Web.Opened == std::vector<std::string>{std::string(FUpdateCheck::PageAddress)});
		Run->Tap("Down", 30);
		Run->Tap("Enter", 30);
		CHECK_FALSE(Host.Chosen.bAsksForUpdates);
	}
}
