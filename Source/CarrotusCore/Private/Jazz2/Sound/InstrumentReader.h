#pragma once

#include "Jazz2/Formats/ByteReader.h"
#include "Jazz2/Sound/Module.h"

namespace Carrotus::Jazz2
{
	/** A named part of a music file, which may hold others. */
	struct FModulePart
	{
		std::string Name;
		std::span<const uint8> Bytes;
	};

	FModulePart NextModulePart(FByteReader& Reader);

	/** Whether each value is kept as what it is more than the one before. */
	enum class EDifferences : uint8
	{
		None,
		OfValues,
		/** Also of the two halves of a wide value, each of which follows the other. */
		OfBytes,
	};

	/** What a file says of a sample's values and its loop. */
	struct FSampleForm
	{
		uint32 Count = 0;
		uint32 LoopStart = 0;
		uint32 LoopEnd = 0;
		/** Values of two bytes. */
		bool bWide = false;
		/** The middle is not 0 but half of the greatest. */
		bool bUnsigned = false;
		EDifferences Differences = EDifferences::None;
		bool bLoops = false;
		bool bTurns = false;
	};

	/** Gives a sample the first of Bytes for its values, and its loop if that is one; false if there are too few. */
	bool FillSample(FModuleSample& Sample, const FSampleForm& Form, std::span<const uint8> Bytes);

	/** Puts an instrument with its samples where its number says; false for a damaged one. */
	bool ReadInstrument(std::span<const uint8> Bytes, std::vector<FInstrument>& Instruments);
}
