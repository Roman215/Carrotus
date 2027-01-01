#pragma once

#include "Jazz1/Menus/PlayWindow.h"
#include "Settings/PlayerSettings.h"

namespace Carrotus::Jazz1
{
	enum class EPauseLine : uint8
	{
		ContinueGame,
		SaveGame,
		LoadGame,
		Music,
		Effects,
		SlowMotion,
		Detail,
		QuitGame,
		/** The port's own, above the last. */
		PortOptions,
	};

	/** What the menu of a game being played shows of the game, and changes in it at once. */
	class IPauseOptions
	{
	public:
		struct FValues
		{
			int32 MusicVolume = 0;
			int32 EffectVolume = 0;
			bool bSlowMotion = false;
			EGroundDetail Detail = EGroundDetail::High;
		};

		virtual ~IPauseOptions() = default;

		virtual FValues Values() const = 0;
		/** Makes what a line stands for more or less by one: both volumes, slow motion, the detail of the bonus stages. */
		virtual void Turn(EPauseLine Line, bool bUp) = 0;
		/** There is a line for the port's options, which the original has not. */
		virtual bool HasPortOptions() const { return false; }
	};

	/** Runs the menu until the player chooses to go on, to save, to load, to see the port's options or to quit. */
	CARROTUSCORE_API TScript<EPauseLine> RunPauseMenu(FMenus& Menus, FPlayWindow& Window, int32 CameraX, IPauseOptions& Options);

	/** The names of the makers' friends, until a key is pressed. */
	CARROTUSCORE_API TScript<> ShowGreetings(FMenus& Menus, FPlayWindow& Window);
}
