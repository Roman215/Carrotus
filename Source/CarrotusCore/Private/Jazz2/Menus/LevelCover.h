#pragma once

#include "Jazz2/Picture/PlayCover.h"
#include "Menus.h"

#include <vector>

namespace Carrotus::Jazz2
{
	/** What a player has asked for in a level's menu. */
	enum class ELevelAnswer : uint8
	{
		None,
		NewGame,
		LoadGame,
		SaveGame,
		Options,
		MainMenu,
	};

	/** What stands over a level while the game waits: its menu, the question whether all is to be given up, and the word for a pause. */
	class FLevelCover final : public IPlayCover
	{
	public:
		explicit FLevelCover(FMenus& InMenus);

		void OpenMenu();
		/** The menu or the question takes the player's keys. */
		bool TakesKeys() const { return Shown != EShown::Nothing; }
		bool IsThere() const { return bIsPaused || TakesKeys(); }
		/** Looks at the next key. */
		ELevelAnswer Step();

		bool BringsDusk() const override { return bIsPaused || Shown == EShown::Question; }
		void Draw(const FDrawContext& Screen) const override;

		bool bIsPaused = false;

	private:
		enum class EShown : uint8
		{
			Nothing,
			Menu,
			Question,
		};

		ELevelAnswer StepMenu();
		ELevelAnswer StepQuestion();
		void Ask(ELevelAnswer About);
		void DrawMenu(const FDrawContext& Screen) const;
		void DrawPane(const FDrawContext& Screen) const;
		void DrawQuestion(const FDrawContext& Screen) const;

		FMenus& Menus;
		EShown Shown = EShown::Nothing;
		int32 Line = 0;
		ELevelAnswer Asked = ELevelAnswer::None;
		bool bYes = false;
		std::vector<uint8> Waves;
	};
}
