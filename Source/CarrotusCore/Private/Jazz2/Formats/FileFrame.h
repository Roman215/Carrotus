#pragma once

#include "Foundation/Result.h"
#include "Foundation/Types.h"

#include <array>
#include <span>
#include <string>
#include <vector>

namespace Carrotus::Jazz2
{
	/** What levels and tilesets share: a notice, a mark, a name and a version, then four packed parts under one checksum. */
	struct FFileFrame
	{
		std::string Name;
		uint16 Version = 0;
		uint32 Checksum = 0;
		std::array<std::vector<uint8>, 4> Parts;
	};

	/** Mark is the four letters that follow the notice. */
	TResult<FFileFrame> ReadFileFrame(std::span<const uint8> Bytes, std::string_view Mark);
}
