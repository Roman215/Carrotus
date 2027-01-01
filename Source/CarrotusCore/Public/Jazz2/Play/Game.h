#pragma once

#include "Jazz2/Play/PlayOutput.h"
#include "Jazz2/Play/PlayState.h"
#include "Jazz2/Play/PlayWorld.h"

#include <span>

namespace Carrotus::Jazz2
{
	/** What a level is made of and how it is to be played. */
	struct FPlaySetup
	{
		FLevelFile Level;
		FTileset Tileset;
		FProgramTables Tables;
		std::shared_ptr<const FFirstJazz> FirstJazz;
		/** For each player who wears one. */
		std::array<std::shared_ptr<const FLook>, MostPlayers> Looks;
		EGameMode Mode = EGameMode::Single;
		int32 Difficulty = 1;
		bool bSideLevel = false;
		int32 GemsToWin = 100;
		int32 PlayerCount = 1;
		int32 ViewWidth = 640;
		int32 ViewHeight = 480;
		int32 ScreenWidth = 640;
		int32 ScreenHeight = 480;
	};

	/** Loads what the level's things need of the library and leaves out things meant for other difficulties. */
	CARROTUSCORE_API TResult<FPlayWorld> MakePlayWorld(FPlaySetup Setup, const FAnimationLibrary& Library);

	/** A player as they come into a level. */
	struct FEntrant
	{
		int32 Character = Character::Jazz;
		/** As in FPlayer; 0 for those the character is painted in. */
		uint32 Colours = 0;
		/** What they bring from the level before; nothing at the start of a game. */
		const FPlayer* Before = nullptr;
	};
	/** Puts this game's Jazz in the place of the first one's where the player no longer has that game, for whoever has been kept from before. */
	CARROTUSCORE_API void SettlePlayers(const FPlayWorld& World, FPlayState& State);
	CARROTUSCORE_API void BeginLevel(const FPlayWorld& World, FPlayState& State, std::span<const FEntrant> Entrants);
	/** Goes back from a side level into the one that was left for it, as it was left, with what the players have by now. */
	CARROTUSCORE_API void ReturnToLevel(const FPlayWorld& World, FPlayState& State, const FPlayState& Left);
	/** Players who do not fight each other are cheered on when a level begins. Any number says how. */
	CARROTUSCORE_API void CheerPlayers(const FPlayWorld& World, FPlayState& State, uint32 Dice);

	/**
	 * Shows so much of the level to each player from the next step on. In a view wider than the original's either all that is in
	 * sight is alive, or only as much of the level as there would be. Some rows more may be seen below it.
	 */
	CARROTUSCORE_API void FitViews(FPlayWorld& World, FPlayState& State, int32 ScreenWidth, int32 ScreenHeight, bool bAllAwake, int32 Below = 0);

	/** The words of FProgramTables::Cheats by what they do. */
	enum class ECheat : int8
	{
		None = -1,
		Everything,
		EverythingSafely,
		NextShield,
		Counted = 4,
		Nothing,
		Die,
		EndGame,
		Safe,
		Fly,
		PassWalls,
		FullLight,
		AllWeapons,
		Riches,
		FireFaster,
		NextLevel,
		NextCharacter,
		SugarRush,
		Bird,
		LeaveProgram,
		DieToo,
		NextLevelToo,
		Unused,
		Gems = 23,
		Colours,
	};

	/** What the first player asks for besides playing. */
	struct FPlayRequest
	{
		/** 1 to 9 for a weapon that has something to fire. */
		int8 Weapon = 0;
		ECheat Cheat = ECheat::None;
	};

	/** Does what is asked for at once; a pause does not keep it waiting. */
	CARROTUSCORE_API void TakeRequest(const FPlayWorld& World, FPlayState& State, FPlayOutput& Out, FPlayRequest Request);

	/** Goes by, a step at a time, while the level stands still behind something: what players are told goes on. */
	CARROTUSCORE_API void WaitBehind(const FPlayWorld& World, FPlayState& State);
	/** The level is seen again after so many steps in which it was not; what players were told has gone on. */
	CARROTUSCORE_API void ComeBack(FPlayState& State, int32 Steps);

	/** Whether a held key goes on firing what a player has in hand. No for TNT, even where it would. */
	CARROTUSCORE_API bool FiresWhileHeld(const FPlayWorld& World, const FPlayer& P);

	/** A 70th of a second. Every player's input is one of Inputs; those who do not play have none. */
	CARROTUSCORE_API void StepGame(const FPlayWorld& World, FPlayState& State, FPlayOutput& Out, std::span<const FPlayerInput> Inputs, FPlayRequest Request = {});
}
