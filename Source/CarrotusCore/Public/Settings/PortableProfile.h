#pragma once

#include "Foundation/Result.h"
#include "Settings/PlayerProfile.h"

namespace Carrotus
{
	/**
	 * Copies the user's settings and saves into a portable profile, once: a mark left there tells later starts that it is done.
	 * The user's stay as they are, and so does any file the portable profile has already. True when they were copied now. After
	 * an error, or when it was cut short, no copy counts as the profile's own: the next start takes the files as they are by then.
	 */
	CARROTUSCORE_API TResult<bool> CopyIntoPortable(const FPlayerProfile& User, const FPlayerProfile& Portable);
}
