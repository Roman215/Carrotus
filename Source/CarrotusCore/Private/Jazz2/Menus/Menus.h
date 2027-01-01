#pragma once

#include "Jazz2/Shell/GameFiles.h"
#include "Jazz2/Shell/GameSound.h"
#include "Jazz2/Shell/KeptFiles.h"
#include "Jazz2/Shell/OwnCharacters.h"
#include "MenuKeys.h"
#include "MenuStage.h"
#include "MenuTexts.h"
#include "Shell/ShellHost.h"

#include <optional>
#include <vector>

namespace Carrotus::Jazz2
{
	/** Whom somebody plays. */
	struct FWho
	{
		/** One of the rabbits, by its number in FPlayer. */
		int32 Character = Character::Jazz;
		/** One of the player's characters that plays like it, by the folder's name. */
		std::string Own;
	};

	/** What the pages of the menus work with. */
	class FMenus
	{
	public:
		/** The others outlive it. */
		FMenus(FMenuArt Art, FGameFiles& InFiles, FKeptFiles& InKept, FGameSound& InSound, FOwnCharacters& InOwn, IShellHost& InHost);

		const std::string& Text(int32 Number) const { return Files.Words.Texts[static_cast<std::size_t>(Number)]; }
		/** The next key, with a sound for one that does something on every page; of those that go sideways only where a page has a use for them. */
		EMenuKey TakeKey(bool bSideways = false);
		/** One of a few, by luck. */
		void StartKeySound();
		void StartSound(int32 Sample) { Sound.Play(Sample); }
		/** One of Own by its number, which is not 0. */
		FWho WhoIs(int32 Number) const { return {RabbitOf(Own.Who(Number)), Own.Who(Number).Key}; }
		/** What the menus can offer besides this game. Read when it is first asked for. */
		const std::vector<FOtherEpisode>& OtherEpisodes();

		FMenuStage Stage;
		FMenuKeys Keys;
		/** All that is pressed in this step, for the page that gives keys to what the player does. */
		FControlInput Input;
		FGameFiles& Files;
		FKeptFiles& Kept;
		FGameSound& Sound;
		FOwnCharacters& Own;
		IShellHost& Host;

		/** The page of difficulties shows first what it showed last. */
		int32 DifficultyShown = 0;

	private:
		std::optional<std::vector<FOtherEpisode>> Others;
	};
}
