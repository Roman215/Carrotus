#pragma once

#include "CoreMinimal.h"

/** Whether the system offers a window to pick a folder in. */
bool CanPickFolder();

/** The folder the player picked in it; none if they cancelled. */
TOptional<FString> PickFolder(const FText& Title);
