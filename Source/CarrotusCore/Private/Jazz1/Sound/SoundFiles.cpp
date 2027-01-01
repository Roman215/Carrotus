#include "Jazz1/Sound/SoundFiles.h"

#include "Jazz1/Play/Play.h"
#include "Jazz2/Sound/ModuleSong.h"
#include "Mods/ModFiles.h"
#include "Mods/OtherSounds.h"
#include "Mods/PictureNames.h"

#include <algorithm>
#include <cctype>
#include <format>
#include <set>
#include <span>
#include <string>
#include <vector>

namespace Carrotus::Jazz1
{
	namespace
	{
		std::string Upper(std::string_view Name)
		{
			std::string Result(Name);
			std::transform(Result.begin(), Result.end(), Result.begin(),
				[](char Letter) { return static_cast<char>(std::toupper(static_cast<unsigned char>(Letter))); });
			return Result;
		}

		/** The menus', which no level has a list of. */
		constexpr std::string_view MoveSound = "JUMPA11";
		constexpr uint32 MoveRate = 13000;
		constexpr std::string_view ChooseSound = "ORB10S";
		constexpr uint32 ChooseRate = 10000;
		constexpr uint8 EffectVolume = 0x40;
		constexpr int32 MostEpisodes = 10;

		/** The sounds one episode knows by name. Most of their samples lie in the first one's file. */
		struct FSoundFiles
		{
			std::vector<uint8> First;
			std::vector<uint8> Own;
			std::vector<FStoredSound> List;
		};

		/** The later lists have the places an older first file had for some of its sounds; its own list has the true ones. */
		void FindTruePlaces(FSoundFiles& Files)
		{
			const TResult<std::vector<FStoredSound>> True = ReadSoundList(Files.First);
			for (FStoredSound& Sound : Files.List)
			{
				if (!True || !Sound.bInFirstFile)
				{
					continue;
				}
				if (const auto Found = std::ranges::find(True.Value(), Sound.Name, &FStoredSound::Name); Found != True.Value().end())
				{
					Sound.Start = Found->Start;
					Sound.Size = Found->Size;
				}
			}
		}

		TResult<FSoundFiles> ReadSoundFiles(const FGameFolder& Folder, int32 Episode)
		{
			constexpr std::string_view FirstName = "SOUNDS.000";
			const std::string OwnName = std::format("SOUNDS.{:03}", Episode);
			TResult<std::vector<uint8>> First = Folder.Read(FirstName);
			if (!First)
			{
				return First.Error();
			}
			TResult<std::vector<uint8>> Own = Folder.Read(Folder.Has(OwnName) ? std::string_view(OwnName) : FirstName);
			if (!Own)
			{
				return Own.Error();
			}
			TResult<std::vector<FStoredSound>> List = ReadSoundList(Own.Value());
			if (!List)
			{
				return List.Error();
			}
			return FSoundFiles{std::move(First.Value()), std::move(Own.Value()), std::move(List.Value())};
		}

		/** The first sound whose name begins with the one wanted; none where there is none. */
		const FStoredSound* Find(const FSoundFiles& Files, std::string_view Wanted)
		{
			const auto Found = std::ranges::find_if(Files.List, [&](const FStoredSound& Sound) { return Sound.Name.starts_with(Wanted); });
			return Wanted.empty() || Found == Files.List.end() ? nullptr : &*Found;
		}

		std::vector<int8> SamplesOf(const FSoundFiles& Files, const FStoredSound& Sound)
		{
			const std::span<const uint8> Bytes = Sound.bInFirstFile ? Files.First : Files.Own;
			if (Sound.Start > Bytes.size() || Sound.Size > Bytes.size() - Sound.Start)
			{
				return {};
			}
			std::vector<int8> Samples(Sound.Size);
			std::ranges::transform(Bytes.subspan(Sound.Start, Sound.Size), Samples.begin(), [](uint8 Byte) { return static_cast<int8>(Byte); });
			return Samples;
		}

		/** How often the levels play each sound how fast. */
		using FRates = std::map<std::string, std::map<uint32, int32>, std::less<>>;

		FRates CountRates(const FGameFolder& Folder)
		{
			FRates Rates;
			const auto Count = [&Rates](std::span<const std::string> Names, std::span<const uint16> Each) {
				for (std::size_t Index = 0; Index < Names.size(); ++Index)
				{
					++Rates[Names[Index]][Each[Index]];
				}
			};
			++Rates[std::string(MoveSound)][MoveRate];
			++Rates[std::string(ChooseSound)][ChooseRate];
			constexpr int32 MostWorlds = 100;
			constexpr int32 LevelsOfWorld = 10;
			for (int32 Place = 0; Place < MostWorlds * LevelsOfWorld; ++Place)
			{
				const int32 World = Place / LevelsOfWorld;
				const int32 Number = Place % LevelsOfWorld;
				const std::string Name = LevelFile(World, Number);
				const TResult<std::vector<uint8>> File = Folder.Has(Name) ? Folder.Read(Name) : TResult<std::vector<uint8>>(FError{});
				if (const TResult<FLevel> Level = File ? ReadLevel(File.Value(), Number, World) : TResult<FLevel>(FError{}))
				{
					Count(Level->SoundNames, Level->SoundRates);
				}
			}
			for (const std::string& Name : Folder.Names())
			{
				const TResult<std::vector<uint8>> File = Name.starts_with("bonusmap.") ? Folder.Read(Name) : TResult<std::vector<uint8>>(FError{});
				if (const TResult<FBonusMap> Map = File ? ReadBonusMap(File.Value()) : TResult<FBonusMap>(FError{}))
				{
					Count(Map->SoundNames, Map->SoundRates);
				}
			}
			return Rates;
		}

