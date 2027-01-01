#pragma once

#include "Foundation/Result.h"
#include "Mods/ModFiles.h"
#include "Sound/OtherSong.h"
#include "Sound/Wave.h"

#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>

namespace Carrotus::Mods
{
	/** A recording, as `sounds` and `music` have them. */
	inline constexpr std::string_view WaveEnding = ".wav";

	/** What stands in for a sound, by its name below `sounds` and with one side. */
	CARROTUSCORE_API std::optional<Sound::FWave> SoundFor(const FModFiles& Mods, std::string_view Name);

	/** A recorded song. */
	CARROTUSCORE_API TResult<std::shared_ptr<const Sound::IOtherSong>> ReadRecordedSong(std::span<const uint8> File);

	/** The name on files of a sound the game knows by letters: small ones, and `_` for what no file can be called. */
	CARROTUSCORE_API std::string SoundFileName(std::string_view Name);
	/** The path of a file with that name in a game's folder: "sounds/pickup.wav". */
	inline std::string SoundPath(std::string_view FileName) { return std::string(Folder::Sounds) + "/" + std::string(FileName) + std::string(WaveEnding); }
}
