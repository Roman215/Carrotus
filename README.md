# Carrotus

Carrotus is a remaster of Epic MegaGames' *Jazz Jackrabbit* (1994) and *Jazz Jackrabbit 2* (1998), rebuilt in Unreal Engine 5 as
one program. Both games fill any screen up to 32:9, run smoothly at any refresh rate, and can be played with each other's heroes.

You need [your own copy](#supported-games) of at least one of them. Carrotus doesn't include any game data.

**Status:** All four games can be played from start to ending, *Holiday Hare 1995* and *The Christmas Chronicles* included, and
automated tests compare how every level plays with the original programs. It isn't 1.0 yet because few people have played it. There
is no online play yet. I fix problems as people report them: see [Reporting a problem](#reporting-a-problem).

Join the [Discord server](https://discord.gg/R33dND9Wxs) for news and help.

Carrotus is not affiliated with or endorsed by Epic Games. All game content and trademarks belong to their respective
owners.

- [What Carrotus adds](#what-carrotus-adds)
- [Getting started](#getting-started)
- [Supported games](#supported-games)
- [Android](#android)
- [Playing](#playing)
- [Settings and saves](#settings-and-saves)
- [Mods](#mods)
- [Reporting a problem](#reporting-a-problem)
- [Development](#development)

## What Carrotus adds

The games play as they always have, glitches included. Almost everything here can be changed or turned off in the options.

**Graphics**

- More of each level on a wide screen, up to 32:9.
- Smooth motion at any refresh rate. The games play at their original speed.
- The original picture, pixel by pixel, until you want more: smoothed art, a glow around shots, their light on the level, and the
  look of a CRT monitor.

**Two games in one**

- *Jazz Jackrabbit* with Spaz, Lori or the Jazz of the second game, and *Jazz Jackrabbit 2* with the Jazz of the first.
- Each game with the other's camera or HUD.
- The episodes of both games in either one's menus.
- Once you've beaten both games, each one with the other's way of moving and weapons, and infinite ammo for any weapon you like.

**Players**

- Two to four players on one screen, in *Jazz Jackrabbit* too, with any mix of characters.

**Saves**

- In *Jazz Jackrabbit*, a saved game goes on exactly where you saved it. The original starts the level over.
- 99 places to save in each game, with a picture of the moment, and the saves and high scores from your copy of the originals.
- A stage select that takes you back to any level you've played.

**Playing**

- Xbox, PlayStation and Nintendo Switch controllers and the keyboard. You can remap all of them, and controllers vibrate.
- Helpers that point to the enemies and items left in a level, and to its exit.
- Auto fire, dropping through platforms, unlimited time and another try at lost bonus stages in *Jazz Jackrabbit*.
- Fixes for many of the original games' glitches. You can pick which ones to use.

**Mods**

- Your own pictures, colors, sounds, songs and texts in place of the games', and an export of the games' own to start from.
- Characters of your own, playable in both games.
- An episode editor that can put the enemies and things of either game into the other's levels.

## Getting started

1. Download the file for your system from the [releases page](https://github.com/Roman215/Carrotus/releases): `Windows-x64`,
   `Linux-SDL` or `macOS-SDL`. For phones and tablets, see [Android](#android).
2. Unzip it wherever you like.
3. On Windows, games installed by GOG are found by themselves. Put any other copy in the `Games` folder with all of its files.
   Subfolders work too.
4. Run `Carrotus.exe` on Windows or `CarrotusSdl` on Linux. For a Mac, see [below](#macos).

If your games are in another folder, press **Choose a folder** on the first screen. They're only ever read.

### Windows

You need 64-bit Windows 10 or 11 and a graphics card with DirectX 12 or 11.

The `Windows-SDL` download is a second version of Carrotus that doesn't use Unreal Engine. It's much smaller and plays the same games
with the same options, saves and mods. Use it only if the normal one doesn't run well on your computer. It needs a graphics card with
Vulkan; start it with `CarrotusSdl.exe`. The Linux, macOS and Android versions are this one too.

### Linux

You need a 64-bit system from about 2020 or newer and a Vulkan driver. So far I've only run it inside Windows' own Linux, so please
tell me how it goes on your computer or Steam Deck.

### macOS

You need macOS 13.3 or later, on Apple silicon or Intel. I don't have a Mac, so please tell me how it runs on yours.

The app isn't notarized by Apple, so macOS blocks it the first time. Try to open `CarrotusSdl`, then go to
**System Settings → Privacy & Security** and click **Open Anyway**. Keep the app beside the `Games` folder it came with.

### Updating

Carrotus asks GitHub for the newest version when it starts, and tells you on the title screens when there is one. Nothing is
downloaded by itself: **Updates** in the options opens the download page, and can also turn the check off.

To update, close Carrotus, unzip the new version into the same folder and replace the files. Your games, mods, saves and settings
stay.

## Supported games

One of these is enough. If you have more, **Switch Game** in the options goes from one to the other.

| Game | Version |
|---|---|
| *Jazz Jackrabbit* | 1.3 (CD), as in GOG's *Jazz Jackrabbit Collection* |
| *Jazz Jackrabbit: Holiday Hare 1995* | 1.3, as in GOG's *Jazz Jackrabbit Collection* |
| *Jazz Jackrabbit 2: The Secret Files* | 1.24, as in GOG's *Jazz Jackrabbit 2 Collection* |
| *Jazz Jackrabbit 2: The Christmas Chronicles* | 1.24x, as in GOG's *The Christmas Chronicles* |

## Android

The Android version needs a 64-bit phone or tablet with Android 10 or later and Vulkan 1.1. It isn't on Google Play. Download the APK
from the [releases page](https://github.com/Roman215/Carrotus/releases) and open it on your device. I've tried it on a Galaxy S23
Ultra, where it keeps 120 frames a second.

**If Android won't install it:**

- Allow your browser or file manager to install apps when Android asks.
- On Samsung devices, turn off Auto Blocker under Settings → Security and privacy.
- If Android blocks it because the developer isn't verified, follow
  [Android's instructions](https://developer.android.com/developer-verification/guides/faq). You may have to allow apps from
  unverified developers in Developer options and wait 24 hours, once.

**Adding your games:**

1. Copy your game's folder from your computer into the phone's Download folder.
2. Start Carrotus, press **Choose a folder** and pick the folder you copied, or one that holds several games.
3. Carrotus copies the games into its own storage and starts. You can then delete the ones you copied. **Add Games** in the options
   brings more later.

You can also connect the phone to a computer and copy the games straight to
`Android/data/io.github.roman215.carrotus/files/Games`. Mods go into `Mods` beside it.

**Controls** appear over the game, and go away while you use a controller. Under Options and Display (Video in *Jazz Jackrabbit 2*)
you can swap the D-pad for a stick and set how clearly the controls show. Android's Back button opens and leaves the menus.

**Touch Fire**, under Options and Port Enhancements, keeps your thumb free for jumping. Set it to Toggle, and one tap on the fire
button starts firing and the next one stops it. In *Jazz Jackrabbit*, this turns on Auto Fire as well. TNT and other weapons that
never fire by themselves still go off once a tap.

To update, install the new APK over the old one. Removing the app deletes your games, saves and mods, so copy `Saves` from the folder
above to a computer first.

## Playing

| | Controller (Xbox / PlayStation) | Keyboard |
|---|---|---|
| Move, look up and down | Left stick or D-pad | Arrow keys or WASD |
| Jump | A / Cross | Left Alt or J |
| Shoot | X / Square | Space or L |
| Next weapon | Y or B / Triangle or Circle | Left Ctrl or K |
| A certain weapon | | 1 to 9 |
| Run (*Jazz Jackrabbit 2*) | RT or RB / R2 or R1 | Shift |
| Menu | Menu / Options | Escape |
| Pause | View / Create | P |
| Full screen or window | | Alt+Enter |

You can change these on the Controls page of the options.

### Port Enhancements

This page of the options has the fixes for the original games' glitches, and some conveniences:

- **Enemy Helper, Item Helper and Level Helper** show you the way with an arrow, in both games: to the nearest enemy left, to the
  nearest item left, and to the ways out of the level. With one of the others on, Level Helper waits until everything is done.
- **See-Through Passages** lets you see into hidden passages, in both games.
- **Auto Fire** keeps firing while you hold the button, at the speed you choose. In *Jazz Jackrabbit* every shot takes a press of its
  own otherwise. Once the Rapid Fire you find is faster than that, it counts.
- **Drop Through Platforms** lets you go back down through the treetops, bridges and platforms of *Jazz Jackrabbit*: hold down and
  press jump.
- **Keep Progress After Death** keeps what you had beaten and collected in a level of *Jazz Jackrabbit* when you lose a life.
  Otherwise all of it is back, and the percentages begin at zero again.
- **Infinite Level Time** lets you take as long as you like in the levels of *Jazz Jackrabbit*.

### Controllers

- **Supported:** Xbox controllers and those that work like them. On Windows also the DualShock 4, the DualSense, the PlayStation
  Classic's controller, the Switch Pro Controller and most others.
- **Button names:** the Controls page shows them as they are printed on your controller. If it gets that wrong, choose the names on
  its line Buttons.
- **Vibration:** the controller vibrates when you are hurt and when something explodes near you. The line Vibration turns that off.
- **Unplugged:** the game pauses when the controller you play with is unplugged or runs out of battery.
- **Steam Controller:** Steam only gives it its layout in programs started from Steam. Add `Carrotus.exe` (`CarrotusSdl` on Linux)
  with **Games → Add a Non-Steam Game to My Library** and start it from there. The same goes for any other controller that Steam
  Input manages.

### Several players

Alone you can use the keyboard and any controller at any time. When several play, Carrotus goes by what is connected:

- With a controller for each player, nobody needs the keyboard.
- Otherwise the first player has the keyboard and the others get the controllers. Two can also share the keyboard.
- To have it another way, go to a player's Controls line and press a button on the controller that is to be theirs, or go through all
  there is with the keyboard.

## Settings and saves

- **Save places:** each game has 99, and its lists open at the one you used last. If you save without typing a name, Carrotus makes
  one up from who you play, the world and the level.
- **Full Saved Games:** a saved game of *Jazz Jackrabbit* goes on exactly where you saved it, with your score, lives and weapons. The
  original starts the level over with three lives. If you prefer that, turn this off under Port Enhancements.
- **Instant Loads:** a saved game from the world you are in begins at once. Turn this off in the same place to see the way there every
  time.

Your settings and saves are here:

| System | Settings | Saved games |
|---|---|---|
| Windows | `%LOCALAPPDATA%\Romasters\Carrotus` | `%LOCALAPPDATA%\Romasters\Carrotus\Saves` |
| Linux | `~/.config/Romasters/Carrotus` | `~/.local/share/Romasters/Carrotus/Saves` |
| macOS | `~/Library/Application Support/Romasters/Carrotus` | `~/Library/Application Support/Romasters/Carrotus/Saves` |

To keep all of it beside the game instead, on a USB drive for instance, close Carrotus and make a folder named `Portable` next to
`Carrotus.exe` (on Linux and macOS, next to `CarrotusSdl`). The next time it starts, Carrotus copies your settings and saves there and
uses that copy from then on. The ones you had stay where they are.

## Mods

Put a mod's folder into the `Mods` folder beside your saves and turn it on under **Options → Mods**. **Open Folder** on that page takes
you there. Nothing of the games themselves is changed.

- **Your own files:** the same page writes the games' pictures, colors, sounds, songs and texts out for you to change, and makes a mod
  from your changes that has nothing of the games in it.
- **Your own characters:** **New Character** begins one with the pictures and sounds of a rabbit to draw over. It can be chosen beside
  Jazz, Spaz and Lori in both games.
- **Your own episodes:** the episode editor makes new ones or changes those of the games. You play them from either game's menu.

[The modding guide](Docs/Modding.md) has the rest.

## Reporting a problem

Open a [bug report](https://github.com/Roman215/Carrotus/issues/new?template=bug_report.md) or tell me on
[Discord](https://discord.gg/R33dND9Wxs), and describe what you were doing. A save from just before the problem helps a lot.

- **On Windows:** attach the newest file in `%LOCALAPPDATA%\Romasters\Carrotus\Saved\Logs`. If the game crashed, zip the newest folder
  in `Crashes` beside it and attach that too.
- **In the SDL version, on Linux and on a Mac:** attach the newest file in `Logs`, beside your settings.
- **On Android:** connect the phone to a computer and attach the newest file in `Logs`, beside the `Games` folder named
  [above](#android).

If you have a `Portable` folder, look for the logs in there.

## Development

The core (`Source/CarrotusCore`) has no Unreal dependencies, so you can build and run its tests separately. You'll need
CMake 3.25+ and a C++20 compiler:

```sh
cd Tests
cmake --preset windows
cmake --build --preset windows
ctest --preset windows
```

Tests that need game data find the games as Carrotus does, and report a skip if one is missing. The preset
`windows-checked` builds the same tests with the compiler's address checker, which stops at the first read or write
outside of what was allocated. On Linux and macOS, call `cmake -S Tests -B out/tests` instead.

The game itself is an Unreal Engine 5.8 project, `Carrotus.uproject`. `python Scripts/package.py` builds a Windows
package from the committed source into `out/builds/`; set `UE_ROOT` to the engine's folder, in the environment or in a
`local.env` file at the repository's root.

The SDL version is a CMake project in `Source/CarrotusSdl`. It needs the Vulkan SDK and downloads SDL itself.
`python Scripts/package_sdl.py` builds its Windows and Linux packages and `python Scripts/package_android.py` the Android app;
each says at its top what it needs. The macOS app is built on GitHub by `.github/workflows/apple.yml`.

## License

Carrotus's code is under the MIT License; see `LICENSE`. Third-party code keeps its own license, listed in
`ThirdPartyNotices.md`. This license applies only to Carrotus, not to *Jazz Jackrabbit* or its game content and
trademarks.

## Support

If you'd like to help support Carrotus or my future ports, you can do so through
[GitHub Sponsors](https://github.com/sponsors/Roman215) or [Ko-fi](https://ko-fi.com/roman215).
