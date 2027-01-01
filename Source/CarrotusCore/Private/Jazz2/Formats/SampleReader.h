#pragma once

#include "Jazz2/Formats/AnimationLibrary.h"

namespace Carrotus::Jazz2
{
	/** Fills all of Samples from a set's last part; false where it holds fewer, or damaged ones. */
	bool ReadSamples(std::span<const uint8> Bytes, std::vector<FSample>& Samples);
}
