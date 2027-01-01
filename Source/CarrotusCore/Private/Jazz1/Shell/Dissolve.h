#pragma once

#include "Jazz1/Picture/PlayPicture.h"

#include <vector>

namespace Carrotus::Jazz1
{
	/** A level's picture falls apart: one pixel after another turns black, all over it, in as many steps as its colours take to go. */
	class FDissolve
	{
	public:
		FDissolve();

		void Step();
		FPlayCover Cover() const;

	private:
		std::vector<uint8> Pixels;
		/** Goes through all numbers of 16 bits, each the place of a pixel. */
		uint16 Place = 0;
	};
}
