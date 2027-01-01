#include "Shell/KeyScript.h"

#include <algorithm>
#include <charconv>
#include <utility>

namespace Carrotus
{
	namespace
	{
		/** A tap is held as long as a finger holds a key: games look at what is down in a step. */
		constexpr int32 TapMilliseconds = 80;

		std::optional<int32> NumberOf(std::string_view Text)
		{
			int32 Number = 0;
			const auto [End, Error] = std::from_chars(Text.data(), Text.data() + Text.size(), Number);
			return Error == std::errc() && End == Text.data() + Text.size() && Number >= 0 ? std::optional(Number) : std::nullopt;
		}

		/** What stands before a sign and what after it; nothing without the sign. */
		std::optional<std::pair<std::string_view, std::string_view>> SplitAt(std::string_view Text, char Sign)
		{
			const std::size_t At = Text.find(Sign);
			return At == std::string_view::npos ? std::nullopt : std::optional(std::pair(Text.substr(0, At), Text.substr(At + 1)));
		}

		bool TakeStart(std::string_view& Text, char Sign)
		{
			const bool bIsThere = Text.starts_with(Sign);
			Text.remove_prefix(bIsThere ? 1 : 0);
			return bIsThere;
		}

		/** What one part of a script does, after so many milliseconds; false where it says nothing that is known. */
		bool AddPresses(std::string_view What, int32 At, std::vector<FKeyScript::FPress>& Presses)
		{
			if (TakeStart(What, '\''))
			{
				FKeyScript::FPress& Press = Presses.emplace_back();
				Press.At = At;
				Press.Typed = What;
				std::ranges::replace(Press.Typed, '<', FStepInput::Backspace);
				return !What.empty();
			}
			if (TakeStart(What, '@'))
			{
				const auto Sides = SplitAt(What, 'x');
				const std::optional<int32> X = Sides ? NumberOf(Sides->first) : std::nullopt, Y = Sides ? NumberOf(Sides->second) : std::nullopt;
				if (!X || !Y)
				{
					return false;
				}
				FKeyScript::FPress& Press = Presses.emplace_back();
				Press.At = At;
				Press.Place = {*X, *Y};
				return true;
			}
			const bool bOnlyDown = TakeStart(What, '+'), bOnlyUp = !bOnlyDown && TakeStart(What, '-');
			int32 Controller = 0;
			if (const auto Parts = SplitAt(What, '.'))
			{
				const std::optional<int32> Number = NumberOf(Parts->first);
				if (!Number)
				{
					return false;
				}
				Controller = std::clamp(*Number, 1, ControllerCount) - 1;
				What = Parts->second;
			}
			if (What.empty())
			{
				return false;
			}
			for (const bool bDown : {true, false})
			{
				if (bDown ? bOnlyUp : bOnlyDown)
				{
					continue;
				}
				FKeyScript::FPress& Press = Presses.emplace_back();
				Press.At = bDown || bOnlyUp ? At : At + TapMilliseconds;
				Press.Key = What;
				Press.Controller = Controller;
				Press.bDown = bDown;
			}
			return true;
		}
	}

	std::optional<FKeyScript> FKeyScript::Parse(std::string_view Text)
	{
		FKeyScript Script;
		int32 At = 0;
		while (!Text.empty())
		{
			const std::size_t End = std::min(Text.find(','), Text.size());
			const auto Parts = SplitAt(Text.substr(0, End), ':');
			const std::optional<int32> Wait = Parts ? NumberOf(Parts->first) : std::nullopt;
			if (!Wait || !AddPresses(Parts->second, At += *Wait, Script.Presses))
			{
				return std::nullopt;
			}
			Text.remove_prefix(std::min(End + 1, Text.size()));
		}
		std::ranges::stable_sort(Script.Presses, {}, &FPress::At);
		return Script;
	}

	std::span<const FKeyScript::FPress> FKeyScript::TakeDue(double Seconds)
	{
		constexpr double MillisecondsPerSecond = 1000.0;
		const std::size_t First = Next;
		while (Next < Presses.size() && Presses[Next].At <= Seconds * MillisecondsPerSecond)
		{
			++Next;
		}
		return std::span<const FPress>(Presses).subspan(First, Next - First);
	}
}
