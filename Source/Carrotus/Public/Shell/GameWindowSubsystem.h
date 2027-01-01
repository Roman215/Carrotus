#pragma once

#include "CoreMinimal.h"
#include "Settings/PlayerSettings.h"
#include "Subsystems/GameInstanceSubsystem.h"

#include <vector>

#include "GameWindowSubsystem.generated.h"

/**
 * The game's window: the sizes the display offers it, the size the player chose in the settings or the whole display
 * without a border, which the window takes whenever the choice changes, and what the game does while its window is not
 * the one in use.
 */
UCLASS()
class CARROTUS_API UGameWindowSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** The display's resolutions a window fits on, smallest first; none where the game has no window of its own. */
	std::vector<Carrotus::FDisplaySize> WindowSizes() const;

	/** The window's size now. */
	Carrotus::FDisplaySize WindowSize() const;

	/** Over to the whole display, or back to a window: the player's setting changes with it. */
	void ToggleFullScreen();

	/** The game is to stand still: its window is not the one in use, and the settings pause it there. */
	bool IsHeldInBackground() const;

private:
	/**
	 * The window takes the size the settings have, or the whole display, once for each choice (the player may size it
	 * otherwise after), and the sound is heard in the background or not.
	 */
	void Follow();

	FDelegateHandle SettingsChanged;
	Carrotus::FDisplaySize Followed;
	bool bFollowedFullScreen = false;
};
