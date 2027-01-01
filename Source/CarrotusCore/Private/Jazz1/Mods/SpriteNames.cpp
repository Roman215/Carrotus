#include "SpriteNames.h"

#include "Mods/PictureNames.h"

#include <algorithm>
#include <array>
#include <span>
#include <string_view>

namespace Carrotus::Jazz1
{
	namespace
	{
		/** Pictures of one movement that follow each other. */
		struct FTitled
		{
			std::size_t First;
			std::size_t Last;
			std::string_view Title;
		};

		/** What the levels' lists of his moves have them for. */
		constexpr std::array OfJazz{FTitled{0, 0, "stands-right"}, FTitled{1, 7, "walks-right"}, FTitled{8, 9, "shoots-right"}, FTitled{10, 16, "walks-left"}, FTitled{17, 17, "stands-left"},
			FTitled{18, 19, "shoots-left"}, FTitled{20, 20, "crouches-right"}, FTitled{21, 21, "crouches-left"}, FTitled{45, 46, "is-hurt-right"}, FTitled{47, 47, "is-hurt-left"},
			FTitled{53, 53, "is-hurt-left"}, FTitled{62, 62, "looks-up"}, FTitled{68, 68, "on-board-right"}, FTitled{74, 77, "waits"}, FTitled{81, 83, "somersaults-right"},
			FTitled{85, 85, "somersaults-right"}, FTitled{86, 87, "somersaults-left"}, FTitled{89, 90, "somersaults-left"}, FTitled{91, 91, "looks-down"}, FTitled{92, 93, "balances-right"},
			FTitled{94, 97, "waits"}, FTitled{99, 100, "balances-left"}, FTitled{102, 102, "another-life"}, FTitled{128, 128, "swims-right"}, FTitled{139, 139, "swims-right"},
			FTitled{140, 144, "swims-left"}, FTitled{148, 148, "leaps-right"}, FTitled{149, 149, "falls-right"}, FTitled{150, 150, "falls-left"}, FTitled{151, 151, "leaps-left"},
			FTitled{152, 154, "swims-right"}, FTitled{155, 156, "looks-up"}, FTitled{157, 157, "stands-left"}, FTitled{158, 158, "stands-right"}, FTitled{159, 168, "dies"},
			FTitled{169, 172, "runs-right"}, FTitled{173, 176, "runs-left"}, FTitled{177, 177, "is-hurt-right"}, FTitled{178, 178, "is-hurt-left"}, FTitled{179, 179, "thrown-up-right"},
			FTitled{180, 180, "thrown-up-left"}, FTitled{181, 181, "pushes-right"}, FTitled{182, 182, "pushes-left"}, FTitled{183, 184, "skids-left"}, FTitled{185, 186, "skids-right"},
			FTitled{192, 192, "on-board-left"}, FTitled{219, 221, "on-board-right"}, FTitled{222, 224, "on-board-left"}, FTitled{226, 227, "board-right"}, FTitled{228, 229, "board-left"}};

		constexpr std::array InStages{FTitled{0, 9, "runs"}, FTitled{10, 13, "leaps"}, FTitled{15, 18, "brakes"}, FTitled{19, 19, "stands"}, FTitled{21, 26, "turns"}, FTitled{28, 28, "turns"},
			FTitled{29, 33, "waits"}, FTitled{34, 37, "rolls"}, FTitled{38, 44, "falls"}, FTitled{45, 45, "lies"}};

		std::string_view TitleOf(std::span<const FTitled> All, std::size_t Number)
		{
			const auto Found = std::ranges::find_if(All, [Number](const FTitled& Each) { return Number >= Each.First && Number <= Each.Last; });
			return Found != All.end() ? Found->Title : std::string_view();
		}
	}

	std::string NameOfShared(std::size_t Number) { return Mods::NumberedName("sprites/shared", Number, TitleOf(OfJazz, Number)); }

	bool ShowsJazz(std::size_t Shared) { return !TitleOf(OfJazz, Shared).empty(); }

	std::string NameOfStagePicture(std::size_t Number) { return Mods::NumberedName("bonus/sprites", Number, TitleOf(InStages, Number)); }
}
