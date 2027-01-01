#include "Support/PlayerGames.h"

namespace Carrotus::Tests
{
	const FGameLibrary& PlayerGames()
	{
		static const FGameLibrary Library = FindGames(CARROTUS_GAMES_DIR, {});
		return Library;
	}
}
