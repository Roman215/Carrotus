#pragma once

#include "Foundation/Colour.h"
#include "Foundation/Result.h"
#include "Foundation/Types.h"

#include <span>
#include <vector>

namespace Carrotus::Mods
{
	struct FPngColour
	{
		FColour Colour{};
		/** 0 clear, 255 solid. */
		uint8 Alpha = 255;

		bool operator==(const FPngColour&) const = default;
	};

	/** A picture read from a PNG. */
	struct FPng
	{
		int32 Width = 0;
		int32 Height = 0;
		std::vector<FPngColour> Pixels;
		/** Of one with a palette, the number of each pixel's colour there; empty for others. */
		std::vector<uint8> Numbers;
	};

	/** A picture of up to 256 colours, to be written as a PNG with a palette. */
	struct FNumberedPicture
	{
		int32 Width = 0;
		int32 Height = 0;
		std::vector<uint8> Pixels;
		std::vector<FPngColour> Colours;
	};

	CARROTUSCORE_API std::vector<uint8> WritePng(const FNumberedPicture& Picture);
	/** The same for one whose pixels hold their colours themselves; its Numbers are not looked at. */
	CARROTUSCORE_API std::vector<uint8> WritePng(const FPng& Picture);

	/** A PNG of any kind but an interlaced one; an error that says why it cannot be read. */
	CARROTUSCORE_API TResult<FPng> ReadPng(std::span<const uint8> File);
}
