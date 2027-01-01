#pragma once

#include "Foundation/Types.h"

#include <optional>
#include <string>
#include <vector>

namespace Carrotus
{
	/** The lines of one of the port's own files among a player's saves; none where there is no file. */
	std::vector<std::string> ReadKeptLines(const std::optional<std::vector<uint8>>& Bytes);

	template <typename TLines>
	std::vector<uint8> WriteKeptLines(const TLines& Lines)
	{
		std::vector<uint8> Bytes;
		for (const std::string& Line : Lines)
		{
			Bytes.insert(Bytes.end(), Line.begin(), Line.end());
			Bytes.push_back('\n');
		}
		return Bytes;
	}
}
