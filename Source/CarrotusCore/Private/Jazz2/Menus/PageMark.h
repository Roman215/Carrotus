#pragma once

#include "Menus.h"

namespace Carrotus::Jazz2
{
	/** Puts the port's mark at the main page's upper right, with the version below it in letters of Key; so many rows of the corner are taken. Says where a lamp for it stands. */
	FMenuLamp PutPortMark(FMenus& Menus, FUpdateCheck& Updates, uint32 Key, int32 Taken);
}
