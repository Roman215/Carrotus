#pragma once

#include "Jazz2/Sound/Module.h"

namespace Carrotus::Jazz2
{
	// The samples of an .it, and the instruments that play them; both are false for a damaged one.

	/** A sample without values is silent, and no more is read of it for an instrument. */
	bool ReadImpulseSample(std::span<const uint8> Bytes, std::size_t Place, bool bForInstrument, FModuleSample& Sample);
	/** Samples are the places of all in the file. */
	bool ReadImpulseInstrument(std::span<const uint8> Bytes, std::size_t Place, std::span<const uint32> Samples, FInstrument& Instrument);
}
