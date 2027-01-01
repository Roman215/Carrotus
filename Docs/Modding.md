# Modding Carrotus

You can replace the pictures, colours, sounds, songs and words of all four games with files of your own, add characters
to play as, and make episodes. For pictures you need an image editor that can save PNG files with a transparent
background; for episodes there is an editor in the game.

## In short

1. In the game's options, open **Mods** and choose **Export Assets**. It takes a second or two.
2. Choose **Open Folder** (or see [where the folder is](../README.md#settings-and-saves)). Go to `Assets`, then to the
   folder of the game, then to `original`. Everything the game has is in there.
3. Find what you want to change and copy its file out of `original`, into the same folders one level up:

   ```
   Assets/jazz1/original/pictures/blocks/000-diamondus.png     what the game has: leave it alone
   Assets/jazz1/pictures/blocks/000-diamondus.png              your copy: change this one
   ```

4. Change your copy, go back to the Mods page and choose **Reload**. The game starts again with your file in it.

The games are never changed themselves. Take your file away, and everything is as it was.

The folders of the games are `jazz1`, `holidayhare95`, `jazz2` and `christmaschronicles`.

## A character of your own

1. On the Mods page, turn **New Character** sideways until it says whom yours should play like, Jazz, Spaz, Lori or
   *Jazz 1*'s Jazz, and press Enter. That makes the folder `Characters/My Character`, with everything in it that can be
   seen or heard of that rabbit.
2. Open `character.txt` in that folder and write your character's name into it. The folder can have any name too.
3. Paint over the pictures, here in the folder itself, and replace the sounds. Do as many as you like: until you get to
   one, that rabbit's own shows.
4. Choose **Reload**. Your character stands among the others in Select Character, in *Jazz 1* and in *Jazz 2*, for every
   player.

Your character can do exactly what the rabbit it plays like can do, and is hit where that one is hit, however large you
draw it. Jazz, Spaz and Lori come from *Jazz 2*, so a character like one of them needs that game, also to play *Jazz 1*.
One like *Jazz 1*'s Jazz needs *Jazz 1*.

Characters aren't tied to the games' colours. Use any you like: each has room for at least fifty that the games don't
have, and close ones are mixed where there are more.

A character like Jazz, Spaz or Lori:

| File | What it is |
|---|---|
| `pictures/sprites/055-jazz` (`089-spaz`, `061-lori`) | every move, all pictures of one in a file, in cells side by side |
| `pictures/sprites/039-faces-and-bursts` | the face beside the lives |
| `pictures/sprites/064-menu` | the menus: turning round when chosen, the name, and the pictures beside the difficulties. Leave the name as it is, and yours is written out |
| `pictures/bonus.png` | from behind, for *Jazz 1*'s bonus stages |
| `sounds` | the voice |

A character like *Jazz 1*'s Jazz:

| File | What it is |
|---|---|
| `pictures/sprites/shared` | every move, a picture in a file, to the right and to the left |
| `pictures/panel/panel.png` | the panel, of which only the face counts |
| `pictures/menu/difficulties.png` | the four of them beside the difficulties |
| `pictures/bonus/sprites` | from behind, for the bonus stages |
| `sounds` | the voice: `jumpa11` when jumping, `ow` when hurt, `yum1` when eating, `yeahoo` when cheering, `uploop11` when pushing against a wall, `wait_12` when left standing |

Several characters are several folders. Delete a folder, and its character is gone; saved games with it go on as the
rabbit it played like.

## The episode editor

In the game's options, open **Mods** and choose **Episode Editor**. It works with the mouse, or with a controller, whose
left stick moves the pointer. What you make lands in your `Episodes` folder as you go; there's nothing to save by hand.

**The shelf** shows your own episodes, and below them all episodes of the games you have, and those from mods. Choose
**New Episode**, or open one of the others: that gives you a copy with every level as it is, and the game's own stays
what it was.

**The episode** has its worlds one below the other, each with a name, a planet and its levels.

- The + at the end of a world adds a level. You choose what it takes after, a level of one of the games, and whether it
  begins empty or with everything in it. That gives it its tiles, sky, music, and everything you can place in it.
- Press a level's picture to open it, or drag it to another place, also into another world.
- Below a level's name stand its two ways out: where its end leads, and where its secret way leads. Press either to
  change it. On the picture, the star makes a level a secret one, which only such a way leads to.
- **Jazz 1** or **Jazz 2**, at the top, is in whose menus the episode stands and how everybody moves in it. Beside it
  you choose who tries your levels, and how hard they are then.

**The level** is painted with the mouse:

| | |
|---|---|
| Left button | paint with the chosen tiles, or put down the chosen thing. Drag over several tiles on the right to paint with all of them at once |
| Right button | take away |
| Middle button, or Space held | move the level about. The arrow keys, the wheel, and Shift with the wheel do too |
| Ctrl and the wheel, + and - | larger and smaller |
| B, E, F, R, I, S | brush, eraser, fill, box, pick up, select. Ctrl held picks up as well |
| Tab | from the tiles to the things and back: enemies, bosses, food, weapons, springs, signs, and all else there is |
| H | *Jazz 2*: swap left and right |
| G, M | the grid, and what is solid |
| Ctrl+Z, Ctrl+Y | undo, and do it again |
| Ctrl+C, Ctrl+X, Del | copy, cut or clear what is selected |
| F5 | play the level, and **F5 again** comes back to the editor, at the place you left |

Above the groups of things stands whose they are. Press it, and choose another of *Jazz 1*'s worlds to have its enemies,
food, springs and signs in this level too. They look and act as they do at home, and stand among the level's own from
then on. Its bosses stay where they are, and so does what only works with a world's own tiles. A level has limited room;
the editor tells you when it's full.

The same list has **Jazz Jackrabbit 2**, if you have that game: its enemies, gems, carrots, crates, springs, poles, tubes,
bridges, bird cages and signs. They act as they do there, and what they give you or do to you counts by *Jazz 1*'s rules.
Whoever plays the level without *Jazz 2* finds it without them.

It works the other way round too. In a level of *Jazz 2*, the button lists the worlds of *Jazz 1*, if you have that game.
Their enemies, food, ammo, springs, fans, bridges, platforms, bird cages, shields and signs act as they do there, and
count by *Jazz 2*'s rules. What walks or stands there finds *Jazz 2*'s ground by itself, even where it lies a little lower
than the grid.

With the brush, drag a thing to move it. Press one, and what can be set about it stands at the right: for which
difficulty it is there, and with *Jazz 2*'s things their numbers, such as which text a sign shows. The cog at the top has the level's
name, song, ways out, size, light, texts and water.

A level you try goes on until you come back: whoever loses their last life there begins it anew, and its end leads back
to the editor too.

A level needs a way out: *Jazz 1*'s sign has to be shot, and *Jazz 2*'s is an event called an end of level. Only some of
*Jazz 1*'s levels have a sign that leads to a secret one. In the others, take it from another world: Diamondus has one. The
signs work in *Jazz 2*'s levels too.

An episode's levels all come from the same game. What you made goes into a mod with **Make Shareable**, like all else.

## The files of an episode

The editor writes text files, and you can write them yourself just as well. An episode is a folder in `Episodes`, beside `Assets` and `Mods`, with a file `episode.txt` and a folder `levels`:

```
Episodes/Garden Party/episode.txt
Episodes/Garden Party/levels/lawn.txt
Episodes/Garden Party/levels/pond.txt
Episodes/Garden Party/levels/cellar.txt
```

`episode.txt` says what it is called, whose game it is for, and which levels its worlds have, in their order:

```
name = "Garden Party"
author = "Your Name"
game = "jazz 1"

world 1 = "The Lawn"
world 1 levels = "lawn, pond, cellar"
world 2 = "The Shed"
world 2 planet = "jazz1/level0.012"
world 2 levels = "shed1, shed2"
```

- `game` is `jazz 1` or `jazz 2`. The episode stands in that game's menu, under **More Episodes**, and everybody moves and
  shoots as in that game.
- `planet` is a level of a game whose planet the world has on the way there. Without it, it is that of its first level.

Each level is a file of its own in `levels`. It takes after a level of one of the games, which gives it its tiles, its
sky, its music and everything that can be placed in it, and says what is otherwise:

```
name = "By the Pond"
from = "jazz1/level1.000"
begins = "empty"
secret = "cellar"
start = "3, 40"

[tiles]
42: 1*256
43: 7*256

[events]
41: .*30 35
```

| Line | What it says |
|---|---|
| `from` | the level it takes after: the folder of the game, and the file |
| `begins` | `empty`, with nothing but the sky, or `as it is`, with everything that level has |
| `name` | what it's called |
| `next` | the level its end leads to. Without it, that is the next one in the list, and after the last the episode is over. `end` ends it here |
| `secret` | where its secret way out leads. Without it, that is the same as any other |
| `is secret` | `yes` for a level that only a secret way out leads to: the list passes over it |
| `music` | another song of the game |
| `start` | *Jazz 1*: where you begin, by column and row. In *Jazz 2* a thing in the level says so |
| `water` | *Jazz 1*: how far down the water stands, in pixels, or `none` |
| `layer 4 size` | *Jazz 2*: how wide and high a layer is, in tiles. The fourth is the one you play in |
| `light`, `least light`, `text 0` to `text 15` | *Jazz 2*: how bright it is, and what its signs say |

Below that stand the tiles and the things in the level, only those that are otherwise than at its beginning. A line has
the row's number and then the row from left to right: `.` leaves a place as it is, and `7*12` is twelve times 7. *Jazz 1*
has the parts `[tiles]` and `[events]`; *Jazz 2* has `[layer 1]` to `[layer 8]` and `[events]`. Tiles are numbered from 0,
row by row, as they lie in the pictures in `original/pictures/blocks` and `original/pictures/tilesets`; `12f` is one of
*Jazz 2*'s from the other side. The things have the numbers that the games give them: *Jazz 2* the same in all levels,
*Jazz 1* others in each.

A level of *Jazz 1* can have things from its other levels. Each has a line above the parts, with a number from 128 to 255
that then stands for it in `[events]`, and says which level it comes from and its number there:

```
thing.128 = "jazz1/level0.002/2"
```

Things of *Jazz 2* need no such line. They stand in `[events]` with an `@` before the number that game has for them, and
behind a colon what is said of them, in hexadecimal digits as in *Jazz 2*'s own levels: `@63` is a red gem, `@153:784` a
taut bridge four tiles wide.

In a level of *Jazz 2* it is the other way round: its own things stand there as they are, and things of *Jazz 1* have a line
of their own above the parts, and an `@` before their number:

```
thing.128 = "jazz1/level0.000/2"

[events]
14: .*28 @128
```

When you change a level, a game saved in it goes on at its beginning, with everything you had.

There is nothing of the games in these files. To play an episode one needs the game its levels take after, and that game
has to be the same for all of its levels.

## Making a mod for others

**Make Shareable**, on the same page, makes a mod out of your own files, characters and episodes: a new folder in `Mods`, called
`My Mod`. Give it the name you want and pass it on, zipped for instance. It only has your own work in it. Where you painted something into
one of the game's pictures, the rest of the picture is left clear and filled in from the player's own copy. **Please
don't share the files in `original`, or whole copies of the game's pictures**: they belong to the people who made the
games.

Whoever gets your mod puts its folder into their `Mods` folder. Every mod there has a line on the Mods page to turn it
on and off. When two mods change the same thing, the one further down the list wins, and your own files win over all of
them. A mod can have folders for several games in it.

If a file can't be used, the page shows a line **Files Not Used**, which tells you which and why.

## Names

- Files are found by their names, so keep them. Small and large letters are the same.
- Where a name begins with a number, only the number counts. `000-diamondus` is there for you to know what it is; `000`
  and `0-my-version` work as well.
- `sheets.txt` in `original` lists the pictures that can grow or that have several cells, and how large these are.

## Pictures

- PNG, with clear pixels where nothing is drawn.
- Both games paint with 256 colours. You can use any colour you like, and each pixel gets the closest one the game has at
  that place. If you want to choose exactly, keep the picture's own palette in your editor.
- Some colours of a level move, like water and lava. Pixels that you leave as they were keep moving; what you paint anew
  never gets a moving colour. To paint something that moves, use the picture's own palette and pick the colour there.
- A picture that `sheets.txt` doesn't list has to keep its size. Those with *can grow about their middle* can be larger or
  smaller, and the middle stays where it was: a figure that gets 10 pixels more on each side stands where it stood. All
  cells of a picture have to stay equally large.
- Drawing something larger doesn't make it any larger for the game: what it touches and what hits it stay as they are.
  A mod never changes how a game plays.

| Folder | What's in it |
|---|---|
| `pictures/blocks` (*Jazz 1*), `pictures/tilesets` (*Jazz 2*) | what the levels are built from |
| `pictures/sprites` | everybody and everything in them. In *Jazz 1* those of each world have a folder, and what is in all of them, Jazz too, is in `shared`. In *Jazz 2* each character or kind of thing has one, and each picture there is a movement from its first cell to its last |
| `pictures/bonus` | *Jazz 1*'s bonus stages |
| `pictures/planets`, `pictures/panel`, `pictures/fonts` | *Jazz 1*'s planets, the panel below the level and the letters |
| `pictures/menu`, `pictures/episodes`, `pictures/screens`, `pictures/scenes` | the menus, titles and whole screens |

## Colours

The pictures in `palettes` are 16 by 16 pixels: the 256 colours of a level, a planet, a menu or a scene in their order.
Change a pixel, and everything painted with that colour changes, on screen and at once. That is the quickest way to give
a level another mood.

## Sounds, songs and words

- **Sounds** are WAV files, uncompressed, with any number of bits and at any rate. *Jazz 1*'s have the names the game has
  for them; *Jazz 2*'s lie with whoever makes them.
- **Songs** can be WAV files as well, or tracker modules: MOD, S3M, IT, XM or MTM, and each game's own kind. The file has
  the name of the song it stands in for, `castle.wav` for `castle.j2b`. A WAV file with a loop in it, as many audio
  editors can save it, goes back to where that begins; without one it starts over.
- **Words** are text files with a line for each text. You only need the lines you change. `\n` begins a new line. What
  looks odd in *Jazz 2*'s, such as `#` and `@`, tells the game how to colour and break the text: it's best to leave it
  where it is.

## Whole files

What you put into `files` takes the place of a whole file of the game's with that name: a level or a tileset you made
yourself with the editor that came with *Jazz 2*, for instance. Levels can of course change how a game plays, so saved
games from before may no longer fit.

## What can't be replaced yet

*Jazz 2*'s films, the moving parts of *Jazz 1*'s scenes, and the names of *Jazz 2*'s levels.
