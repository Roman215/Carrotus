#pragma once

#include "Commandlets/Commandlet.h"
#include "CoreMinimal.h"

#include "CaptureGameCommandlet.generated.h"

/**
 * Plays the game without a window and saves what its window would show, and what would be heard with it.
 *
 *   UnrealEditor-Cmd Carrotus.uproject -run=CaptureGame -Out=folder [-Seconds=s] [-From=s] [-Fps=f] [-Size=WxH]
 *       [-Level=world,level] ["-Keys=ms:Key,ms:+Key,ms:-Key,ms:'TEXT"] ["-Settings=display.pixels=square;display.view_width=original"] [-Saves=folder] [-Mods=folder] [-Controllers=n]
 *       -AllowCommandletRendering -RenderOffscreen -unattended -nosplash -nopause -NoSound
 *
 * Every frame of a display that shows Fps (60) of them a second is saved from the second From on, as frame-00000.png and so on;
 * without Seconds only the one at From, and the sound of the time they show as sound.wav. Keys are pressed by FKeyScript's rules, and Settings are lines of the settings' file.
 * The game begins among copies of the Saves, which lie in a folder for each edition, as a player's do. It finds so many Controllers connected.
 */
UCLASS()
class UCaptureGameCommandlet final : public UCommandlet
{
	GENERATED_BODY()

public:
	UCaptureGameCommandlet();

	virtual int32 Main(const FString& Params) override;
};
