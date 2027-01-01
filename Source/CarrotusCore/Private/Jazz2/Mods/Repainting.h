#pragma once

#include "Jazz2/Mods/GameArt.h"
#include "Mods/OwnColours.h"

#include <memory>
#include <set>
#include <span>
#include <string>

namespace Carrotus::Jazz2
{
	/** A set that can be changed, which play goes on taking for what it was. */
	TResult<std::shared_ptr<FAnimationSet>> CopySet(const FAnimationLibrary& Library, int32 Number);

	/** Pictures that are seen in the same colours, on their way to being a character's. */
	class FRepainting
	{
	public:
		/** The files outlive it. */
		explicit FRepainting(const Mods::FModFiles& InFiles) : Files(InFiles) {}

		/** Of a set only some animations, unless there are none named. The set has to stay until all are painted. */
		void Add(FAnimationSet& Set, int32 Number, const FSetColours& Colours, std::span<const int32> Only = {});
		/** Paints what there are files for. Numbers below First are the game's own for all it shows. */
		Mods::FOwnColours Paint(std::size_t First);
		/** Whether an animation has been painted. */
		bool Has(int32 Set, int32 Animation) const;

	private:
		const Mods::FModFiles& Files;
		FPictureList All;
		std::set<std::string> Painted;
	};
}
