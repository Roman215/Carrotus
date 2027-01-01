#include "Foundation/KeyValueText.h"

#include <charconv>
#include <system_error>

namespace Carrotus
{
	namespace
	{
		std::string_view Trimmed(std::string_view Text)
		{
			constexpr std::string_view Blanks = " \t\r";
			const std::size_t First = Text.find_first_not_of(Blanks);
			if (First == std::string_view::npos)
			{
				return {};
			}
			return Text.substr(First, Text.find_last_not_of(Blanks) - First + 1);
		}

		std::vector<std::string> SplitWords(std::string_view Text)
		{
			std::vector<std::string> Result;
			std::size_t At = 0;
			while (At < Text.size())
			{
				const std::size_t Start = Text.find_first_not_of(" \t", At);
				if (Start == std::string_view::npos)
				{
					break;
				}
				const std::size_t End = std::min(Text.find_first_of(" \t", Start), Text.size());
				Result.emplace_back(Text.substr(Start, End - Start));
				At = End;
			}
			return Result;
		}
	}

	void FKeyValueWriter::Words(std::string_view Key, const std::vector<std::string>& Values)
	{
		std::string Joined;
		for (const std::string& Value : Values)
		{
			Joined += Joined.empty() ? "" : " ";
			Joined += Value;
		}
		Line(Key, Joined);
	}

	void FKeyValueWriter::Line(std::string_view Key, std::string_view Value)
	{
		Written.append(Key).append(Value.empty() ? " =" : " = ").append(Value).push_back('\n');
	}

	FKeyValueReader::FKeyValueReader(std::string_view Text)
	{
		while (!Text.empty())
		{
			const std::size_t End = std::min(Text.find('\n'), Text.size());
			const std::string_view Line = Trimmed(Text.substr(0, End));
			Text.remove_prefix(std::min(End + 1, Text.size()));
			const std::size_t Equals = Line.find('=');
			if (Line.empty() || Line.front() == '#' || Equals == std::string_view::npos)
			{
				continue;
			}
			Values.insert_or_assign(std::string(Trimmed(Line.substr(0, Equals))), std::string(Trimmed(Line.substr(Equals + 1))));
		}
	}

	void FKeyValueReader::Flag(std::string_view Key, bool& Value) const
	{
		if (const std::string* Text = Find(Key); Text != nullptr && (*Text == "true" || *Text == "false"))
		{
			Value = *Text == "true";
		}
	}

	void FKeyValueReader::Level(std::string_view Key, int32& Value, int32 Min, int32 Max) const
	{
		if (const std::string* Text = Find(Key))
		{
			int32 Read = 0;
			const std::from_chars_result Parsed = std::from_chars(Text->data(), Text->data() + Text->size(), Read);
			if (Parsed.ec == std::errc() && Parsed.ptr == Text->data() + Text->size())
			{
				Value = std::clamp(Read, Min, Max);
			}
		}
	}

	std::optional<std::vector<std::string>> FKeyValueReader::Words(std::string_view Key) const
	{
		if (const std::string* Text = Find(Key))
		{
			return SplitWords(*Text);
		}
		return std::nullopt;
	}

	const std::string* FKeyValueReader::Find(std::string_view Key) const
	{
		const auto Found = Values.find(Key);
		return Found != Values.end() ? &Found->second : nullptr;
	}

	std::vector<std::pair<std::string_view, std::string_view>> FKeyValueReader::Prefixed(std::string_view Prefix) const
	{
		std::vector<std::pair<std::string_view, std::string_view>> Found;
		for (auto At = Values.lower_bound(Prefix); At != Values.end() && std::string_view(At->first).starts_with(Prefix); ++At)
		{
			Found.emplace_back(std::string_view(At->first).substr(Prefix.size()), At->second);
		}
		return Found;
	}
}
