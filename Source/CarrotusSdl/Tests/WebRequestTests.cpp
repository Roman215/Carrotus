#include "App/SystemWebPages.h"
#include "Kit/WebFetch.h"
#include "Kit/WebRequest.h"
#include "Shell/UpdateCheck.h"

#include <SDL3/SDL_timer.h>
#include <catch_amalgamated.hpp>

#include <optional>
#include <string>

namespace
{
	/** The answer to a request, waited for past the time a server has: some systems drop what others refuse at once. */
	std::optional<SdlKit::FWebPage> AnswerTo(SdlKit::FWebRequest& Request)
	{
		for (int Waited = 0; Waited < (SdlKit::AnswerSeconds + 5) * 100; ++Waited)
		{
			if (std::optional<SdlKit::FWebPage> Page = Request.Take())
			{
				return Page;
			}
			SDL_Delay(10);
		}
		return std::nullopt;
	}
}

TEST_CASE("A web request nobody answers ends with no status and no page", "[Sdl]")
{
	// Nothing listens at this computer's own port 1, and the second is no address: neither test leaves the computer.
	for (const char* Address : {"http://127.0.0.1:1/latest", "no address"})
	{
		CAPTURE(Address);
		SdlKit::FWebRequest Request({Address, "Carrotus/Test"});
		const std::optional<SdlKit::FWebPage> Page = AnswerTo(Request);
		REQUIRE(Page);
		CHECK(Page->Status == 0);
		CHECK(Page->Body.empty());
		CHECK_FALSE(Request.Take());
	}
}

TEST_CASE("A web request can be given up before its answer", "[Sdl]")
{
	const Uint64 Begun = SDL_GetTicks();
	{
		const SdlKit::FWebRequest Request({"http://127.0.0.1:1/latest", "Carrotus/Test"});
	}
	CHECK(SDL_GetTicks() - Begun < 10000);
}

// Asks GitHub itself, so it runs only when it is named: CarrotusSdlTests "[Web]". Until the port has a public release GitHub answers 404.
TEST_CASE("The newest release is learnt from GitHub", "[.][Web]")
{
	Carrotus::Sdl::FSystemWebPages Web;
	std::string Told;
	Carrotus::FUpdateCheck Updates("0.0.1", &Web, [&Told](const std::string& Line) { Told = Line; });
	Updates.Ask();
	for (int Waited = 0; Waited < 3000 && Updates.State() == Carrotus::EUpdateState::Asking; ++Waited)
	{
		SDL_Delay(10);
	}
	WARN(Told);
	const bool bIsOut = Updates.State() == Carrotus::EUpdateState::Older && !Updates.Newer().empty();
	CHECK((bIsOut || Told == "GitHub does not tell of the newest version (status 404)"));
}
