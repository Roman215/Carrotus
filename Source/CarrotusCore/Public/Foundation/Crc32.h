#pragma once

#include "Foundation/Types.h"

#include <span>

namespace Carrotus
{
	/** The checksum zlib and PNG use, of all that stood before and these bytes. */
	CARROTUSCORE_API uint32 Crc32(std::span<const uint8> Bytes, uint32 Before = 0);
}
