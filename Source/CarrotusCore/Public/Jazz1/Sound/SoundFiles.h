#pragma once

#include "Jazz1/Formats/BonusStage.h"
#include "Jazz1/Formats/Level.h"
#include "Jazz1/Formats/Song.h"
#include "Jazz1/Play/Hero.h"
#include "Library/GameFolder.h"
#include "Sound/Wave.h"

#include <array>
#include <map>
#include <memory>
#include <span>
#include <string>
#include <string_view>

namespace Carrotus::Jazz1
{
	/** The effects a level or the menus have, by their numbers from 1 on. */
	struct FSoundSet
	{
		static constexpr std::size_t Count = SoundCount;

		/** A sound is without samples, and so not heard, where the game lacks one of its name. */
		std::array<FWave, Count> Waves{};
		/** What is heard in place of those for one of the players: a sound without samples there is as everybody's. */
		std::array<std::shared_ptr<const FSoundSet>, FParty::Most> OfPlayers{};

		const FWave& WaveFor(std::size_t Index, std::size_t Player) const
		{
			const FSoundSet* const Own = OfPlayers[Player].get();
			return Own != nullptr && !Own->Waves[Index].Samples.empty() ? Own->Waves[Index] : Waves[Index];
		}
	};

	/** Sounds that a character brings, by the names the game has for them, each with the rate that most of the game plays its own at. */
	struct FOwnSound
	{
		Sound::FWave Wave;
		uint32 UsualRate = 0;
	};
	using FOwnSounds = std::map<std::string, FOwnSound, std::less<>>;

	enum class EMenuSound : uint8
	{
		Move = 1,
		Choose = 2,
	};

	/** Reads a piece of music by the name a level or the game gives it, with or without .PSM. */
	CARROTUSCORE_API TResult<FSong> LoadSong(const FGameFolder& Folder, std::string_view Name);
	/**
	 * Reads a level's effects. The episode, from 0 on, is the one the game was begun in: those after the first look for a few sounds
	 * where they are not quite, and have them clipped at the start, unless bWhole.
	 */
	CARROTUSCORE_API TResult<FSoundSet> LoadSounds(const FGameFolder& Folder, const FLevel& Level, int32 Episode, bool bWhole = false);
	/** The same for a bonus stage's. */
	CARROTUSCORE_API TResult<FSoundSet> LoadSounds(const FGameFolder& Folder, const FBonusMap& Map, int32 Episode, bool bWhole = false);
	CARROTUSCORE_API TResult<FSoundSet> LoadMenuSounds(const FGameFolder& Folder);
	CARROTUSCORE_API FOwnSounds ReadOwnSounds(const FGameFolder& Folder, const Mods::FModFiles& Files);
	/** Those of them that a level or a bonus stage plays, by its names and rates for them. */
	CARROTUSCORE_API FSoundSet LoadSounds(const FGameFolder& Folder, const FOwnSounds& Own, std::span<const std::string> Names, std::span<const uint16> Rates, int32 Episode);
	/** All sounds by their names, each whole, at the rate most of the game plays it at. */
	CARROTUSCORE_API std::map<std::string, FWave> LoadAllSounds(const FGameFolder& Folder);
}
