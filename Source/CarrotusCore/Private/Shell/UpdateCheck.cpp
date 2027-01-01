#include "Shell/UpdateCheck.h"

#include "Shell/WebPages.h"

#include <array>
#include <charconv>
#include <optional>
#include <utility>

namespace Carrotus
{
	namespace
	{
		/** A version's numbers, "0.9.0" or a release's tag "v0.9.0"; those it leaves out are 0. */
		using FVersionParts = std::array<int32, 4>;

		std::optional<FVersionParts> ReadVersion(std::string_view Text)
		{
			if (Text.starts_with('v'))
			{
				Text.remove_prefix(1);
			}
			FVersionParts Parts{};
			for (int32& Part : Parts)
			{
				const auto [End, Error] = std::from_chars(Text.data(), Text.data() + Text.size(), Part);
				if (Error != std::errc() || Part < 0)
				{
					return std::nullopt;
				}
				Text.remove_prefix(static_cast<std::size_t>(End - Text.data()));
				if (Text.empty())
				{
					return Parts;
				}
				if (Text.front() != '.')
				{
					return std::nullopt;
				}
				Text.remove_prefix(1);
			}
			return std::nullopt;
		}

		/** Three numbers, and the fourth where there is one. */
		std::string TextOf(const FVersionParts& Parts)
		{
			const std::string Text = std::to_string(Parts[0]) + "." + std::to_string(Parts[1]) + "." + std::to_string(Parts[2]);
			return Parts[3] == 0 ? Text : Text + "." + std::to_string(Parts[3]);
		}

		/** The release's tag. Within the answer's texts a quote has a backslash before it, so that the quoted key is found only where it is one. */
		std::string_view TagIn(std::string_view Body)
		{
			constexpr std::string_view Key = "\"tag_name\"";
			constexpr std::string_view Blank = " \t\r\n";
			const auto After = [&](std::size_t From, char Sign)
			{
				const std::size_t At = From < Body.size() ? Body.find_first_not_of(Blank, From) : std::string_view::npos;
				return At != std::string_view::npos && Body[At] == Sign ? At + 1 : std::string_view::npos;
			};
			const std::size_t At = Body.find(Key);
			const std::size_t Colon = At != std::string_view::npos ? After(At + Key.size(), ':') : At;
			const std::size_t Begin = Colon != std::string_view::npos ? After(Colon, '"') : Colon;
			const std::size_t End = Begin != std::string_view::npos ? Body.find('"', Begin) : Begin;
			return End != std::string_view::npos ? Body.substr(Begin, End - Begin) : std::string_view();
		}
	}

	FUpdateCheck::FUpdateCheck(std::string InVersion, IWebPages* InWeb, FLogged InLogged) : Runs(std::move(InVersion)), Web(InWeb), Log(std::move(InLogged)) {}

	void FUpdateCheck::Ask()
	{
		if (Web == nullptr || Known == EUpdateState::Asking)
		{
			return;
		}
		Asked = Web->Ask(std::string(ReleaseAddress));
		Known = Asked != 0 ? EUpdateState::Asking : EUpdateState::Failed;
	}

	EUpdateState FUpdateCheck::State()
	{
		const std::optional<FWebAnswer> Answer = Known == EUpdateState::Asking ? Web->TakeAnswer(Asked) : std::nullopt;
		if (Answer)
		{
			constexpr int32 Found = 200;
			Newest.clear();
			Known = EUpdateState::Failed;
			if (Answer->Status == Found)
			{
				Read(Answer->Body);
			}
			switch (Known)
			{
			case EUpdateState::Older: Log("Carrotus " + Newest + " is out; this is " + Runs); break;
			case EUpdateState::Newest: Log("Carrotus " + Runs + " is the newest version"); break;
			default: Log("GitHub does not tell of the newest version (status " + std::to_string(Answer->Status) + ")"); break;
			}
		}
		return Known;
	}

	void FUpdateCheck::Read(const std::string& Body)
	{
		const std::optional<FVersionParts> Out = ReadVersion(TagIn(Body));
		const std::optional<FVersionParts> Here = ReadVersion(Runs);
		if (Out && Here)
		{
			Known = *Here < *Out ? EUpdateState::Older : EUpdateState::Newest;
			Newest = *Here < *Out ? TextOf(*Out) : std::string();
		}
	}

	void FUpdateCheck::OpenPage()
	{
		if (Web != nullptr)
		{
			Web->Open(std::string(PageAddress));
		}
	}
}
