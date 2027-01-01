#include "Kit/FolderCopy.h"

#include "Kit/AndroidActivity.h"

#include <SDL3/SDL_platform_defines.h>

namespace SdlKit
{
#if defined(SDL_PLATFORM_ANDROID)
	bool FFolderCopy::IsAvailable() { return true; }

	void FFolderCopy::Begin(const std::string& Into, std::initializer_list<std::string_view> Marks)
	{
		std::string Asked = Into;
		for (const std::string_view Mark : Marks)
		{
			Asked += '\n';
			Asked += Mark;
		}
		AskActivity("copyFolder", Asked);
		bUnderWay = true;
	}

	std::optional<FFolderCopy::EEnd> FFolderCopy::TakeEnd()
	{
		const std::string End = bUnderWay ? AskActivity("endOfCopy", "") : std::string();
		if (End.empty())
		{
			return std::nullopt;
		}
		bUnderWay = false;
		return End == "copied" ? EEnd::Copied : End == "nothing" ? EEnd::NothingFound : End == "failed" ? EEnd::Failed : EEnd::GivenUp;
	}
#else
	bool FFolderCopy::IsAvailable() { return false; }
	void FFolderCopy::Begin(const std::string&, std::initializer_list<std::string_view>) {}
	std::optional<FFolderCopy::EEnd> FFolderCopy::TakeEnd() { return std::nullopt; }
#endif
}
