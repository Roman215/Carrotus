#pragma once

#include "CoreMinimal.h"
#include "Interfaces/IHttpRequest.h"
#include "Shell/WebPages.h"

#include <optional>
#include <string>

/** The version of the project's settings. */
FString ProjectVersion();

/** The web through the engine's HTTP requests, which are answered on the game's thread, and the system's browser. */
class FEngineWebPages final : public Carrotus::IWebPages
{
public:
	virtual ~FEngineWebPages() override;

	virtual uint32 Ask(const std::string& Address) override;
	virtual std::optional<Carrotus::FWebAnswer> TakeAnswer(uint32 Number) override;
	virtual void Open(const std::string& Address) override;

private:
	struct FAsked
	{
		FHttpRequestRef Request;
		std::optional<Carrotus::FWebAnswer> Answer;
	};

	/** The questions whose answers were not taken yet, by their numbers. */
	TMap<uint32, FAsked> Questions;
	uint32 LastNumber = 0;
};