		/** As fast as most levels play a sound: a level may call it by the beginning of its name. */
		uint32 UsualRate(const FRates& Rates, std::string_view Name)
		{
			constexpr uint32 Unplayed = 11025;
			std::map<uint32, int32> Played;
			for (const auto& [Called, Each] : Rates)
			{
				for (const auto& [Rate, Count] : Each)
				{
					Played[Rate] += !Called.empty() && Name.starts_with(Called) ? Count : 0;
				}
			}
			const auto Most = std::ranges::max_element(Played, {}, [](const auto& Each) { return Each.second; });
			return Most != Played.end() && Most->second > 0 ? Most->first : Unplayed;
		}

		/** Puts a file's sound in the place of the game's, which has a rate here and a usual one: where it is played higher than elsewhere, so is the file's. */
		void Replace(FWave& Wave, Sound::FWave File, uint32 Usual)
		{
			Wave.Rate = static_cast<uint32>(uint64{File.Rate} * Wave.Rate / Usual);
			Wave.Samples.resize(File.Values.size());
			std::ranges::transform(File.Values, Wave.Samples.begin(), [](int16 Value) { return static_cast<int8>(Value >> 8); });
			Wave.Fine = std::move(File.Values);
		}

		/** Rates are read once somebody asks for them. */
		FWave MakeEffect(const FSoundFiles& Files, const FGameFolder& Folder, std::string_view Name, uint32 Rate, std::optional<FRates>& Rates)
		{
			FWave Wave;
			Wave.Rate = Rate;
			Wave.Volume = EffectVolume;
			const FStoredSound* const Found = Find(Files, Name);
			if (Found == nullptr)
			{
				return Wave;
			}
			if (std::optional<Sound::FWave> File = Folder.Mods() != nullptr ? Mods::SoundFor(*Folder.Mods(), Mods::SoundFileName(Found->Name)) : std::nullopt)
			{
				if (!Rates)
				{
					Rates = CountRates(Folder);
				}
				Replace(Wave, std::move(*File), UsualRate(*Rates, Found->Name));
			}
			else
			{
				Wave.Samples = SamplesOf(Files, *Found);
			}
			return Wave;
		}

		TResult<FSoundSet> LoadNamed(const FGameFolder& Folder, std::span<const std::string> Names, std::span<const uint16> Rates, int32 Episode, bool bWhole)
		{
			TResult<FSoundFiles> Files = ReadSoundFiles(Folder, Episode);
			if (!Files)
			{
				return Files.Error();
			}
			if (bWhole)
			{
				FindTruePlaces(Files.Value());
			}
			FSoundSet Set;
			std::optional<FRates> OfAll;
			for (std::size_t Index = 0; Index < Names.size(); ++Index)
			{
				Set.Waves[Index] = MakeEffect(Files.Value(), Folder, Names[Index], Rates[Index], OfAll);
			}
			return Set;
		}

		/** Another song for one of the game's: of its own kind, a recording, or a module of any kind the second game knows. */
		bool ReplaceSong(const Mods::FModFiles& InPlace, std::string_view File, const FSongTables& Tables, TResult<FSong>& Song)
		{
			constexpr std::string_view OwnEnding = ".psm";
			const std::string Name = std::string(Mods::Folder::Music) + "/" + Mods::SmallName(File);
			return InPlace.TakeOne(Name, [&](const Mods::FModFiles::FFile& Found, std::span<const uint8> Bytes) -> std::optional<FError> {
				if (Found.Ending == OwnEnding)
				{
					Song = ReadSong(Bytes, Tables);
					return Song ? std::nullopt : std::optional(Song.Error());
				}
				FSong Other;
				if (Found.Ending == Mods::WaveEnding)
				{
					TResult<std::shared_ptr<const Sound::IOtherSong>> Recorded = Mods::ReadRecordedSong(Bytes);
					if (!Recorded)
					{
						return Recorded.Error();
					}
					Other.Instead = std::move(Recorded.Value());
				}
				else
				{
					TResult<Jazz2::FModule> Module = Jazz2::ReadModule(Bytes, Jazz2::UsualAmigaTuning());
					if (!Module)
					{
						return Module.Error();
					}
					Other.Instead = Jazz2::SongOf(std::move(Module.Value()));
				}
				Song = std::move(Other);
				return std::nullopt;
			});
		}
	}

