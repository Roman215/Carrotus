#pragma once

#include "Jazz2/Picture/DrawContext.h"

namespace Carrotus::Jazz2
{
	/** What lies over a level: a menu, a question or a word. */
	class IPlayCover
	{
	public:
		virtual ~IPlayCover() = default;

		/** The level is darker behind it. */
		virtual bool BringsDusk() const = 0;
		/** Draws on the whole screen, over all of its views. */
		virtual void Draw(const FDrawContext& Screen) const = 0;
	};
}
