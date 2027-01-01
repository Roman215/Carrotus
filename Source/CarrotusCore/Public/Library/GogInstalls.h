#pragma once

#include "Foundation/Types.h"

#include <filesystem>
#include <vector>

namespace Carrotus
{
	/**
	 * The folders GOG Galaxy or GOG's own installers put the games in on this computer, as they registered them with
	 * Windows; none on other systems, where GOG keeps no record.
	 */
	CARROTUSCORE_API std::vector<std::filesystem::path> GogInstallFolders();
}
