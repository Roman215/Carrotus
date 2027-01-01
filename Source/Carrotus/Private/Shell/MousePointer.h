#pragma once

class UGameInstance;

/** Shows the mouse's pointer, which clicks then belong to, or gives the mouse back to the game, which has no use for it. */
void ShowMousePointer(const UGameInstance& Game, bool bShows);
/** It is there and does what it does, but is not seen. */
void HideMousePointer(const UGameInstance& Game);
