#pragma once

#include "Foundation/Types.h"

#include <span>
#include <vector>

namespace Carrotus
{
	/** The bytes packed into a zlib stream (RFC 1950 and 1951): fast rather than as small as could be. */
	CARROTUSCORE_API std::vector<uint8> Deflate(std::span<const uint8> Bytes);
}