	std::map<std::string, FWave> LoadAllSounds(const FGameFolder& Folder)
	{
		const FRates Rates = CountRates(Folder);
		std::map<std::string, FWave> All;
		for (int32 Episode = 0; Episode < MostEpisodes; ++Episode)
		{
			TResult<FSoundFiles> Files = ReadSoundFiles(Folder, Episode);
			if (!Files)
			{
				continue;
			}
			FindTruePlaces(Files.Value());
			for (const FStoredSound& Sound : Files->List)
			{
				FWave& Wave = All[Sound.Name];
				if (Wave.Samples.empty())
				{
					Wave.Samples = SamplesOf(Files.Value(), Sound);
				}
			}
		}
		for (auto& [Name, Wave] : All)
		{
			Wave.Rate = UsualRate(Rates, Name);
		}
		return All;
	}

	TResult<FSong> LoadSong(const FGameFolder& Folder, std::string_view Name)
	{
		constexpr std::string_view MenuSong = "MENUSNG.PSM";
		constexpr int32 MenuVoices = 12;

		const std::string File = Upper(Name) + (Name.find('.') == std::string_view::npos ? ".PSM" : "");
		const TResult<std::vector<uint8>> Player = Folder.Read("MDRV000D.MUS");
		if (!Player)
		{
			return Player.Error();
		}
		const TResult<FSongTables> Tables = ReadSongTables(Player.Value());
		if (!Tables)
		{
			return Tables.Error();
		}
		TResult<FSong> Song = MakeError("");
		if (Folder.Mods() == nullptr || !ReplaceSong(*Folder.Mods(), File, Tables.Value(), Song))
		{
			const TResult<std::vector<uint8>> Bytes = Folder.Read(File);
			Song = Bytes ? ReadSong(Bytes.Value(), Tables.Value()) : TResult<FSong>(Bytes.Error());
		}
		if (Song && File == MenuSong)
		{
			Song.Value().Voices = MenuVoices;
		}
		return Song;
	}

	TResult<FSoundSet> LoadSounds(const FGameFolder& Folder, const FLevel& Level, int32 Episode, bool bWhole)
	{
		return LoadNamed(Folder, Level.SoundNames, Level.SoundRates, Episode, bWhole);
	}

	TResult<FSoundSet> LoadSounds(const FGameFolder& Folder, const FBonusMap& Map, int32 Episode, bool bWhole)
	{
		return LoadNamed(Folder, Map.SoundNames, Map.SoundRates, Episode, bWhole);
	}

	FOwnSounds ReadOwnSounds(const FGameFolder& Folder, const Mods::FModFiles& Files)
	{
		FOwnSounds Own;
		if (!Files.HasUnder(Mods::Folder::Sounds))
		{
			return Own;
		}
		const FRates Rates = CountRates(Folder);
		std::set<std::string> Seen;
		for (int32 Episode = 0; Episode < MostEpisodes; ++Episode)
		{
			const TResult<FSoundFiles> Its = ReadSoundFiles(Folder, Episode);
			for (const FStoredSound& Sound : Its ? Its->List : std::vector<FStoredSound>())
			{
				if (!Seen.insert(Sound.Name).second)
				{
					continue;
				}
				if (std::optional<Sound::FWave> Wave = Mods::SoundFor(Files, Mods::SoundFileName(Sound.Name)))
				{
					Own[Sound.Name] = {std::move(*Wave), UsualRate(Rates, Sound.Name)};
				}
			}
		}
		return Own;
	}

	FSoundSet LoadSounds(const FGameFolder& Folder, const FOwnSounds& Own, std::span<const std::string> Names, std::span<const uint16> Rates, int32 Episode)
	{
		FSoundSet Set;
		const TResult<FSoundFiles> Files = Own.empty() ? TResult<FSoundFiles>(FError{}) : ReadSoundFiles(Folder, Episode);
		for (std::size_t Index = 0; Files && Index < Names.size(); ++Index)
		{
			const FStoredSound* const Called = Find(Files.Value(), Names[Index]);
			const auto Found = Called != nullptr ? Own.find(Called->Name) : Own.end();
			if (Found != Own.end())
			{
				FWave& Wave = Set.Waves[Index];
				Wave.Rate = Rates[Index];
				Wave.Volume = EffectVolume;
				Replace(Wave, Found->second.Wave, Found->second.UsualRate);
			}
		}
		return Set;
	}

	TResult<FSoundSet> LoadMenuSounds(const FGameFolder& Folder)
	{
		const TResult<FSoundFiles> Files = ReadSoundFiles(Folder, 0);
		if (!Files)
		{
			return Files.Error();
		}
		FSoundSet Set;
		std::optional<FRates> Rates;
		Set.Waves[static_cast<std::size_t>(EMenuSound::Move) - 1] = MakeEffect(Files.Value(), Folder, MoveSound, MoveRate, Rates);
		Set.Waves[static_cast<std::size_t>(EMenuSound::Choose) - 1] = MakeEffect(Files.Value(), Folder, ChooseSound, ChooseRate, Rates);
		return Set;
	}
}
