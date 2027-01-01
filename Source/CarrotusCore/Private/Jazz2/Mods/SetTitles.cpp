#include "SetTitles.h"

#include "Jazz2/Play/PlayWorld.h"

#include <algorithm>
#include <array>
#include <span>

namespace Carrotus::Jazz2
{
	namespace
	{
		/** What the poses of all three rabbits show, by their numbers. */
		constexpr std::array<std::string_view, 0x4e> Poses{"flies-board", "tilts-board", "lands-from-stomp", "lies", "dies", "crouches", "crouched-after-shot", "crouched-shoots",
			"gets-up", "climbs-along", "bows", "falls", "stomps", "lands", "shoots", "shoots-up",
			"after-shot-up", "was-a-frog", "hangs-after-shot-up", "hangs-with-weapon", "hangs-shoots-up", "hangs", "hangs-and-waits", "hangs-after-shot",
			"hangs-shoots", "flies-by-ears", "flies-after-shot", "flies-and-shoots", "round-level-pole", "is-hurt", "waits", "waits-1",
			"waits-2", "waits-3", "waits-4", "in-air-after-shot", "in-air-shoots", "in-air", "turns-in-air", "rises",
			"balances", "carries", "throws-up", "picks-up", "looks-up", "walks-dizzy", "pushes", "after-shot",
			"begins-dash", "winds-up", "dashes", "falls-ahead", "jumps-ahead", "whirls", "walks", "runs",
			"runs-fast", "skids", "begins-skid", "ends-skid", "tumbles", "stands", "special-move", "ends-special-move",
			"begins-special-move", "stands-dizzy", "swims-down", "swims", "turns-down", "turns-up", "swims-up", "swings",
			"warps-away", "warps-in-in-air", "falls-from-warp", "warps-away-in-air", "warps-in", "round-pole"};

		constexpr std::array<std::string_view, 4> OfSpaz{"meets-saucer", "comes-back", "saucer", "saucer-falls"};
		constexpr std::array<std::string_view, 6> Faces{"", "face-of-chuck", "face-of-frog", "face-of-jazz", "face-of-lori", "face-of-spaz"};
		constexpr std::array<std::string_view, 14> InMenus{"", "", "difficulties-of-jazz", "difficulties-of-lori", "difficulties-of-spaz", "", "", "", "name-of-jazz", "name-of-lori", "name-of-spaz",
			"jazz-turns", "lori-turns", "spaz-turns"};

		constexpr std::array<std::string_view, 12> SaidByJazz{"balances", "is-hurt", "is-hurt", "is-hurt", "is-hurt", "waits", "is-hurt", "is-hurt", "is-hurt", "is-hurt", "carrot-when-healthy", "waits"};
		constexpr std::array<std::string_view, 19> SaidByLori{"dies", "is-hurt", "is-hurt", "is-hurt", "is-hurt", "is-hurt", "is-hurt", "is-hurt", "is-hurt", "", "", "", "", "jumps", "jumps", "jumps",
			"jumps", "", "shouts"};
		constexpr std::array<std::string_view, 19> SaidBySpaz{"is-hurt", "is-hurt", "comes-back", "dies", "saucer", "comes-back", "", "", "eats", "", "shouts", "", "kicks", "kicks", "shouts",
			"behind-shield", "shouts", "stomps", "off-a-spring"};
		constexpr std::array<std::string_view, 1> LastWords{"end-of-level"};

		struct FTitles
		{
			int32 Set;
			std::span<const std::string_view> Titles;
		};

		constexpr std::array OfPictures{FTitles{AnimationSet::Jazz, Poses}, FTitles{AnimationSet::Spaz, Poses}, FTitles{AnimationSet::Lori, Poses}, FTitles{AnimationSet::SpazTwo, OfSpaz},
			FTitles{AnimationSet::Explosions, Faces}, FTitles{AnimationSet::MenuPictures, InMenus}};
		constexpr std::array OfSounds{FTitles{0x39, SaidByJazz}, FTitles{0x3f, SaidByLori}, FTitles{0x5c, SaidBySpaz}, FTitles{0x22, LastWords}, FTitles{0x23, LastWords}, FTitles{0x24, LastWords}};

		std::string_view Find(std::span<const FTitles> All, int32 Set, std::size_t Number)
		{
			const auto Found = std::ranges::find(All, Set, &FTitles::Set);
			return Found != All.end() && Number < Found->Titles.size() ? Found->Titles[Number] : std::string_view();
		}
	}

	std::string_view TitleOfPicture(int32 Set, std::size_t Animation) { return Find(OfPictures, Set, Animation); }

	std::string_view TitleOfSound(int32 Set, std::size_t Number) { return Find(OfSounds, Set, Number); }
}
