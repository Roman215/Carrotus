#include "Jazz2/Mods/GameSounds.h"

#include "Jazz2/Mods/GameArt.h"
#include "Library/GameFolder.h"
#include "Mods/ModFiles.h"
#include "Mods/PictureNames.h"
#include "Mods/OtherSounds.h"
#include "SetTitles.h"

#include <format>

namespace Carrotus::Jazz2
{
	namespace
	{
		constexpr std::string_view SongEnding = ".j2b";
		constexpr std::string_view LanguageEnding = ".j2s";

		FSample InPlaceOf(const FSample& Own, Sound::FWave Wave)
		{
			FSample Sample;
			Sample.Rate = Wave.Rate;
			Sample.GameRate = Own.Rate;
			Sample.bLoops = Own.bLoops;
			const Sound::FWave::FLoop Loop = Wave.Loop.value_or(Sound::FWave::FLoop{0, static_cast<uint32>(Wave.Values.size())});
			Sample.LoopStart = Own.bLoops ? Loop.Start : 0;
			Sample.LoopEnd = Own.bLoops ? Loop.End : 0;
			Sample.Values = std::move(Wave.Values);
			return Sample;
		}
	}

	TResult<FModule> LoadSong(const FGameFolder& Folder, std::string_view Name, const FAmigaTuning& Tuning)
	{
		TResult<FModule> Song = MakeError("");
		const std::string InPlace = std::string(Mods::Folder::Music) + "/" + Mods::SmallName(Name);
		const bool bTaken = Folder.Mods() != nullptr && Folder.Mods()->TakeOne(InPlace, [&](const Mods::FModFiles::FFile& File, std::span<const uint8> Bytes) -> std::optional<FError> {
			if (File.Ending == Mods::WaveEnding)
			{
				TResult<std::shared_ptr<const Sound::IOtherSong>> Recorded = Mods::ReadRecordedSong(Bytes);
				if (!Recorded)
				{
					return Recorded.Error();
				}
				FModule Other;
				Other.Instead = std::move(Recorded.Value());
				Song = std::move(Other);
				return std::nullopt;
			}
			Song = ReadModule(Bytes, Tuning);
			return Song ? std::nullopt : std::optional(Song.Error());
		});
		if (bTaken)
		{
			return Song;
		}
		const bool bNamesItsKind = Name.find('.') != std::string_view::npos;
		const TResult<std::vector<uint8>> Bytes = Folder.Read(std::string(Name) + (bNamesItsKind ? "" : std::string(SongEnding)));
		return Bytes ? ReadModule(Bytes.Value(), Tuning) : TResult<FModule>(Bytes.Error());
	}

	TResult<FLanguageFile> LoadLanguage(const FGameFolder& Folder, std::string_view Language)
	{
		const TResult<std::vector<uint8>> Bytes = Folder.Read(std::string(Language).append(LanguageEnding));
		TResult<FLanguageFile> Words = Bytes ? ReadLanguageFile(Bytes.Value()) : TResult<FLanguageFile>(Bytes.Error());
		if (Words && Folder.Mods() != nullptr)
		{
			Mods::PutOver(*Folder.Mods(), Mods::SmallName(Language), WordsOf(Words.Value()));
		}
		return Words;
	}

	std::string NameOfSound(int32 Set, std::size_t Number) { return Mods::NumberedName(NameOfSet(Set), Number, TitleOfSound(Set, Number)); }

	void PutSoundsOver(const Mods::FModFiles& Mods, int32 Number, FAnimationSet& Set)
	{
		for (std::size_t Index = 0; Index < Set.Samples.size(); ++Index)
		{
			if (std::optional<Sound::FWave> Wave = Mods::SoundFor(Mods, NameOfSound(Number, Index)))
			{
				Set.Samples[Index] = InPlaceOf(Set.Samples[Index], std::move(*Wave));
			}
		}
	}

	std::vector<Mods::FNamedWord> WordsOf(FLanguageFile& Language)
	{
		std::vector<Mods::FNamedWord> Words;
		for (std::size_t Number = 0; Number < Language.Texts.size(); ++Number)
		{
			Words.push_back({std::format("text.{:03}", Number), &Language.Texts[Number]});
		}
		for (FLanguageFile::FLevelTexts& Level : Language.Levels)
		{
			for (auto& [Number, Text] : Level.Texts)
			{
				Words.push_back({std::format("level.{}.{:02}", Mods::SmallName(Level.Level), Number), &Text});
			}
		}
		return Words;
	}
}
