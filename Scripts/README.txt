CARROTUS
A remaster of Jazz Jackrabbit and Jazz Jackrabbit 2 in one program. You need your own copy of at least one of them.


BEFORE YOU START

Games installed by GOG are found by themselves on Windows. Put any other copy, with all of its files, in the Games folder
beside Carrotus; folders within it work too. Or start Carrotus and press Choose a folder on its first screen.

  - Jazz Jackrabbit, version 1.3 (the CD), as in GOG's Jazz Jackrabbit Collection
  - Jazz Jackrabbit: Holiday Hare 1995, version 1.3, as in the same collection
  - Jazz Jackrabbit 2: The Secret Files, version 1.24, as in GOG's Jazz Jackrabbit 2 Collection
  - Jazz Jackrabbit 2: The Christmas Chronicles, version 1.24x, as from GOG

One alone is enough. With more, Switch Game in the options goes from one to the other, and each brings its heroes, weapons and
ways of moving to the others. Your copies are only ever read.


CONTROLS

Xbox, PlayStation and Nintendo Switch controllers are recognized when you plug them in. These are the usual buttons and keys.

                              Controller (Xbox / PlayStation)     Keyboard
  Move, look up and down      directional pad or left stick       arrow keys or WASD
  Jump                        A / Cross                           left Alt or J
  Shoot                       X / Square                          Space or L
  Next weapon                 Y or B / Triangle or Circle         left Ctrl or K
  A certain weapon                                                1 to 9
  Run (Jazz Jackrabbit 2)     RT or RB / R2 or R1                 Shift
  Menu                        Menu / Options                      Escape
  Pause                       View / Create                       P

All of it can be changed in the options, under Controls. Up to four can play together on one screen: the README on GitHub
says who gets which controller. Alt+Enter switches between full screen and a window.


THE OPTIONS

  - The picture is the original's at first, in as much of the level as your screen is wide. Smoother art, a glow and light
    around shots, the look of a CRT monitor and each game's camera and HUD for the other are in the options.
  - The games play as they always have, their glitches too. Port Enhancements fixes those you would rather be without, and has
    some conveniences: auto fire, retrying bonus stages, dropping through platforms and more. All of them can be switched singly.
  - Mods takes you to the folder for mods, turns each on and off, and makes new ones, heroes of your own among them. The
    editor for episodes and levels is in the menus as well. Modding.md tells how.
  - Updates tells whether a newer version is out. Each time it starts, Carrotus asks GitHub for that; when there is one, the
    title says so, and Updates opens its download page in your browser. Nothing is downloaded by itself. The same page turns
    the check off.


THE SDL VERSION

CarrotusSdl is the same without Unreal Engine, as a much smaller download. It has the same options and shares its saves,
settings and mods with the normal version, so you can switch between the two. On Windows, use it if Carrotus.exe doesn't run well
on your computer. It needs a graphics card with Vulkan.

It is also the version for Linux: any 64-bit system from about 2020 or newer with a Vulkan driver, the Steam Deck too.

  - Start CarrotusSdl. If your file manager won't run it, allow it to be executed in its properties.
  - Your saves are in ~/.local/share/Romasters/Carrotus, your settings in ~/.config/Romasters/Carrotus.

And for Android: version 10 or newer, on a 64-bit phone or tablet with Vulkan 1.1.

  - Copy the folder of your game from your computer into the phone's Download folder. Install Carrotus.apk, start it,
    press Choose a folder and pick that folder, or one that holds several games. Carrotus copies the games into its own storage,
    so you can delete those you copied. Add Games in the options brings more.
  - Or connect the phone to a computer and copy the games to Android/data/io.github.roman215.carrotus/files/Games. Mods go
    into the folder Mods beside it.
  - Controls appear over the game. A controller works too, and they go away while you use it. Android's Back is the menu's
    button. The options have a stick for the D-pad's place, and how clearly the controls show.
  - Your games, saves and mods are in the app itself: removing Carrotus removes them. Copy the folder Saves to a computer first.

And for the Mac: macOS 13.3 or later, Apple silicon and Intel.

  - The app isn't notarized by Apple, so macOS blocks it the first time. Try to open it, then go to System Settings,
    Privacy & Security, and choose Open Anyway.
  - Keep it beside the Games folder it came with. If it can't find your games there, it asks where they are.
  - Your saves are in the Library folder of your home folder, under Application Support/Romasters/Carrotus.


GOOD TO KNOW

  - To update, close Carrotus and unzip the new version over the old one. Your games, saves, mods and settings stay.
  - Your settings, saves and mods are in %LOCALAPPDATA%\Romasters\Carrotus.
  - To have all of that beside the game instead, on a USB drive for instance, make a folder named Portable next to
    Carrotus.exe. The settings and saves you have are copied into it the first time; the old ones stay where they are.
    Delete or rename the folder to go back to those.
  - If something goes wrong, the log of each run is in %LOCALAPPDATA%\Romasters\Carrotus\Saved\Logs, that of the SDL version in
    %LOCALAPPDATA%\Romasters\Carrotus\Logs. It helps to send the newest with a report.

You need Windows 10 or 11 (64-bit) and a graphics card with DirectX 12 or DirectX 11; for the SDL version see above.

Carrotus is not affiliated with or endorsed by Epic Games. All game content and trademarks belong to their respective
owners. Its own license and those of the software in it are in the Licenses folder.
