#pragma once

#include "Shell/ShellHost.h"

namespace Carrotus
{
	/** The next of Count values, from the last one on to the first and back. */
	template <typename TValue>
	void TakeNext(TValue& Value, int32 By, int32 Count)
	{
		Value = static_cast<TValue>((static_cast<int32>(Value) + By + Count) % Count);
	}

	/** A game's story has been told to its end. */
	void KeepFinished(IShellHost& Host, bool FFinishedGames::* Game);
	/** Whose way it goes in one of the games, or what it takes to choose that. */
	std::string_view NameOfStyle(const FPlayerSettings& Settings, EPlayStyle FPlayStyles::* Game);
	void TurnStyle(FPlayerSettings& Settings, EPlayStyle FPlayStyles::* Game);

	struct FNamedArm
	{
		EArm Arm;
		std::string_view Name;
	};
	/** The weapons beside the blaster that can be fired in one of the games, in its own order, by whose they are. */
	std::vector<FNamedArm> ArmsIn(EGame Game, EPlayStyle Whose);
	/** How soon a held key fires again. */
	std::string_view NameOfRate(EAutoFire Rate);
	void TurnRate(FPlayerSettings& Settings, int32 By);
	/** Whose HUD a game shows: the one chosen for it, or else as it is where the player comes from. */
	ELike HudIn(EGame Game, const IShellHost& Host);
	std::string_view NameOfHud(EHud Hud);
	void TurnHud(EHud& Hud, int32 By);
	/** Whose names a controller's buttons are called by, as the player has it, and what that comes to now: the one used last counts, or else the first there is. */
	std::string_view NameOfButtonNames(EButtonNames Names);
	EControllerKind KindShown(const FPlayerSettings& Settings, const IShellHost& Host, int32 UsedController);
	void TurnButtonNames(FPlayerSettings& Settings, int32 By);
	std::string_view NameOfTouchWays(ETouchWays Ways);
	void TurnTouchStrength(FTouchOptions& Touch, int32 By);
	/** What the button to fire on a touched screen does with such weapons: it stays on where the player has it so and a held one goes on firing. */
	std::string_view NameOfTouchFire(const FPlayerSettings& Settings, EPlayStyle Arms);
	/** The first game's weapons are made to go on firing for it, as the second's do, where they take a press each. */
	void TurnTouchFire(FPlayerSettings& Settings, EPlayStyle Arms);
	/** What a page says of newer versions, and what choosing that does: asks, or shows where the newer one is. */
	std::string NewsOf(FUpdateCheck& Updates);
	void FollowNews(FUpdateCheck& Updates);
	/** How one has a weapon. */
	std::string_view NameOfSupply(const FArmSet& Endless, EArm Arm);

	/** The size the player chose for the window, or the one it has. */
	FDisplaySize WindowSizeOf(const IShellHost& Host);
	/** The next larger or smaller of the sizes a window can take, wherever the one it has lies among them. */
	FDisplaySize NextWindowSize(const IShellHost& Host, int32 By);
}
