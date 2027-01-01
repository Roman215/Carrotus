#include "Shell/EngineWebPages.h"

#include "CarrotusLog.h"
#include "HAL/PlatformProcess.h"
#include "HttpModule.h"
#include "Interfaces/IHttpResponse.h"
#include "Misc/ConfigCacheIni.h"

namespace
{
	constexpr float AnswerSeconds = 15.0f;
}

FString ProjectVersion()
{
	FString Version;
	GConfig->GetString(TEXT("/Script/EngineSettings.GeneralProjectSettings"), TEXT("ProjectVersion"), Version, GGameIni);
	return Version;
}

FEngineWebPages::~FEngineWebPages()
{
	for (const TPair<uint32, FAsked>& Question : Questions)
	{
		Question.Value.Request->OnProcessRequestComplete().Unbind();
		Question.Value.Request->CancelRequest();
	}
}

uint32 FEngineWebPages::Ask(const std::string& Address)
{
	const FHttpRequestRef Request = FHttpModule::Get().CreateRequest();
	Request->SetURL(UTF8_TO_TCHAR(Address.c_str()));
	Request->SetVerb(TEXT("GET"));
	// The engine's own agent names the computer's system.
	Request->SetHeader(TEXT("User-Agent"), TEXT("Carrotus/") + ProjectVersion());
	Request->SetTimeout(AnswerSeconds);
	const uint32 Number = ++LastNumber;
	Request->OnProcessRequestComplete().BindLambda([this, Number](FHttpRequestPtr, FHttpResponsePtr Response, bool bAnswered)
	{
		if (FAsked* const Asked = Questions.Find(Number))
		{
			Carrotus::FWebAnswer& Answer = Asked->Answer.emplace();
			if (bAnswered && Response.IsValid())
			{
				const TArray<uint8>& Content = Response->GetContent();
				Answer.Status = Response->GetResponseCode();
				Answer.Body.assign(reinterpret_cast<const char*>(Content.GetData()), static_cast<std::size_t>(Content.Num()));
			}
		}
	});
	Questions.Add(Number, {Request, std::nullopt});
	if (!Request->ProcessRequest())
	{
		Request->OnProcessRequestComplete().Unbind();
		Questions.Remove(Number);
		return 0;
	}
	return Number;
}

std::optional<Carrotus::FWebAnswer> FEngineWebPages::TakeAnswer(uint32 Number)
{
	FAsked* const Asked = Questions.Find(Number);
	if (Asked == nullptr || !Asked->Answer)
	{
		return std::nullopt;
	}
	std::optional<Carrotus::FWebAnswer> Taken = std::move(Asked->Answer);
	Questions.Remove(Number);
	return Taken;
}

void FEngineWebPages::Open(const std::string& Address)
{
	FString Error;
	FPlatformProcess::LaunchURL(UTF8_TO_TCHAR(Address.c_str()), nullptr, &Error);
	if (!Error.IsEmpty())
	{
		UE_LOG(LogCarrotus, Warning, TEXT("No browser opened %hs: %s"), Address.c_str(), *Error);
	}
}
