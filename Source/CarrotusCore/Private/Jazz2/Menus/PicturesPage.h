#pragma once

#include "MenuPages.h"
#include "Presentation/ColouredPicture.h"

#include <string>
#include <vector>

namespace Carrotus::Jazz2
{
	struct FPictureLine
	{
		std::string Name;
		/** What it belongs to, which stands above while it is chosen; those that belong together lie side by side. */
		std::string Of;
		/** Shown beside the lines; it may have none. */
		const FColouredPicture* Picture = nullptr;
		/** The episode before it has to be finished first. */
		bool bIsLocked = false;
	};

	/** Asks for one of them, of which there has to be one, by its place; First is chosen at first. */
	TScript<std::optional<std::size_t>> ChoosePicture(FMenus& Menus, std::string Header, std::vector<FPictureLine> Lines, std::size_t First = 0);
}
