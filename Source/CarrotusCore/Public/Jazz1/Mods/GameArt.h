#pragma once

#include "Jazz1/Formats/Blocks.h"
#include "Jazz1/Formats/BonusStage.h"
#include "Jazz1/Formats/Font.h"
#include "Jazz1/Formats/Level.h"
#include "Jazz1/Formats/MenuPictures.h"
#include "Jazz1/Formats/MenuWords.h"
#include "Jazz1/Formats/PanelPictures.h"
#include "Jazz1/Formats/Planet.h"
#include "Jazz1/Formats/Program.h"
#include "Jazz1/Formats/Scene.h"
#include "Jazz1/Formats/Sprites.h"
#include "Mods/GamePicture.h"
#include "Mods/WordFile.h"

#include <string_view>
#include <vector>

namespace Carrotus
{
	class FGameFolder;
}

/** The first game's pictures as it is read by all who show them: with what stands in for them laid over. And the lists of what there is, by the files' names. */
namespace Carrotus::Jazz1
{
	using FPictureList = std::vector<Mods::FGamePicture>;
	using FPaletteList = std::vector<Mods::FGamePalette>;

	/** A world's number as files have it, "003". */
	CARROTUSCORE_API std::string WorldNumber(int32 World);

	/** The ending of the file a world's level has its blocks from. */
	CARROTUSCORE_API std::string BlocksOf(const FLevel& Level, int32 World);
	/** The blocks of a file BLOCKS.*, whose ending is given. */
	CARROTUSCORE_API TResult<FBlocks> LoadBlocks(const FGameFolder& Folder, std::string_view Ending);
	CARROTUSCORE_API TResult<FSpriteSet> LoadSprites(const FGameFolder& Folder, int32 World);
	CARROTUSCORE_API TResult<FPanelPictures> LoadPanelPictures(const FGameFolder& Folder);
	CARROTUSCORE_API TResult<FMenuPictures> LoadMenuPictures(const FGameFolder& Folder);
	/** A font by its file's name, with its ending. */
	CARROTUSCORE_API TResult<FFont> LoadFont(const FGameFolder& Folder, std::string_view File);
	/** The ground a bonus stage names. */
	CARROTUSCORE_API TResult<FBonusGround> LoadBonusGround(const FGameFolder& Folder, std::string_view Name);
	CARROTUSCORE_API TResult<FBonusSprites> LoadBonusSprites(const FGameFolder& Folder);
	/** A scene by its file's name. */
	CARROTUSCORE_API TResult<FScene> LoadScene(const FGameFolder& Folder, std::string_view File);

	/** Lays files of words over what the program says: in the menus, in play and in the bonus stages. */
	CARROTUSCORE_API void PutWordsOver(const FGameFolder& Folder, FMenuWords& Words);
	CARROTUSCORE_API void PutWordsOver(const FGameFolder& Folder, FProgramTables& Tables);

	/** The colours that what is common to all worlds is painted by, and to all bonus stages: of the first of them, as the game has them. */
	CARROTUSCORE_API FColourSet ColoursOfAllWorlds(const FGameFolder& Folder);
	CARROTUSCORE_API FColourSet ColoursOfBonusStages(const FGameFolder& Folder);

	/** What was read as pictures that go back into it: it has to outlive them. Own has the colours the game has for them. */
	CARROTUSCORE_API FPictureList PicturesOf(FBlocks& Blocks, std::string_view Ending, const FColourSet& Own);
	CARROTUSCORE_API FPictureList PicturesOfWorld(FSpriteSet& Set, int32 World, const FColourSet& Colours, const FColourSet& Own);
	/** Those of the sprites that every world shares, and the letters. */
	CARROTUSCORE_API FPictureList PicturesOfAll(FSpriteSet& Set, const FColourSet& Colours, const FColourSet& Own);
	CARROTUSCORE_API FPictureList PicturesOf(FPanelPictures& Panel, const FColourSet& Colours, const FColourSet& Own);
	CARROTUSCORE_API FPictureList PicturesOf(FMenuPictures& Menu, const FMenuPictures& Own);
	CARROTUSCORE_API FPictureList PicturesOf(FFont& Font, std::string_view File);
	CARROTUSCORE_API FPictureList PicturesOf(FPlanet& Planet, int32 World, const FColourSet& Own);
	CARROTUSCORE_API FPictureList PicturesOf(FBonusGround& Ground, std::string_view Name, const FColourSet& Own);
	/** In the colours of a ground they stand on. */
	CARROTUSCORE_API FPictureList PicturesOf(FBonusSprites& Sprites, const FColourSet& Colours);
	CARROTUSCORE_API FPictureList PicturesOf(FScene& Scene, std::string_view File, const FScene& Own);

	/** What a file of words has a line for. Where a word is a key or a file's name, or one the game knows again by, it is left out. */
	CARROTUSCORE_API std::vector<Mods::FNamedWord> WordsOf(FMenuWords& Words);
	CARROTUSCORE_API std::vector<Mods::FNamedWord> WordsOf(FProgramTables& Tables);

	/** The lines of a scene by page and place, as text. */
	struct FSceneWords
	{
		CARROTUSCORE_API explicit FSceneWords(const FScene& Scene);
		CARROTUSCORE_API std::vector<Mods::FNamedWord> Named();
		CARROTUSCORE_API void PutInto(FScene& Scene) const;

	private:
		struct FLine
		{
			std::size_t Page = 0;
			std::size_t Order = 0;
			std::string Text;
		};
		std::vector<FLine> Lines;
	};

	CARROTUSCORE_API FPaletteList PalettesOf(FBlocks& Blocks, std::string_view Ending);
	CARROTUSCORE_API FPaletteList PalettesOf(FMenuPictures& Menu);
	CARROTUSCORE_API FPaletteList PalettesOf(FPlanet& Planet, int32 World);
	CARROTUSCORE_API FPaletteList PalettesOf(FBonusGround& Ground, std::string_view Name);
	CARROTUSCORE_API FPaletteList PalettesOf(FScene& Scene, std::string_view File);
}
