#include "App/SystemWebPages.h"

#include <SDL3/SDL_error.h>
#include <SDL3/SDL_log.h>
#include <SDL3/SDL_misc.h>

#include <utility>

namespace Carrotus::Sdl
{
	uint32 FSystemWebPages::Ask(const std::string& Address)
	{
		Requests[++LastNumber] = std::make_unique<SdlKit::FWebRequest>(SdlKit::FWebQuery{Address, "Carrotus/" CARROTUS_VERSION});
		return LastNumber;
	}

	std::optional<FWebAnswer> FSystemWebPages::TakeAnswer(uint32 Number)
	{
		const auto Asked = Requests.find(Number);
		std::optional<SdlKit::FWebPage> Page = Asked != Requests.end() ? Asked->second->Take() : std::nullopt;
		if (!Page)
		{
			return std::nullopt;
		}
		Requests.erase(Asked);
		return FWebAnswer{Page->Status, std::move(Page->Body)};
	}

	void FSystemWebPages::Open(const std::string& Address)
	{
		if (!SDL_OpenURL(Address.c_str()))
		{
			SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION, "No browser opened %s: %s", Address.c_str(), SDL_GetError());
		}
	}
}
