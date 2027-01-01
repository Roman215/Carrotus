#pragma once

#include "Foundation/Types.h"

#include <charconv>
#include <optional>
#include <string>
#include <string_view>

namespace Carrotus::Episodes
{
	/** A number that is all of a text, and no larger than it may be. */
	inline std::optional<uint32> NumberUpTo(std::string_view Text, uint32 Most, int32 Base = 10)
	{
		uint32 Number = 0;
		const auto Read = std::from_chars(Text.data(), Text.data() + Text.size(), Number, Base);
		return Read.ec == std::errc() && Read.ptr == Text.data() + Text.size() && Number <= Most ? std::optional(Number) : std::nullopt;
	}

	/** A place or a size, `12, 40` in a text. */
	struct FPair
	{
		int32 X = 0;
		int32 Y = 0;
	};

	inline std::string PairText(int32 X, int32 Y) { return std::to_string(X) + ", " + std::to_string(Y); }

	inline std::optional<FPair> PairIn(std::string_view Text)
	{
		constexpr uint32 Most = 0x7fff;
		const std::size_t Comma = Text.find(',');
		if (Comma == std::string_view::npos)
		{
			return std::nullopt;
		}
		const std::size_t Second = Text.find_first_not_of(" ,", Comma);
		const std::optional<uint32> X = NumberUpTo(Text.substr(0, Comma), Most);
		const std::optional<uint32> Y = Second == std::string_view::npos ? std::nullopt : NumberUpTo(Text.substr(Second), Most);
		return X && Y ? std::optional(FPair{static_cast<int32>(*X), static_cast<int32>(*Y)}) : std::nullopt;
	}
}
