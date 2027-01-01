#pragma once

#include "Episodes/OwnLevel.h"
#include "Episodes/ThingSource.h"
#include "Foundation/Result.h"
#include "Jazz1/Formats/Level.h"
#include "Jazz2/Formats/LevelFile.h"
#include "Library/GameLibrary.h"

#include <functional>
#include <optional>
#include <set>
#include <string_view>

namespace Carrotus::Episodes
{
	/** A level of the first game by the numbers in its file's name. */
	struct FFirstPlace
	{
		int32 World = 0;
		int32 Level = 0;
	};

	/** `level0.012`; nothing for any other name. */
	CARROTUSCORE_API std::optional<FFirstPlace> FirstPlaceOf(std::string_view File);

	/** A level as it is played. Unread counts the cells of its text that made no sense, or have something that could not be brought. */
	struct FFirstBuild
	{
		Jazz1::FLevel Level;
		/** Whose blocks, sprites and sounds it has. */
		FFirstPlace Model;
		int32 Unread = 0;
	};
	struct FSecondBuild
	{
		Jazz2::FLevelFile Level;
		int32 Unread = 0;
	};

	/** What a level begins with, before the rest of its text is laid over it. Folder is that of the game its model is from. */
	CARROTUSCORE_API TResult<Jazz1::FLevel> BeginFirst(const FGameFolder& Folder, const FLevelHead& Head);
	/** Prepare can change the model before anything else is done to it. */
	using FPrepare = std::function<void(std::string_view File, Jazz2::FLevelFile& Model)>;
	CARROTUSCORE_API TResult<Jazz2::FLevelFile> BeginSecond(const FGameFolder& Folder, const FLevelHead& Head, const FPrepare& Prepare = {});

	/** Things from levels of another edition are left out where Others does not have it. */
	using FOtherEditions = std::function<std::optional<FInstalledEdition>(EEdition Edition)>;
	CARROTUSCORE_API TResult<FFirstBuild> BuildFirst(const FGameFolder& Folder, const FLevelText& Text, const FOtherEditions& Others = {});
	/** Those of its things from other levels that a level would really have, and not for want of room or of their levels go without. */
	CARROTUSCORE_API std::set<uint32> FindRoom(const FGameFolder& Folder, const FLevelHead& Head, const FThingSources& Sources, const FOtherEditions& Others = {});
	CARROTUSCORE_API TResult<FSecondBuild> BuildSecond(const FGameFolder& Folder, const FLevelText& Text, const FPrepare& Prepare = {}, const FOtherEditions& Others = {});
}
