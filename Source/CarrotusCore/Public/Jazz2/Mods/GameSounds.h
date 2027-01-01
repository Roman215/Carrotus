#pragma once

#include "Jazz2/Formats/AnimationLibrary.h"
#include "Jazz2/Formats/LanguageFile.h"
#include "Jazz2/Sound/Module.h"
#include "Mods/WordFile.h"

#include <string>
#include <string_view>
#include <vector>

namespace Carrotus
{
	class FGameFolder;
	namespace Mods
	{
		class FModFiles;
	}
}

/** What the second game lets hear and says, read with the files that stand in for it. */
namespace Carrotus::Jazz2
{
	/** A song by its file's name, which may lack the ending of the game's own kind. */
	CARROTUSCORE_API TResult<FModule> LoadSong(const FGameFolder& Folder, std::string_view Name, const FAmigaTuning& Tuning);
	/** A language by its file's name, without the ending. */
	CARROTUSCORE_API TResult<FLanguageFile> LoadLanguage(const FGameFolder& Folder, std::string_view Language);

	/** The name on files of a set's sound by its number there: "057-jazz-voice/001-is-hurt". */
	CARROTUSCORE_API std::string NameOfSound(int32 Set, std::size_t Number);
	/** Puts files' sounds in the place of a set's. They loop where the game's do, and nowhere else. */
	CARROTUSCORE_API void PutSoundsOver(const Mods::FModFiles& Mods, int32 Number, FAnimationSet& Set);

	/** All texts of a language by the names they have in a file: they have to outlive them. */
	CARROTUSCORE_API std::vector<Mods::FNamedWord> WordsOf(FLanguageFile& Language);
}
