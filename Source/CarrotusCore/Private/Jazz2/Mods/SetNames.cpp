#include "Jazz2/Mods/GameArt.h"

#include "Jazz2/Play/PlayWorld.h"
#include "Mods/PictureNames.h"
#include "SetTitles.h"

#include <algorithm>
#include <array>
#include <format>

namespace Carrotus::Jazz2
{
	namespace
	{
		struct FSetName
		{
			int32 Number;
			std::string_view Name;
		};

		namespace Sets = AnimationSet;
		constexpr std::array Names{FSetName{Sets::Ammo, "weapons"}, FSetName{Sets::Bat, "bat"}, FSetName{Sets::Bird, "bird"}, FSetName{Sets::BonusSign, "bonus-sign"},
			FSetName{Sets::BirdCompanion, "bird-companion"}, FSetName{Sets::Bridge, "bridge"}, FSetName{Sets::Bubba, "bubba"}, FSetName{Sets::Cheshire1, "cheshire"},
			FSetName{Sets::Cheshire2, "cheshire-hook"}, FSetName{Sets::Caterpillar, "caterpillar"}, FSetName{Sets::Chuck, "chuck"}, FSetName{Sets::Bubbles, "bubbles"},
			FSetName{Sets::Continue, "continue"}, FSetName{Sets::Demon, "demon"}, FSetName{Sets::Scenery, "scenery"}, FSetName{Sets::Devan, "devan"},
			FSetName{Sets::DevilDevan, "devil-devan"}, FSetName{Sets::DragonFly, "dragonfly"}, FSetName{Sets::Dragon, "dragon"}, FSetName{Sets::Eva, "eva"},
			FSetName{Sets::Explosions, "faces-and-bursts"}, FSetName{Sets::FatChick, "fat-chick"}, FSetName{Sets::Fencer, "fencer"}, FSetName{Sets::Fish, "fish"},
			FSetName{Sets::Flag, "flag"}, FSetName{Sets::Font, "letters"}, FSetName{Sets::Frog, "frog"}, FSetName{Sets::Hatter, "hatter"}, FSetName{Sets::Helmut, "helmut"},
			FSetName{Sets::Jazz, "jazz"}, FSetName{Sets::LabRat, "lab-rat"}, FSetName{Sets::Lori, "lori"}, FSetName{Sets::LoriTwo, "lori-more"},
			FSetName{Sets::MenuPictures, "menu"}, FSetName{Sets::MenuFont, "menu-letters"}, FSetName{Sets::Monkey, "monkey"}, FSetName{Sets::Moth, "moth"},
			FSetName{Sets::Pickups, "pickups"}, FSetName{Sets::Queen, "queen"}, FSetName{Sets::Rapier, "rapier"}, FSetName{Sets::Raven, "raven"},
			FSetName{Sets::Robot, "robot"}, FSetName{Sets::RollingRock, "rolling-rock"}, FSetName{Sets::RocketTurtle, "rocket-turtle"}, FSetName{Sets::Skeleton, "skeleton"},
			FSetName{Sets::Bolly, "bolly"}, FSetName{Sets::Sparks, "sparks"}, FSetName{Sets::Spaz, "spaz"}, FSetName{Sets::SpazTwo, "spaz-more"}, FSetName{Sets::Spring, "spring"},
			FSetName{Sets::Sucker, "sucker"}, FSetName{Sets::TufBoss, "tuf-boss"}, FSetName{Sets::Uterus, "uterus"}, FSetName{Sets::WarpForTen, "warp-10"},
			FSetName{Sets::WarpForHundred, "warp-100"}, FSetName{Sets::WarpForTwenty, "warp-20"}, FSetName{Sets::WarpForFifty, "warp-50"}, FSetName{Sets::Witch, "witch"},
			FSetName{Sets::XmasLizard, "christmas-lizard"},
			// Those that nothing asks for by name.
			FSetName{2, "bee"}, FSetName{3, "bee-swarm"}, FSetName{4, "push-crate"}, FSetName{5, "push-rock"}, FSetName{6, "falling-tree"}, FSetName{7, "bilsy"},
			FSetName{10, "platform-ball"}, FSetName{15, "bumblebee"}, FSetName{16, "butterfly"}, FSetName{17, "pole-carrotus"}, FSetName{28, "pole-diamondus"},
			FSetName{29, "dog"}, FSetName{30, "doors"}, FSetName{48, "platform-fruit"}, FSetName{50, "glove"}, FSetName{51, "platform-grass"}, FSetName{34, "jazz-last-words"}, FSetName{35, "lori-last-words"},
			FSetName{36, "spaz-last-words"}, FSetName{56, "jazz-in-bonus"}, FSetName{57, "jazz-voice"}, FSetName{58, "pole-jungle"}, FSetName{60, "lizard"}, FSetName{63, "lori-voice"}, FSetName{66, "menu-sounds"},
			FSetName{72, "pinball"}, FSetName{73, "platform-pink"}, FSetName{74, "broom"}, FSetName{84, "pole-psych"}, FSetName{87, "platform-sonic"},
			FSetName{91, "spaz-in-bonus"}, FSetName{92, "spaz-voice"}, FSetName{93, "spike-ball"}, FSetName{94, "spike-ball-3d"}, FSetName{95, "platform-spikes"},
			FSetName{97, "steam"}, FSetName{100, "tube-turtle"}, FSetName{102, "tuf-turtle"}, FSetName{103, "turtle"}, FSetName{104, "tweedle"}, FSetName{106, "vine"},
			FSetName{113, "christmas-bilsy"}, FSetName{115, "christmas-turtle"}, FSetName{116, "cat"}, FSetName{117, "ghost"}};
	}

	std::string NameOfSet(int32 Number)
	{
		const auto Found = std::ranges::find(Names, Number, &FSetName::Number);
		return std::format("{:03}", Number) + (Found != Names.end() ? "-" + std::string(Found->Name) : "");
	}

	std::string NameOfPicture(int32 Set, std::size_t Animation) { return Mods::NumberedName("sprites/" + NameOfSet(Set), Animation, TitleOfPicture(Set, Animation)); }
}
