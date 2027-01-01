#pragma once

#include "Editor/Kit.h"
#include "Episodes/LevelBuild.h"
#include "Foundation/Result.h"
#include "Jazz1/Formats/Program.h"
#include "Library/GameFolder.h"

namespace Carrotus::Editor
{
	/** What the kits of the first game are made with. */
	struct FFirstStock
	{
		FGameFolder Folder;
		Jazz1::FProgramTables Tables;
	};

	/** The kit of a level, whose tiles and sprites are those of the level it takes after. */
	TResult<FKit> MakeKit(const FFirstStock& Stock, const Jazz1::FLevel& Level, Episodes::FFirstPlace Model);
}
