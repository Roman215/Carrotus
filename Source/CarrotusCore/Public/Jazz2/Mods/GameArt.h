#pragma once

#include "Foundation/Result.h"
#include "Jazz2/Formats/AnimationLibrary.h"
#include "Jazz2/Formats/DataLibrary.h"
#include "Jazz2/Formats/EpisodeFile.h"
#include "Jazz2/Formats/Tileset.h"
#include "Mods/GamePicture.h"

#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace Carrotus
{
	class FGameFolder;
}

/** What the second game shows, read with the files that stand in for it, and as pictures for such files. */
namespace Carrotus::Jazz2
{
	CARROTUSCORE_API TResult<FAnimationLibrary> LoadAnimations(const FGameFolder& Folder);
	CARROTUSCORE_API TResult<FDataLibrary> LoadData(const FGameFolder& Folder);
	CARROTUSCORE_API TResult<FTileset> LoadTileset(const FGameFolder& Folder, std::string_view File);
	CARROTUSCORE_API TResult<FEpisodeFile> LoadEpisodeFile(const FGameFolder& Folder, std::string_view File);

	/** The colours in which figures and things are painted: those that every tileset has at their numbers. */
	CARROTUSCORE_API TResult<FColourSet> ReadFigureColours(const FGameFolder& Folder);

	/** What a set of animations is called on files, with its number: "055-jazz". */
	CARROTUSCORE_API std::string NameOfSet(int32 Number);
	/** The same of one of its animations: "sprites/055-jazz/061-stands". */
	CARROTUSCORE_API std::string NameOfPicture(int32 Set, std::size_t Animation);

	/** The colours a set is shown in, now and in the game as it was, and the numbers that something painted anew may have. */
	struct FSetColours
	{
		FColourSet Now{};
		FColourSet Own{};
		Mods::FColourNumbers Steady;
	};

	/** What sets are shown in: the menus' have the menus' colours, all others the figures'. */
	class FSetsColours
	{
	public:
		CARROTUSCORE_API static TResult<FSetsColours> Read(const FGameFolder& Folder);
		CARROTUSCORE_API const FSetColours& Of(int32 Set) const;

	private:
		FSetColours Figures;
		FSetColours Menus;
		FSetColours Asking;
	};

	using FPictureList = std::vector<Mods::FGamePicture>;

	/** A sheet for each animation, its pictures side by side in cells that hold them all; only some, unless there are none named. They change Set, which has to outlive them. */
	CARROTUSCORE_API FPictureList PicturesOf(FAnimationSet& Set, int32 Number, const FSetColours& Colours, std::span<const int32> Only = {});
	CARROTUSCORE_API FPictureList PicturesOf(FTileset& Tileset, std::string_view File, const FColourSet& Own);
	CARROTUSCORE_API FPictureList PicturesOf(FEpisodeFile& Episode, std::string_view File, const FSetColours& Menus);
	CARROTUSCORE_API std::vector<Mods::FGamePalette> PalettesOf(FTileset& Tileset, std::string_view File);
}
