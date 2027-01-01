#pragma once

#include "Editor/Drawing.h"
#include "Editor/Kit.h"
#include "Foundation/Result.h"
#include "Jazz2/Picture/PlayPicture.h"
#include "Jazz2/Play/Game.h"

#include <memory>
#include <span>

namespace Carrotus::Jazz2
{
	struct FGameFiles;
}

namespace Carrotus::Editor
{
	/** An empty level of the second game in which things stand before a player, each by itself, to be looked at. */
	class FSecondStage
	{
	public:
		/** With a level's own tileset. Only what is among the things can be looked at. */
		static TResult<std::unique_ptr<FSecondStage>> Open(const Jazz2::FGameFiles& Stock, const Jazz2::FLevelFile& Level, const std::vector<FThingKind>& Things);

		/** Gives them their pictures. */
		void LookAt(std::span<FThingKind> Kinds) const;
		const Jazz2::FTileset& Tileset() const { return World.Tileset; }

	private:
		FSecondStage(Jazz2::FPlayWorld InWorld, Jazz2::FPlayArt InArt);

		Jazz2::FPlayWorld World;
		Jazz2::FPlayArt Art;
	};
}
