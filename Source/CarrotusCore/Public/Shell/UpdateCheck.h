#pragma once

#include "Foundation/Types.h"

#include <functional>
#include <string>
#include <string_view>

namespace Carrotus
{
	class IWebPages;

	/** What is known of newer versions. */
	enum class EUpdateState : uint8
	{
		/** Nobody has asked yet. */
		Unknown,
		Asking,
		Newest,
		/** A newer one is out. */
		Older,
		/** GitHub could not be asked, or does not tell. */
		Failed,
	};

	/** The version of the port that runs, and whether a newer one is out: GitHub is asked for its latest release. Nothing is fetched or installed. */
	class FUpdateCheck
	{
	public:
		static constexpr std::string_view ReleaseAddress = "https://api.github.com/repos/Roman215/Carrotus/releases/latest";
		static constexpr std::string_view PageAddress = "https://github.com/Roman215/Carrotus/releases/latest";

		/** Takes a line for the log. */
		using FLogged = std::function<void(const std::string& Line)>;

		/** Without the web, which outlasts it, only the version is told. */
		CARROTUSCORE_API FUpdateCheck(std::string InVersion, IWebPages* InWeb, FLogged InLogged);

		const std::string& Version() const { return Runs; }
		/** Whether it can be asked at all. */
		bool MayAsk() const { return Web != nullptr; }
		/** Without waiting for the answer. */
		CARROTUSCORE_API void Ask();
		/** An answer that has come is taken first. */
		CARROTUSCORE_API EUpdateState State();
		/** The newer version's number; empty while none is known. */
		const std::string& Newer() const { return Newest; }
		/** Shows the player where it is to be had. */
		CARROTUSCORE_API void OpenPage();

	private:
		void Read(const std::string& Body);

		const std::string Runs;
		IWebPages* const Web;
		const FLogged Log;
		EUpdateState Known = EUpdateState::Unknown;
		std::string Newest;
		/** The question under way. */
		uint32 Asked = 0;
	};
}
