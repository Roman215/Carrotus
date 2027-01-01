#pragma once

#include "Settings/PlayerProfile.h"

#include <filesystem>
#include <string>
#include <vector>

namespace Carrotus::Sdl
{
	/** Where the program finds what is the player's, and keeps what is kept for them. */
	struct FProgramFiles
	{
		/** Beside the program, or where -Games= says. */
		std::filesystem::path Games;
		/** Where -Profile= says, or the player's own, which is the Unreal version's too. */
		FPlayerProfile Profile;

		/** What came of looking for the profile, for the log that then lies in it. */
		struct FLine
		{
			bool bIsFault = false;
			std::string Text;
		};
		std::vector<FLine> Told;

		std::filesystem::path Log() const { return Profile.Settings / "Logs" / "Carrotus-SDL.log"; }
		/** Mods and what the player has made. */
		std::filesystem::path Mods() const { return Profile.Saves.parent_path(); }

		static FProgramFiles Of(int ArgumentCount, const char* const* Arguments);
	};
}
