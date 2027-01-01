#pragma once

#include "Jazz2/Sound/TrackerReaders.h"

namespace Carrotus::Jazz2
{
	/** The next instrument of an .xm with its samples; false for a damaged one. Heads is kept from one to the next. */
	bool ReadFastInstrument(FByteReader& Reader, FPatternRoom& Heads, FInstrument& Instrument);
	inline constexpr std::size_t FastHeadSize = 0xef;
}
