#pragma once

#include "Foundation/Result.h"
#include "Jazz2/Play/PlayState.h"
#include "Jazz2/Play/PlayWorld.h"

#include <memory>
#include <span>
#include <string>
#include <vector>

namespace Carrotus::Jazz2
{
	/**
	 * A game as it was saved. It goes on right where it was; where a later version of the port keeps its levels in another
	 * way, it goes on at the beginning of the level with what the players had.
	 */
	struct FSavedLevel
	{
		struct FKeptPlayer
		{
			int32 Character = 0;
			/** As in FPlayer. */
			uint32 Colours = 0;
			int32 Score = 0;
			int32 Lives = 0;
			std::array<int32, WeaponCount> Ammo{};
			std::array<uint8, WeaponCount> PowerUp{};

			bool operator==(const FKeptPlayer&) const = default;
		};

		/** What the player called it, or the port where they gave it no name. */
		std::string Name;
		bool bNameIsMadeUp = false;
		/** What the level is called. */
		std::string Title;
		/** What was seen when it was saved, row by row, from 0 where it was brightest to 15; empty where nothing was. */
		static constexpr int32 PictureWidth = 160;
		static constexpr int32 PictureHeight = 100;
		std::vector<uint8> Picture;
		std::string Level;
		std::string Episode;
		EGameMode Mode = EGameMode::Single;
		int32 Difficulty = 1;
		int32 GemsToWin = 100;
		/** How often the word was typed that keeps a game off the high scores; after three times it is as if it had never been. */
		int32 Cheats = 0;
		std::vector<FKeptPlayer> Players;
		/** Who of them is a character of the player's own, by its folder's name; there can be fewer than players. */
		std::vector<std::string> Own;
		std::shared_ptr<const FPlayState> Play;
		/** From a side level the way leads back to this one, as it was left. */
		std::string LeftLevel;
		std::shared_ptr<const FPlayState> Left;
		/** The checksums of the levels that Play and Left are of: in a level that has been changed since they mean nothing. 0 where none is known. */
		uint32 LevelSum = 0;
		uint32 LeftSum = 0;

		bool HasPicture() const { return Picture.size() == static_cast<std::size_t>(PictureWidth) * static_cast<std::size_t>(PictureHeight); }
	};

	CARROTUSCORE_API FSavedLevel::FKeptPlayer KeepPlayer(const FPlayer& Player);
	CARROTUSCORE_API std::vector<uint8> WriteSavedLevel(const FSavedLevel& Saved);
	CARROTUSCORE_API TResult<FSavedLevel> ReadSavedLevel(std::span<const uint8> Bytes);
	/** A level's state alone, and what it was; nothing where a version of the port has written it that lays it out otherwise. */
	CARROTUSCORE_API std::vector<uint8> KeepPlay(const FPlayState& Play);
	CARROTUSCORE_API std::shared_ptr<const FPlayState> ReadKeptPlay(std::span<const uint8> Bytes);
	/** Stands for the way a level's state is laid out in memory, and so in a saved game. */
	CARROTUSCORE_API uint32 LayoutOfPlay();
}
