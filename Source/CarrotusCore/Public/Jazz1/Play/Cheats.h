#pragma once

#include "Jazz1/Play/Play.h"

#include <optional>
#include <string_view>

namespace Carrotus::Jazz1
{
	/** What the words do that a player can type in a pause, in the order the game's program has them. */
	enum class ECheat : uint8
	{
		Weapons,
		/** Full health, and nothing hurts for a while; or an end to that. */
		Safety,
		FastFeet,
		Board,
		/** The small shield, the great one, none. */
		Shield,
		/** Enemies take ten hits more and move without a rest. */
		ToughEnemies,
		/** Ends the program. */
		Leave,
		BonusStage,
		/** A life more, for this one. */
		LifeForLife,
		Bird,
		SkipLevel,
		/** To anywhere an event of a certain kind lies. */
		Warp,
		/** Numbers for the game's makers. */
		Figures,
		Points,
		Greetings,
		/** Jumps go higher from now on. */
		Jump,
	};

	/** The cheat a word stands for, in capital letters; nothing where it stands for none. */
	CARROTUSCORE_API std::optional<ECheat> FindCheat(const FProgramTables& Tables, std::string_view Word);

	/** Whether the player has a say in what they do: neither dying nor thrown about. Only then does the game look at most keys. */
	CARROTUSCORE_API bool IsPlayerSteered(const FPlayState& State);

	/** What a cheat does to the level, between two steps. Leave, Figures and Greetings do nothing here. */
	CARROTUSCORE_API void ApplyCheat(const FPlayWorld& World, FPlayState& State, ECheat Cheat, FPlayOutput& Output);
}
