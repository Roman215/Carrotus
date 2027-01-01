#pragma once

#include "Jazz2/Picture/PlayPicture.h"
#include "Jazz2/Play/Game.h"
#include "Support/PlayerGames.h"

#include <array>
#include <functional>
#include <memory>
#include <string_view>
#include <vector>

namespace Carrotus::Tests
{
	/** The player's copy of an edition of the second game: its files, what its program knows, and all pictures and sounds. */
	struct FJazz2Game
	{
		FGameFolder Folder;
		Jazz2::FProgramTables Tables;
		Jazz2::FAnimationLibrary Animations;
	};

	/** The copy, which has to be there: CARROTUS_REQUIRE_EDITION asks first. */
	FJazz2Game OpenJazz2(EEdition Edition);

	/** A level of it by its file's name without the ending, as it is or as Change leaves it. */
	Jazz2::FPlayWorld LoadLevel(const FJazz2Game& Game, std::string_view Name, Jazz2::EGameMode Mode = Jazz2::EGameMode::Single, int32 Difficulty = 1,
		int32 PlayerCount = 1, const std::function<void(Jazz2::FLevelFile&)>& Change = {},
		const std::array<std::shared_ptr<const Jazz2::FLook>, Jazz2::MostPlayers>& Looks = {});

	/** What its levels are drawn with, in English. */
	Jazz2::FPlayArt ReadArt(const FJazz2Game& Game);

	/** Keys as somebody would hold them who runs on, jumps and shoots, and now and then does anything else: one entry a step. */
	std::vector<Jazz2::FPlayerInput> HeldKeys(uint32 Seed, std::size_t Steps);
}
