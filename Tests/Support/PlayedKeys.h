#pragma once

#include "Jazz1/Play/Cheats.h"
#include "Jazz1/Play/PlayState.h"
#include "Support/XorShift32.h"

#include <array>
#include <optional>
#include <vector>

namespace Carrotus::Tests
{
	/** Keys as somebody would hold them who runs on, jumps and shoots, and now and then does anything else: one entry a step. */
	inline std::vector<uint16> PlayedKeys(uint32 Seed, std::size_t Steps)
	{
		namespace K = Jazz1::PlayKey;
		constexpr std::array<uint16, 4> Ways{K::Right, K::Right, K::Left, 0};
		constexpr std::array<uint16, 2> Looks{K::Up, K::Down};
		constexpr std::array<std::size_t, 6> Lengths{3, 6, 12, 20, 35, 50};

		FXorShift32 Dice(Seed);
		std::vector<uint16> Keys;
		uint16 Way = K::Right;
		while (Keys.size() < Steps)
		{
			if (Dice.Below(100) < 15)
			{
				Way = Ways[Dice.Below(4)];
			}
			uint32 Held = Way;
			if (Dice.Below(100) < 45)
			{
				Held |= K::Jump;
			}
			if (Dice.Below(100) < 40)
			{
				Held |= K::Fire;
			}
			if (Dice.Below(100) < 8)
			{
				Held |= Looks[Dice.Below(2)];
			}
			if (Dice.Below(100) < 3)
			{
				Held |= static_cast<uint32>(K::NextWeapon) << Dice.Below(6);
			}
			Keys.insert(Keys.end(), Lengths[Dice.Below(6)], static_cast<uint16>(Held));
		}
		Keys.resize(Steps);
		return Keys;
	}

	/** Those that do something to the level; the last leaves it. */
	inline constexpr std::array<Jazz1::ECheat, 13> Cheats{Jazz1::ECheat::Weapons, Jazz1::ECheat::Safety, Jazz1::ECheat::FastFeet,
		Jazz1::ECheat::Board, Jazz1::ECheat::Shield, Jazz1::ECheat::ToughEnemies, Jazz1::ECheat::BonusStage, Jazz1::ECheat::LifeForLife,
		Jazz1::ECheat::Bird, Jazz1::ECheat::Warp, Jazz1::ECheat::Points, Jazz1::ECheat::Jump, Jazz1::ECheat::SkipLevel};
	/** Above a step's keys stands which of them is typed after it, from 1 on. */
	inline constexpr int32 CheatShift = 12;

	/** Keys for the same player, who types every cheat twice, one after another, and at last the one that leaves the level. */
	inline std::vector<uint16> CheatedKeys(uint32 Seed, std::size_t Steps)
	{
		constexpr std::size_t Wait = 35;
		constexpr std::size_t Staying = Cheats.size() - 1;
		std::vector<uint16> Keys = PlayedKeys(Seed, Steps);
		for (std::size_t Turn = 0; Turn <= 2 * Staying; ++Turn)
		{
			const std::size_t Cheat = Turn == 2 * Staying ? Staying : Turn % Staying;
			Keys[(Turn + 1) * Wait] |= static_cast<uint16>((Cheat + 1) << CheatShift);
		}
		return Keys;
	}

	/** Takes the cheat out of a step's keys. */
	inline std::optional<Jazz1::ECheat> TakeCheat(uint16& Keys)
	{
		const std::size_t Number = Keys >> CheatShift;
		Keys &= static_cast<uint16>((1u << CheatShift) - 1);
		return Number != 0 ? std::optional(Cheats[Number - 1]) : std::nullopt;
	}
}
