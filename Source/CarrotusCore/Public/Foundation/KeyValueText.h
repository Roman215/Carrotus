#pragma once

#include "Foundation/Types.h"

#include <algorithm>
#include <cstddef>
#include <functional>
#include <initializer_list>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace Carrotus
{
	/**
	 * A text of "key = value" lines, written a value at a time: a flag as true or false, a level as its number, a choice
	 * as the name of its value, words separated by spaces. The calls match FKeyValueReader's, so one list of a file's
	 * keys can both write and read it.
	 */
	class FKeyValueWriter
	{
	public:
		/** A text beginning with Header, which ends with its own line break. */
		explicit FKeyValueWriter(std::string_view Header = {}) : Written(Header) {}

		void Flag(std::string_view Key, const bool& Value) { Line(Key, Value ? "true" : "false"); }

		void Level(std::string_view Key, const int32& Value, int32, int32) { Line(Key, std::to_string(Value)); }

		/** Value as the Names' entry it numbers (an enumeration's, or false and true's). */
		template <typename TChoice>
		void Choice(std::string_view Key, const TChoice& Value, std::initializer_list<std::string_view> Names)
		{
			Line(Key, *(Names.begin() + static_cast<std::ptrdiff_t>(Value)));
		}

		CARROTUSCORE_API void Words(std::string_view Key, const std::vector<std::string>& Values);

		/** Key and its value as a line of its own; an empty value leaves "key =". */
		CARROTUSCORE_API void Line(std::string_view Key, std::string_view Value);

		const std::string& Text() const& { return Written; }
		std::string Text() && { return std::move(Written); }

	private:
		std::string Written;
	};

	/**
	 * The values of a text of "key = value" lines. Blank lines, lines beginning with '#' and lines without '=' are passed
	 * over; keys and values lose the blanks around them; a key written twice has its last value. Each read leaves its
	 * value as it was when the text lacks the key or cannot be read as the value asked for.
	 */
	class FKeyValueReader
	{
	public:
		CARROTUSCORE_API explicit FKeyValueReader(std::string_view Text);

		CARROTUSCORE_API void Flag(std::string_view Key, bool& Value) const;

		/** A number, held within Min and Max. */
		CARROTUSCORE_API void Level(std::string_view Key, int32& Value, int32 Min, int32 Max) const;

		template <typename TChoice>
		void Choice(std::string_view Key, TChoice& Value, std::initializer_list<std::string_view> Names) const
		{
			if (const std::string* Text = Find(Key))
			{
				const auto Found = std::find(Names.begin(), Names.end(), std::string_view(*Text));
				if (Found != Names.end())
				{
					Value = static_cast<TChoice>(Found - Names.begin());
				}
			}
		}

		/** The key's value as the words it holds; none when the text lacks the key. */
		CARROTUSCORE_API std::optional<std::vector<std::string>> Words(std::string_view Key) const;

		/** The key's value as the text has it; none when the text lacks the key. */
		CARROTUSCORE_API const std::string* Find(std::string_view Key) const;

		/** Each key beginning with Prefix, the rest of it with its value, in the keys' order. */
		CARROTUSCORE_API std::vector<std::pair<std::string_view, std::string_view>> Prefixed(std::string_view Prefix) const;

	private:
		std::map<std::string, std::string, std::less<>> Values;
	};
}
