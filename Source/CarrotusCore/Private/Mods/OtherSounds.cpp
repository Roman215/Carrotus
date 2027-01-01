#include "Mods/OtherSounds.h"

#include "Mods/ModFiles.h"

#include <algorithm>

namespace Carrotus::Mods
{
	std::optional<Sound::FWave> SoundFor(const FModFiles& Mods, std::string_view Name)
	{
		std::optional<Sound::FWave> Found;
		Mods.TakeOne(std::string(Folder::Sounds) + "/" + std::string(Name), [&Found](const FModFiles::FFile&, std::span<const uint8> Bytes) -> std::optional<FError> {
			TResult<Sound::FWave> Wave = Sound::ReadWave(Bytes);
			if (!Wave)
			{
				return Wave.Error();
			}
			Found = Sound::InOneSide(std::move(Wave.Value()));
			return std::nullopt;
		});
		return Found;
	}

	TResult<std::shared_ptr<const Sound::IOtherSong>> ReadRecordedSong(std::span<const uint8> File)
	{
		TResult<Sound::FWave> Wave = Sound::ReadWave(File);
		return Wave ? TResult<std::shared_ptr<const Sound::IOtherSong>>(Sound::SongOf(std::move(Wave.Value()))) : TResult<std::shared_ptr<const Sound::IOtherSong>>(Wave.Error());
	}

	std::string SoundFileName(std::string_view Name)
	{
		std::string File(Name);
		std::ranges::transform(File, File.begin(), [](char Letter) {
			const char Small = Letter >= 'A' && Letter <= 'Z' ? static_cast<char>(Letter - 'A' + 'a') : Letter;
			return (Small >= 'a' && Small <= 'z') || (Small >= '0' && Small <= '9') || Small == '-' ? Small : '_';
		});
		return File;
	}
}
