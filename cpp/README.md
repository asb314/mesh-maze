# Mesh Maze (C++)

The full game, for one person or [up to four over the network](#playing-together): 3D mazes with corridors in all six directions. It has 102 mazes in [levels](#levels-and-mazes) of ten, with three
stars each, seventy-nine of them drawn by hand; [seven more in a hotel full of zombies](#hotel-of-the-dead); four difficulties and [a hidden level](#the-secret-exit); random mazes, a maze of the day,
[scores with your name](#names-and-scores), [waves of guards](#horde) to hold out against, a [descent](#descent) with a single life, up to four people on the same network,
[together](#playing-together) or [against each other](#deathmatch), and [a level editor](#the-level-editor), which is a program of its own. It grew out of the [web version](../README.md), which stays separate as a prototype.

The game starts in English. For Spanish: "Options" → "Language".

| | | |
|---|---|---|
| ![Inside a maze in the mesh view](docs/photos/mesh.jpg) | ![The walls and the moat of the castle](docs/photos/castle.jpg) | ![The lobby of the hotel](docs/photos/hotel.jpg) |
| ![Zombies around the swimming pool](docs/photos/swimming-pool.jpg) | ![A zombie in the garage of the hotel](docs/photos/garage.jpg) | ![The castle in the level editor](docs/photos/editor.jpg) |

## Play

For Windows 10 or 11, [download the ZIP of the latest version](https://github.com/asb314/mesh-maze/releases/latest), unzip it and open `mesh_maze.exe`:
there is nothing to install. If you [build it yourself](#build), open `build/release/mesh_maze.exe`. The `release` folder contains all the DLLs it needs.

You have to reach the golden cell. Each level gives three stars: reaching the exit, collecting all the
crystals and beating the target time. They can be won in different runs.

| Keyboard | Gamepad | What it does |
|---|---|---|
| `W` `A` `S` `D` | left stick | move towards where you look |
| `Space` `Shift` | `A` `B` | up and down; with gravity, on the ladders (away from them, up is a jump and down, held, is [crouching](#crouching-and-low-passages)) |
| Mouse or arrows | right stick | look around |
| `E` | right stick, pressed in | pull a [lever](#levers), or push the wall in front of you: some are [secret doors](#secret-doors) |
| Left button or `Ctrl` | `RT` | shoot, once you find a [weapon](#weapons) |
| Right button or `Z`, held | D-pad up, held | look closer: things look three times nearer, and you aim more slowly. For what is far away, like a [camera](#security-cameras). With the [precision rifle](#the-precision-rifle), through its telescopic sight |
| `Q` or the wheel | `LT` | change weapon; `5` to `9` pick one: pistol, shotgun, axe, plasma rifle and rocket launcher. The first four, pressed again, pick the two pistols, the double shotgun, the knife and the precision rifle |
| `R` | left stick, pressed in | throw the [knife](#the-knife), if it is in your hand, or a [bottle](#bottles), a [grenade or a smoke bomb](#grenades-and-smoke-bombs), if you have any |
| `T` | D-pad left | choose which of those three you throw |
| `F` or `1` | `RB` | flashlight, on and off |
| `Tab` or `2` | `LB` | [map](#the-map) of what you have seen; you can keep walking with it open |
| `M` | D-pad right | mark the wall you look at with [chalk](#chalk-marks) |
| `H` or `3` | `Y` | hint: shows the way for 8 seconds and adds 15 to the clock |
| `V` or `4` | `X` | change how you see the walls: as a mesh, solid or DOOM style |
| `X` | D-pad down | [gas mask](#toxic-gas), on and off, once you have one |
| `N` | `Back` | [night vision goggles](#powers), on and off, once you have them |
| `Esc` | `Start` | pause (and [back to the start](#back-to-the-start), if you are stuck) |
| `F2` | | save the game (also in the pause menu) |
| `F3` | | load a [saved game](#saved-games) |
| `F11` | | full screen (also in [Graphics](#graphics)) |

These are the usual ones: you can [change them](#changing-the-controls).

The five tools are in the bar at the bottom right, in the order of their numbers and with the chalk in the middle, and it shows which ones are on. The gas mask
and the night vision goggles come after them, only in the levels where there are any, and they are dim until you find them.
Each has one key and there is no menu to open: you use them without taking your hand off `W` `A` `S` `D`.

The gamepad letters are the Xbox ones. Any gamepad that SDL recognizes will do; you can plug it in with the
game open, and if it is unplugged in the middle of a run, the game pauses. The texts in the game name keys
or buttons depending on which you touched last.

From L1M06 on, the maze is split into zones, each with its own walls: brick, stone, metal, wood or tile.
A zone is one connected piece, so if the walls change, you have moved to another part. In the mesh view you
tell them apart by the pattern of the lines, and on the map, by the color of the floor. The cracks and
pipes, which only appear in the other two views, are always in the same places in each level and serve as
landmarks. In custom random mazes, the option is "Wall: By zones".

If you prefer them without a pattern, "Options" → "Walls: Solid color" paints each zone in one flat color, the same as on the map, in the
three views. The cracks and pipes go away with the textures, so the objects are the landmarks that are left. What you need to see is still
there: doors, cracked walls, the slit of the [secret doors](#secret-doors), fire and water.

In the solid and DOOM views the walls run on from one cell to the next, and only corners, openings, holes and changes of material have a dark
edge. "Options" → "Cell grid: Yes" draws it around every cell, which helps to count them. The mesh view always has its lines.

There are also objects to remember places by, in the three views: barrels, crates, potted plants, vines,
vases, bookshelves, pictures and [mirrors](#mirrors-and-puddles). Each kind of wall has its own (the plain ones, none), and
they are more common at junctions and dead ends. None of the eight pictures is repeated until all of them are up, and then
it has another frame. You do not bump into the objects, and they never hide a passage. Vases, mirrors and wooden crates and
barrels [break](#barrels-and-cracked-walls) if you shoot them.

Ceiling lamps and wall sconces come in three models each, lit or unlit: a few are broken, and the ones in dark
areas are off. In a [castle](#outdoors) they are chandeliers and torches. Others are [loose](#loose-lamps), and flicker. Sewer covers in the floor and drainpipes in the walls, dry or dripping, complete the set.

In some levels you fly in all directions. In others there is gravity: you walk, the vertical passages are
hatches with a ladder, and stepping on one makes you fall, without damage except [in some mazes](#dangerous-falls). And under some of them there is [water](#water).
A few are [stairs or ramps](#stairs-and-ramps), which you just walk up and down. And some floors are [a step or two higher](#steps-and-platforms).

### Changing the controls

"Options" → "Controls" lists the nineteen things you can do, each with its key and its gamepad button. Choose one and press the new
one: any key, a mouse button or, in the gamepad column, any button or trigger.

- If the new one was already taken, the two are swapped, so nothing is ever left without a key.
- `Esc` cancels. It can't be chosen, and neither can `Start`, the Windows key and `F1` to `F12`: the menus and the shortcuts need them.
- With the gamepad you always walk with a stick. "Swapped sticks" walks with the right one and looks with the left one.
- The arrows, `Ctrl`, `Z` and the numbers `1` to `9` go on doing the same as always, unless you choose them for something else. To walk with the arrows,
  for example, give them to the first four; you then look around with the mouse.
- The menus, the editor, the recordings and the `F` keys are not changed, but flying [inside a level](#the-level-editor) in the editor is done with yours.
- The texts, the bars at the bottom and "How to play" name your own keys. The wheel always changes weapon, or floor in the map.
- "Usual controls" puts them all back.
- "Crouch" and "Look closer", below the list, start as "hold". With "one press" you press once to start and again to stop. Jumping
  also makes you stand up.
- "Vibration" shakes the gamepad when you shoot, when you are hurt and when something blows up nearby, if it can. Not with the keyboard, nor in a
  recording.

They are saved in `progress.txt`, only the ones you have changed: `key light G`, `button fire Pad a`. The rules are in
`src/core/controls.cpp`; the screen, in `src/game/controls_screen.cpp`.

### Crosshair

"Options" → "On screen" has its size (small, normal, large or very large), its color (white, green, blue, yellow or pink) and its opacity, from
25 to 100 %. Below, you see how it looks in the dark, in the light and when the shot would hit someone.

It still turns red when it would hit and gray without ammunition, whatever its color. The one of the [precision rifle](#the-precision-rifle), when you
look through it, does not change.

### Text size

"Options" → "On screen" → "Text size": normal, large or very large.

- **While you play**, everything on the screen grows, not only the letters: the clock, the hearts, the notices, the tools and the map. It grows as
  far as it fits: up to 1.3 times in a 16:9 window, 1.2 in a 16:10 one and nothing in a 4:3 one.
- **In the menus**, the letters of the options grow, and a long list goes in two columns. A text that is too long for its row grows less. The list
  of keys in "Controls" stays the same: it has no room.

### Levels and mazes

As DOOM had episodes of nine maps, the mazes of the game are in levels of ten. Each maze has its name: `L3M06` is the sixth
maze of level 3 (in Spanish, `N3L06`: nivel 3, laberinto 6). Levels 8 and 9 are [outdoors](#outdoors), and
level 11 has only two for now. After it comes a [hidden maze](#the-secret-exit), which shows up when you find it.
In the rest of this page, "level" also means just one of those mazes.

"Choose level" shows one level at a time: `Page Up` and `Page Down` change it (on the gamepad, `LB` and `RB`), and so do the arrows
when you go past the first or the last maze. You can look at the ones that are still locked, to see what comes next.

The number depends only on the order in `src/core/level.cpp`. The progress and the saved games go by the id of each maze, so
nothing is lost if one is added in the middle.

### The map

As in DOOM, `Tab` shows the floor you are on from above, and it draws itself with what you see: looking down a corridor is
enough, you do not have to walk it. It covers the screen but does not stop the game: you walk, look and shoot as usual,
and the white arrow is you.

- Closed doors hide what is behind them, and what is in the dark only shows up close, or with the flashlight on it.
- Crystals, keys, doors and weapons appear once you have seen them. The exit is always there, so that you know which way
  to go; a [secret one](#the-secret-exit), pink, when you have seen it.
- Your route is green. The `▲` `▼` arrows are the ways to other floors, and turn green when you take them.
- The wheel, `Page Up` and `Page Down`, or the D-pad, show the other floors. On the left, the white dot is your floor and
  the golden one, the floor of the exit.
- Guards appear, in red, when they pass where you have already been.
- `V` (`X` on the gamepad) changes to the whole maze in 3D, which you turn with the mouse; there you do not walk. A
  yellow square between two floors is a lift, an orange one, a [freight lift](#freight-lifts), and one the color of sand, a [moving platform](#moving-platforms). The choice is remembered.
- A [raised floor](#steps-and-platforms) has an orange frame for each step it goes up, one inside the other. A [lower ceiling](#lower-ceilings) has gray corners, also one for each step.
- The upper part of a [tall room](#tall-rooms) is marked in blue: a cross where there is only air, and a frame on the balconies.
- The [stairs](#stairs-and-ramps) are a line for each step, with an arrow to where they go up or, on the floor above, down. A ramp is just the arrow.
- To see everything, type `IDDT`, one of the [cheats](#cheats): what you have not discovered comes out in gray, with every
  guard.

What you have seen is worked out in `src/core/discovery.cpp`, and the floors are drawn in `src/game/floor_map.cpp`.

### Chalk marks

`M` draws a mark on the wall you are looking at, up to two cells away, to know that you have already been there. The floor and the ceiling will do too.
Press it again on the same spot to change it: a cross, an arrow to the left, one to the right and a circle. After the circle, it is rubbed out.

- They also show on [the map](#the-map), on their floor, and an arrow points there to the same side as on the wall.
- They do not stop the clock or start it, make no noise for the guards and take away no star or medal.
- They stay if you are caught or go [back to the start](#back-to-the-start), and they are in the saved games and in the recordings. "Restart" cleans them all.
- A mark on a door goes away when it opens. Steps, platforms and low walls are no good for the chalk. There can be 150: after that, the oldest one goes.
- [Playing together](#playing-together) everybody sees everybody's marks, each in the color of whoever drew it. A new one also shows for eight seconds with
  a [label](#labels) and an arrow, wherever you are looking, so it is a way of pointing at something. In a [deathmatch](#deathmatch) there is no label.

The rules are in `src/core/chalk.cpp`.

### Labels

A label with an arrowhead can point at things, even if there are walls in between. There are two kinds, and both are off until you turn them on
in "Options" → "On screen":

- **Exit label**, in gold: the exit or, if you have to get them first, the [idol](#the-idol-and-the-escape) or the nearest
  [person to rescue](#people-to-rescue).
- **Guard labels**: the guards who are after you, and what they are doing. In red, those chasing you or taking aim; in orange, those looking for you,
  cutting you off or going to see what made a noise; in green, those [fighting each other](#when-they-fight-each-other). With a
  [friend](#a-friend), also those nearby, in blue.

When you [play together](#playing-together), the other players always have theirs, whatever you choose here.

- The label says how far away it is. It is filled with its color if you see what it points at, and only the letters if there is a wall in between.
- If it is out of view, the label goes to the edge of the screen, on the side you have to turn to: at the bottom, if it is behind you.
- Labels move apart so that they do not cover each other. With a weapon, those next to the crosshair fade, except the guards'.

Where they go is worked out in `src/game/marks.cpp`, and what is pointed at, in `addGoal`, `addPartners` and `addGuards` (`src/game/hud.cpp`).

### Medals

Besides the stars, each level has up to three challenges, and each one you keep to the end gives a medal. None of them is needed
for anything.

- **Nobody saw you**: no guard has gone after you, and no [camera](#security-cameras) has raised the alarm. Being heard does not count.
- **Not a scratch**: nothing has taken a heart from you or sent you back to the start, and you have not [gone back](#back-to-the-start) yourself.
  What the [armor](#medikits-armor-and-strength) stops does not count.
- **No map or hints**: you have not opened the map or asked for a hint.

The pause menu says which ones you still have, and the end of the level, which ones you have won. In the list of levels they are the
violet dots to the right of the time, always in that order. They can be won in different runs, and each difficulty has its own.
With [cheats](#cheats) there are none.

The first one is only offered where it can be done. A search over thousands of runs found a way in all the levels with guards but
ten: L4M02, L5M01, L5M04, L5M08, L5M09, L6M01, L6M05, L9M05, L10M01 and L10M09. In the four of [the colossus](#the-colossus) and the two of [the pursuer](#the-pursuer) there is none either. In Nightmare it did not find one in L2M09, L5M03, L6M09, L7M09, L8M10 and L10M05
either.

### Descent

Random mazes, one below another, each harder than the last, and a single life, as in Spelunky or Hades. It is in the main menu, and it is
for one person. It never ends: the point is how deep you get.

- You start with a pistol. Your hearts, armor, weapons, ammunition, grenades and gas mask go down with you, and so does [the
  friend](#a-friend) you find.
- The start gives you no hearts back here. There are medikits in every maze.
- A guard does not catch you: it takes one heart, or two if it is a colossus, and for a second nothing else can touch you. When you
  lose the last heart, it is over. What kills at one blow, like [crushers](#crushers) or [very long falls](#dangerous-falls), still does.
- After each maze you choose one improvement out of three.
- The mazes grow until depth 9, and the dangers in them, until depth 8. From depth 10 on, all the guards are [clever](#clever-guards).

| Improvement | What it does |
|---|---|
| One more heart | You can have one more from now on, up to three times |
| Cure | All your hearts are full again. With one heart left it is always one of the three |
| Armor | It takes one blow for you |
| A weapon | One that you do not have. The plasma rifle, the rocket launcher and the precision rifle, from depth 4 |
| Ammunition | Two more loads for each of your weapons |
| Grenades | Three |
| Light feet | You move 10% faster, up to three times |
| Maps | You know every maze from the start |
| A friend | Goes with you, and stuns whoever chases you |
| Gas mask | To breathe in the [toxic gas](#toxic-gas) |
| Treasure | No help, only points: 75 times the depth you are going to |

| | Points |
|---|---|
| Finishing a maze | 100 for the first one, 200 for the second, 300 for the third... |
| Beating its target time | 100 |
| Each crystal | 25 |
| Each guard brought down | The same as in [horde](#horde) |

The run is kept between mazes, so you can leave it and go on another day. If you leave in the middle of a maze, that maze starts again, with what
you had when you came in. "Finish here", in the pause menu, ends it and counts the points you have. The ten best are in "Best scores",
and you can watch and save the recording of the last maze.

The difficulty is the one you start with. Stroll would leave the mazes empty, so it is played as Calm. The rules are in
`src/core/descent.h`.

### Names and scores

As in an arcade machine, when you finish a maze the game counts your points and, if they are among the ten best of that maze, it asks
for your name and puts you in its table.

| | Points |
|---|---|
| Reaching the exit | 1000 |
| The crystals | 1000 for all of them, or the part you have taken |
| The time | 500 if you take exactly the target time; more if you are faster, up to 1000, and less if you are slower |
| Each [medal](#medals) | 500 |

In Calm it all counts half; in Stroll, a quarter; and in Nightmare, half as much again.

- A name is only a name: there are no accounts or passwords, and it has nothing to do with the user of the computer. Anyone can write any
  name, up to 16 letters. `↑` and `↓` go through the ones already in the tables, so it works with a gamepad too. If you leave it
  empty, you are `AAA`.
- The game remembers the last one. To change it before you start, choose "Name", at the bottom of the main menu.
- [Saved games](#saved-games) keep the name of who saved them. When you load one, the game goes on with that name.
- "Best scores", next to it, has the table of each maze, and one for all of them: the best score of each name in each maze of the game,
  added up.
- The stars, the best times and the levels that are open belong to everyone who plays here, not to each name.
- There are tables for the mazes of the game, the maze of the day (only the last day played) and your own levels. Random mazes give points, but
  they have no table, because each one is different. With [cheats](#cheats) there are no points.
- [Horde](#horde) has a table for each arena, and [Descent](#descent), one for all of its runs. They count their points in their own way.

They are in `scores.txt`, next to the progress, with one line for each score. How they are counted is in `src/core/score.cpp`, and the
screens, in `src/game/score_screens.cpp`.

### Difficulty

The main menu has four difficulties, for the levels of the game and for [your own](#my-levels). The mazes are the same; what changes is who is in them. In **Stroll**
there is nobody, for whoever only wants to explore; and in the other three:

| | Calm | Normal | Nightmare |
|---|---|---|---|
| How far guards see, with light | 4 cells | 5 | 7 |
| How fast they are | 15 % slower | | 15 % faster: you still outrun them, but barely |
| How long they take to react when they see you | 0.9 seconds | 0.6 | 0.3 |
| Where they shoot | where you are | where you are | where you are going |
| How long they follow you out of sight | 2.5 seconds | 2.5 | 4 |
| How far they hear a noise | | | half as far again |
| Hearts, where you can lose them | 4 | 3 | 3 |
| [Clever](#clever-guards) guards | in the last levels | in the last levels | in all of them |
| The ones you bring down | stay down | stay down | get up after 20 seconds |

- Stroll takes away guards, spiders, the colossus, [ambushes](#ambushes) and cameras, and also what is only of use against them: the dark sphere and
  the strength. Where nothing else takes hearts, the medikits and the armor go too. Everything else stays: doors, traps, water, gas, targets and the people
  to rescue. You have four hearts, and there is less time for the star, because nobody makes you wait. The tips about guards change too.
- Each difficulty has its own stars, times and [ghosts](#the-ghost). A level you finish in one is open in all of them.
- The sign at the top left says which one you are playing, unless it is Normal. You can change it whenever you want: it
  applies from the next level you start.
- In Nightmare, a ball of fire goes to where you will be if you keep on walking the same way: change direction to dodge it. They glow for as
  long as always before they shoot, so there is time.
- In some mazes there is one guard more in Nightmare, near a key, a lever, the idol or the exit: L6M09, L7M02, L7M08, L8M10, L9M01,
  L10M05 and L10M09. In your own, you [choose it guard by guard](#what-each-guard-is-like).
- In Nightmare they get up at their place, and not while you are less than three cells away from it.
  [The colossus](#the-colossus) stays down.
- [Random mazes](#random-mazes) and the maze of the day have their own difficulties. If the [file](#my-levels) of a level says which one is
  its own, it is always played in that one.

The numbers are in `src/core/skill.cpp`; who is not there in each one, and what Stroll takes away, in `planToPlay` (`src/core/blueprint.cpp`);
and where they aim, in `aimFrom` (`src/core/session.cpp`). A simulated player finishes
all the levels in the four of them.

### The levels drawn by hand

A generator makes 23 of the levels, and most of them introduce the rules. The other seventy-seven are drawn by hand, and each
one is built around one idea:

| Maze | The idea |
|---|---|
| L1M04 · Six ways | the exit is in sight, behind a wall; one of the six corridors goes around it |
| L1M06 · The well | falling is the shortcut, but the bottom is a dead end: you have to grab the ladder in time |
| L1M09 · The blackout | everything is dark, and the flashlight is at the end of the first corridor |
| L2M07 · The museum | the guard always makes the same round, and there are corners to hide in |
| L2M09 · The avenue | three streets to cross while their guards are at the far end |
| L2M10 · The shadows | in the dark the guards cannot see you, unless you turn on the flashlight |
| L3M02 · The web | the maze is a spider web, with the spider in the middle; there is always another way around it |
| L3M04 · The sewers | three manholes in a dark street lead to the sewers; behind each door, the guard loses sight of you |
| L3M05 · The manor | the guard walks around the rooms, and you walk inside the walls. The [living room](#tall-rooms) is two floors high, with [stairs](#stairs-and-ramps) to the gallery |
| L3M07 · The lookout | from the start you see the exit through two windows, but the way in is on the other side; the guard sees you through them too |
| L3M09 · The barracks | three guards sleep in the dark around the key: pass between them, or draw them out with a shot |
| L3M10 · The powder keg | one shot from the start of a dark corridor kills the guard asleep at the end and opens the way to the exit |
| L4M02 · The sentries | they do not move and they block the way: you have to lure them |
| L4M04 · The lobby | three doors in the first room; each floor brings you back to it with the next key |
| L4M05 · The control room | three levers open doors from afar, and you watch them open through the windows |
| L4M06 · The islands | four places that only the teleporters join; you see the exit from the start, and it is the last one you reach |
| L4M07 · The forge | the floor burns: straight on over the hot cells, jumping, or the long way around; two lifts go up and down |
| L4M08 · The temple | the exit is shut next to the start, and the idol that opens it is at the far end: you learn the way there, and run it back |
| L4M09 · The archive | a power for each place: the sphere, for the hall with two still guards, and the goggles, for the dark floor |
| L4M10 · The bait | the key, a crystal and the pistol each open a wall when you take them, with a guard behind |
| L5M01 · Crossfire | two shooters shut in behind an opening, at the end of the two corridors you have to walk: you go from corner to corner, between one ball and the next |
| L5M02 · The pincer | the key is at the far end and its door, next to the start; one guard chases you and two hunters wait for you on the way back |
| L5M03 · The marsh | a guard in the middle watches two streets at once, and you can only cross them unseen where the fog is thick |
| L5M04 · Good company | a single corridor with a guard in each stretch: you only get past with your [friend](#a-friend), hiding while they reload |
| L5M05 · The furnace | the floor burns almost everywhere; a [suit](#medikits-armor-and-strength) lasts 30 seconds, so you put it on when you are ready, and do not stop |
| L5M06 · The charge | three guards and ten bullets: put the armor on, take the strength last, and go in; or look for the way around |
| L5M07 · The gallery | [nails](#nail-traps) sweep two long corridors and a hall: you run right behind them, from niche to niche |
| L5M08 · Bad neighbors | a guard and a shooter in the only corridor: make the ball hit the guard, and walk past while [they fight](#when-they-fight-each-other) |
| L5M09 · The woodcutter | an [axe](#weapons), three guards and a lot of dark: you get next to each one before it reacts, or wait for it around a corner |
| L5M10 · The demolition | a [rocket launcher](#weapons): the short way is behind two [cracked walls](#barrels-and-cracked-walls), with the guardroom in between; the long way is swept by nails |
| L6M01 · The alarm | three clever guards: if one sees you, they all come, and the way to the exit is left free for whoever goes around |
| L6M03 · The mirror | both floors are the same: you learn the way downstairs, with no guards |
| L6M04 · The heist | a bit of everything, with an optional door |
| L6M05 · The hall of mirrors | two [wraiths](#wraiths) that only the mirrors and the puddles show: you look for them there before each step, and find yourself too |
| L6M06 · The cistern | two guards walk around it, and everything below is [flooded](#water): you dive for the key, which is in a room with no doors, and come up next to the exit |
| L6M07 · The wine cellar | two guards stand still in the only way: you throw [bottles](#bottles) to move the first one, and to make the second one walk past you in the dark |
| L6M08 · The gardens | a [pond](#ponds) with a well in the middle, and two guards who come when you splash. Down there, among [toxic water](#toxic-water), is the key. There are two [fountains](#fountains), and a suit |
| L6M09 · The factory | the [lamps fail](#failing-lamps) in the workshop, a row of [crushers](#crushers) leads to a lever, and its door [closes by itself](#timed-doors). Upstairs, let the guard see you from the other side of the crusher, or break a [bottle](#bottles) under it. Two [broken cables](#broken-cables) spark in the dark |
| L6M10 · The mine | an underground river that [goes round and round](#currents) links two galleries, and there are three [people to rescue](#people-to-rescue) |
| L7M01 · The prison | three [cameras](#security-cameras) and two clever guards: you go from cell to cell while they look away, find the key and take the [prisoner](#people-to-rescue) out |
| L7M02 · The laboratory | the [gas mask](#toxic-gas) is on the other side of a short cloud. Then the clouds are the way: the guards walk through them, but they can not see in there either |
| L7M03 · The train | inside, a corridor with compartments to hide in; outside, the roof: whoever is in one place cannot see you in the other. The key is in the dining car |
| L7M05 · The lighthouse | the exit is behind a window, next to the start, and its key, on the eighth floor: the stairs go around a shaft, with a guard every two floors, and you come down by falling through it |
| L7M06 · The clockwork | nobody is after you: three [levers](#levers), three [doors that close by themselves](#timed-doors), and [nails](#nail-traps) and [crushers](#crushers) in between |
| L7M08 · The pyramid | nobody on the way in; when you take the [idol](#the-idol-and-the-escape), two walls open, and you run back between the nails and the crushers, or find the secret way down |
| L7M09 · The reactor | three rings, one above the other, around the exit, which you see through four windows. It is closed from above, and one lever is under the [cameras](#security-cameras) and the other, in the [gas](#toxic-gas) |
| L7M10 · The lair | a hall with pillars, and [the colossus](#the-colossus) in front of the exit |
| L8M01 · The castle | you start [outdoors](#outdoors), in front of a closed gate: an old well leads under the moat to the dungeons, and from there you climb to the courtyard, the wall walk and the top of the highest tower |
| L8M02 · The village | eight houses, each with two doors and windows to look out of before you cross the street; footbridges go from one upper floor to another, and the lever that opens the exit is at the top of the bell tower |
| L8M03 · The cemetery | at night: hedges and [fog](#fog) between the graves, and dark catacombs that join the crypts from below. When you take one of the keys, [a grave opens](#ambushes) |
| L8M04 · The ravine | the bridge is broken, so you go down one side, cross the river and climb the other. The [shooters](#shooters-and-hunters) only see you from the ledge right across, and there are caves to hide in |
| L8M05 · The monastery | two guards walk around the cloister, always one across from the other, and you walk between them; one key is in a cell and the other upstairs, across the terrace |
| L8M06 · The tournament | a ring with stands and an audience: each weapon you take [opens the gate](#ambushes) of a rival, and the last one is [the colossus](#the-colossus) |
| L8M07 · The harbor | by the sea: the key is on the deck of a wreck, and you only get there under the water. The lever is in the office, and opens the crane that takes you aboard the galleon, where the exit is. [Ramps](#stairs-and-ramps) go down to the jetty |
| L8M08 · The mill | the farmhouse, the barn and a windmill with [millstones](#crushers) that come down; from the top you see the whole cornfield, which is the maze you cross to the exit |
| L8M09 · The ski station | an avalanche has cut the village in two, so you go over the mountain: up in the chairlift, across the [fog](#fog) of the ridge and down through a dark ice cave |
| L8M10 · The jungle ruins | the front of the pyramid is sealed, but a pool leads under it to the crypt with the key. The exit stays closed until you find the [two people](#people-to-rescue) who are lost |
| L9M01 · The bunker | the exit is in a locked hut that you see from the start, and it opens from the control room, two floors down. You get in through the ventilation, and [crawl](#crouching-and-low-passages) through the ducts, where the guards don't fit; the spider does |
| L9M02 · The building site | the stairs end on the third floor: from there on, you need the [freight lift](#freight-lifts), and [falling hurts](#dangerous-falls). The key to the crane, where the exit is, is in the office on the fourth |
| L9M03 · The oil rig | the rig stands in the sea and has no stairs down to it: you dive and come up through the pool in the middle. The key is on top of the derrick, and a [freight lift](#freight-lifts) goes up to it. [Falling](#dangerous-falls) on the deck hurts |
| L9M04 · The subway | a train at each platform: you crawl under the first and walk through the second. A lever by the way out opens the gate between the two halls, so you can go back for the crystals. Two [people](#innocent-people) are hiding on the ground floor |
| L9M05 · The amusement park | at night. A [wraith](#wraiths) lives in the house of mirrors, with the key of the ghost train; the lever is at the top of the big wheel, and a [teleporter](#teleporters) joins the two halves of the ride |
| L9M06 · The power station | [broken cables](#broken-cables) over a flooded floor: you cross right after the shock. One lever opens the control room, and the one in there, the yard you leave through |
| L9M07 · The burning tower | nobody is after you, but there is [fire](#burning-floor) on almost every floor and smoke on one. Three [people](#people-to-rescue) wait for you, and the last floor is reached only by the freight lift |
| L9M08 · The zoo | two [cages open by themselves](#ambushes) when you take what is in front of them. One key is in the reptile house, with low tunnels, and you swim across the big fish tank for the other |
| L9M09 · The silo | the galleries go around a rocket. You climb down through [gas](#toxic-gas) and ducts, and when you take the [idol](#the-idol-and-the-escape) at the bottom you have 100 seconds to get out, by the freight lift |
| L9M10 · The volcano | the end of the level: the rocket launcher is in the caves, and [the colossus](#the-colossus), down in the crater, among pillars and burning ground |
| L10M01 · The steelworks | two channels of molten metal that you cross on [platforms](#moving-platforms), while someone [flies](#flyers) over them. The [targets](#targets) that open the gates are seen through windows: one from a platform, and the other, over the yard |
| L10M02 · The cathedral | the key is in the crypt: on foot, along the aisle of a spider, or across the lake on a silent [platform](#moving-platforms). From the top of the bell tower you shoot the [target](#targets) that opens the other one. The nave is a [tall room](#tall-rooms), with a gallery around it |
| L10M03 · The haunted house | the exit shines in the attic, and nothing goes up to it. The house [opens its walls](#triggers) as you walk around it, and whoever lives there comes out when you take something: a guard, a spider and a [wraith](#wraiths) |
| L10M04 · The city museum | the [idol](#the-idol-and-the-escape) is on a [platform](#steps-and-platforms): you jump onto it. When you take it, the alarm goes off and [walls come down](#triggers) in the entrance and on the way to the stairs. There is another way out, over the roof, and you can get it ready before you touch anything |
| L10M05 · The ocean liner | the sea comes in from the bottom of the ship and [rises](#triggers), 20 seconds for each deck. The watertight doors close in front of you, so you go around, wade, and in the end swim |
| L10M06 · The flooded mine | the key is at the bottom of a mine full of water. Two pumps [make it go down](#triggers), each with its lever, and open the way to the next. When you take the key, they stop, and the water comes back |
| L10M07 · The theater | the exit is on the other side of the [stage](#steps-and-platforms), which has a step at each end. The [spotlights](#triggers) come on where you are and go off behind you, with a [shooter](#shooters-and-hunters) among the seats: [crouch behind them](#low-walls). The key is under the stage, and so is a [wraith](#wraiths). From the [balcony](#tall-rooms) you see it all. Somebody [hides](#innocent-people) at the back of the stage, and somebody else under it |
| L10M08 · The hospital | closed for years, and at night. Each thing you take turns the lights off in a part of it, and there is somebody in there. The last lever, in the basement, starts the generator: the lights flicker, and the mortuary opens. Three [people](#innocent-people) are hiding on the ground floor |
| L10M09 · The space station | [outer space](#outdoors), without gravity. A shower of meteors closes the way to the engines, so you go around on the outside, along the hull. When the pod has power there is a short way back, and somebody comes through it |
| L10M10 · The fortress | the end of the level, with a bit of everything: the gate closes behind you, a pump [empties](#triggers) the cistern where the key is, and [the colossus](#the-colossus) waits at the bottom of a pit. You leave through a [low passage](#crouching-and-low-passages) that it does not fit in, and from the other side you can flood the pit |
| L11M01 · The police station | at night. When you take the key in the chief's office, cell two opens, and [the pursuer](#the-pursuer) walks out of it. Both floors are loops, with ducts it does not fit in; the one in the evidence room opens when you take the other key |
| L11M02 · The hotel | [the pursuer](#the-pursuer) comes down in the lift when you take the key of room 207. The rooms are joined by ducts, so you do not have to use the corridors. The lever of the suite opens the garden, three floors below, and wakes up somebody else in the kitchen |

You can leave them for later: finishing the generated ones is enough to go on.

### Hotel of the dead

A campaign apart from the levels, in the main menu: seven mazes in the same hotel, one night, with nothing but [zombies](#zombies). They open one by
one, and they have their own stars, medals and scores. The hotel has the walls and the furniture of one: [rooms](#rooms) with wallpaper and carpet, a marble lobby, a kitchen, a swimming pool, a garage.

| Maze | The idea |
|---|---|
| 1 · Late arrival | the lobby, the bar, the dining room and the kitchen. There is no shotgun yet: walk around them, or finish them with the fire axe. When you take the key, the guests come down to dinner |
| 2 · Do not disturb | the corridor is blocked with furniture, and the rooms are joined by low ducts, where zombies do not fit |
| 3 · Room service | a gas leak in the kitchen, barrels that explode, and two people in the cold store who trust you to close the door |
| 4 · The boiler room | the exit is next to the start, without power. The lever that turns it on also floods the basement, which finishes whoever is down there, and turns the lights on |
| 5 · The health club | changing rooms, swimming pool, gym and tennis court. Taking the last key opens the way back through the steam bath, where nobody sees anybody |
| 6 · Valet parking | a garage with rows of cars to hide behind, and so do they; upstairs, an assembly hall where the audience gets up when you take the key from the stage |
| 7 · Check-out time | three guests to rescue from the ballroom upwards, and out through the roof |

It is a [pack](#packs) like those that you can make, only that it comes with the game, so its texts are translated and it can't be deleted. Its mazes are text files in
`packs/hotel-of-the-dead`, in this repository, and there is [a copy of them](#levels-that-come-with-the-game) to open in the editor. A simulated player finishes the seven in the four
difficulties, in `tests/hotel_tests.cpp`.

### Random mazes

You get a different one each time. You choose the difficulty:

| Difficulty | Size | What it adds | How long it takes, roughly |
|---|---|---|---|
| Easy | 4 or 5 | nothing | 1 minute |
| Medium | 5 or 6 | one guard, spider or door | 3 minutes |
| Hard | 7 | two guards or spiders, or two doors | 8 minutes |
| Extreme | 8 or 9 | three guards or spiders, or three doors | 15 minutes |

Except in the easy ones, there are also doors without a key, two or three for each guard, spider or locked door, and
from one to three secret doors. Gravity and long corridors are left to chance and, except in the easy ones, so are
the dark areas: half of the mazes have them. Where there are guards or spiders, chance also decides whether there
are no weapons, only a pistol, a shotgun too, or all nine; with weapons come [barrels that
explode](#barrels-and-cracked-walls), and one of the secret doors is a cracked wall. The times are the median of a
simulated player who does not know the maze: the shortest and the longest runs are quite far from it. Chance also
decides how many of the locked doors open with a [lever](#levers) instead of a key, how many of the levers are [timed](#timed-doors), how many doors open when you shoot a [target](#targets), whether the [lamps fail](#failing-lamps) and, except in the easy ones, how
many pairs of [teleporters](#teleporters), how many cells with a [burning floor](#burning-floor), how many [nail traps](#nail-traps) and [crushers](#crushers), whether there are [security cameras](#security-cameras) and [broken cables](#broken-cables), how many
[lifts](#lifts), [freight lifts](#freight-lifts), [moving platforms](#moving-platforms), [low passages](#crouching-and-low-passages), banks of [fog](#fog), clouds of [toxic gas](#toxic-gas), [flooded corners](#water), with or without a [current](#currents), [ponds](#ponds), [toxic ponds](#toxic-water) and [fountains](#fountains) there are, whether there are [bottles](#bottles), [grenades and smoke bombs](#grenades-and-smoke-bombs) to throw, how many of the guards are [shooters or
hunters](#shooters-and-hunters) or [fly](#flyers), whether you have to escape with the [idol](#the-idol-and-the-escape) or find some
[powers](#powers) or [medikits and the like](#medikits-armor-and-strength), and whether someone waits for you in an
[ambush](#ambushes). In the extreme ones, and in half of the hard ones, the guards are [clever](#clever-guards), in some of them [falling hurts](#dangerous-falls), and sometimes a
[friend](#a-friend) waits for you, or there are [people to rescue](#people-to-rescue) or [innocent people](#innocent-people) in hiding. With "Custom" you choose everything by hand, from size 3 to 12.

The difficulties are in `src/core/difficulty.cpp`.

### The maze of the day

One random maze for each date, the same for everybody: easy on Mondays, medium until Thursday, hard on Fridays and
Saturdays, and extreme on Sundays. You can play it as many times as you like. The game keeps your best time and counts
the days in a row you have finished it. The date is the one on your computer. It is in `src/core/daily.cpp`.

### Back to the start

If you are stuck, or you just want to go back without walking, the pause menu has "Back to the start". You keep the keys, the weapons,
the crystals and what you have explored, and the people you have rescued and your friend come with you.

- It is not a shortcut: the clock moves forward two seconds for each cell to the start, which is more than walking takes, and 15 at least. The menu
  says how many.
- As when you are caught, you lose the medal for not getting a scratch, the idol goes back to its place, and so do bottles and grenades.
- Only when you play alone. [In company](#playing-together) it would be a way out of a fight, because nobody can be hurt at the start; if somebody
  is stuck there, whoever created the game can restart the maze. In the arenas there is no start to go back to.

It is `Session::returnToStart` (`src/core/session.cpp`).

### The ghost

From the second time you play a level, a translucent explorer runs along with you: it is you, in your best run. Its clock
is yours, so if you see it ahead, you are losing. It touches nothing and nobody sees it. It is saved for the levels of the
game, your own levels and the maze of the day, not for random mazes, which never come back. Runs with cheats are not saved, and
neither are those over a quarter of an hour. If you change one of your levels, its ghost goes away. You can turn it off in
Options. How it is recorded is in `src/core/ghost.cpp`.

### Recordings

Every run is recorded as you play. When you reach the exit, "Watch the replay" shows it, and "Save the recording" keeps it
in a file; you can also save it from the pause menu, up to that point. The saved ones are in "Recordings", in the main menu.

While you watch one:

| Keyboard | Gamepad | What it does |
|---|---|---|
| `Space` | `A` | stops it and goes on; at the end, starts again |
| `←` `→` | D-pad | 10 seconds back or forward |
| `↑` `↓` | D-pad | speed, from ¼ to 8 times |
| `Tab`, `V` | `LB`, `X` | the map and the view of the walls, as when you play |
| `C` | `Y` | stops it and opens the [photo mode](#photo-mode) |
| `Esc` | `Start` | leaves |

- A recording is not a [video](#videos): like the demos of DOOM, it holds the maze and what you did at each moment, and the game plays
  it again. That is why it takes little space, and why you can watch it in another view.
- **It may stop working in later versions**: if the rules change, the same steps lead somewhere else. The game notices, stops
  it there and says so.
- The files are in the `recordings` folder, next to the progress. To share one, copy it to that folder on another
  computer. It has only been tested on one.
- Runs over an hour are not saved.

What is recorded and how it is repeated is in `src/core/recording.cpp`; the screens, in `src/game/replay_screens.cpp`.

### Videos

To show a run to someone who does not have the game, open it in "Recordings" and choose "Save as video". It makes an MP4 file, at 1920 × 1080
and 60 frames per second, with the music, the voices and the noises.

- "View", above it, says how the walls will look. You can make several videos of the same run, each with a different one.
- The videos go to the `Mesh Maze` folder, inside your Videos folder. "Open the folder" shows them.
- The game plays the run again and draws it frame by frame, without looking at the clock. So the video is smooth on any computer: a slow one only
  takes longer. On the one where it was made, a minute of play takes about half a minute.
- It always uses the best [graphics](#graphics), and the volume of the game does not change it. The volume of the music does: without music, the
  video has none.
- Meanwhile you can use other programs. `Esc` cancels it, and leaves no file behind.
- A minute takes about 90 MB.
- The keys, the tools and the bar of the recording are not in the video. The clock, the hearts and the weapons are.
- Only on Windows, which has the encoders. The "N" editions of Windows need Microsoft's Media Feature Pack; without it, the option does not appear.
- Games played with other people are not recorded, so there is no video of them. For those, Windows can record the screen: `Win + Alt + R`.

The file is written by `src/video/video_file.cpp`, with Media Foundation (H.264 and AAC); the screen is in `src/game/video_screens.cpp`.

### Photo mode

"Photo mode", in the pause menu, or `C` (`Y` on the gamepad) while you watch a [recording](#recordings). The run stops, and the camera
comes out of your eyes: you can turn round and see yourself.

| Keyboard and mouse | Gamepad | What it does |
|---|---|---|
| click | `RT` | takes the photo |
| the keys you walk with, `Space` and `Shift` | stick, `A` and `B` | move the camera |
| wheel, `Page Up` and `Page Down` | D-pad | closer or further |
| `H` | `Y` | hides the help, or shows it |
| `Tab` | `LB` | opens the folder of the photos |
| `Esc` | `Start` | goes back |

- The photo is a PNG as big as the window, without the clock, the hearts, the weapon in your hand or the help. The green trail and the ghost do not
  come out either.
- The photos go to the `Mesh Maze` folder, inside your Pictures folder, with the name of the maze and the date.
- The camera does not go through walls. In the middle of a run it goes no further than a cell and a half from you, so that it is no use for looking
  round corners; in a recording it goes wherever you want, as far as the doors let it.
- Not when you play with other people: there the game does not stop. You can't take photos of someone falling either.

The camera is in `src/core/photo_camera.cpp`; the screen, in `src/game/photo_screen.cpp`.

### Saved games

`F2`, or "Save game" in the pause menu, saves the game as it is at that moment, and `F3`, or "Load game", opens the list. The name
is automatic: the maze, the date and the time, as in `L3M05 · The manor · 2026-12-26 17:26:53`. The list also says
[who](#names-and-scores) was playing.

- There are up to ten. With ten already, the game asks which one to replace, and starts on the oldest.
- They are in order: by maze and, for the same maze, by date. The random mazes, the maze of the day and your own levels go after
  the ones of the game.
- `Del` deletes one, if you press it twice (on the gamepad, `X`).
- You can load one as many times as you want, also from the middle of another game. Finishing the maze does not delete it.
- Each one is a text file in the `saves` folder, next to the progress: `L3M05_2026-12-26T17-26-53.txt`. The date is in ISO 8601, except
  for the colons of the time, which Windows does not allow in a name; inside the file it is complete.

Besides those ten, the run you leave is saved by itself: with "Save and exit", in the pause menu, when you close the window in the
middle of it, or when you load another game. "Resume your game", in the main menu, goes on with it.

- There is only one, in `saved-game.txt`: when you leave another run, it takes the place of the first. Runs under 10 seconds are not
  kept, so you can take a look at a level without losing yours.
- When you reach the exit, it goes away.

A saved game is a [recording](#recordings) that has not finished. To go on, the game plays it again in an instant, up to where you
left it, and stays paused. If the rules have changed in a new version, the maze starts again from the beginning. Runs over an hour
cannot be saved, and neither can the tests of the editor. It is in `src/game/save_screens.cpp`.

### Playing together

Up to four people, as in DOOM, can play the same maze, each on their own computer, on the same network.

1. One of them chooses "Play together" → "Create a game", and waits.
2. The others choose "Play together" → "Join a game", and then the game, which appears with the name of whoever created it and how many
   people there are. If it does not appear, "Type the address" asks for the one that the first computer shows.
3. The person who created the game sees who has joined, and chooses the mazes, from the usual menu. All of them are open, and the random
   ones and your own levels will do too. Or, with "Mode", they change to a [deathmatch](#deathmatch) or to a [horde](#horde).

While you wait, "Exchange levels" lets each person offer up to ten of [their own](#my-levels) and keep the ones they like from the others. Choosing
one shows it before you save it. They are there until whoever offers them leaves.

You can join at any time. If they are in the middle of a maze, you enter the next one. If someone leaves, the others carry on without them;
if it is the person who created the game, it is over for everybody.

What is for everybody and what is not:

- Keys, levers, targets, doors, crystals, the idol, the map, the hint and the clock are for everybody. So is the friend, if there is one.
- Hearts, weapons, powers, the flashlight, the gas mask, bottles, grenades and smoke bombs are for each one. What you pick up is still there for the others.
- You can hurt each other, as in DOOM. A shot takes one heart, or two if it is a strong one: a shotgun up close, a rocket next to you, the
  precision rifle, the strength power. Then there is a second of truce. Whoever loses the last heart goes back to the start. Nobody can be hurt at the start, nor
  while waiting at the exit. The aim, which forgives a little with guards, does not with people: you only hit them if you point at them.
  Whoever creates the game can turn it off with "Friendly fire", where they see who has joined. Barrels hurt everybody all the same.
- If a guard catches you, only you go back to the start. The others see you [fall](#low-health-and-falling).
- The maze ends when everybody is at the same exit. Whoever gets there first waits, and nobody sees them.
- Each person has a color, the same on all the computers: green for whoever created the game, and then blue, orange and pink. It is the one
  of their clothes, of their label and of their arrow on the [map](#the-map). Your own arrow is white.
- To point at something, draw a [chalk mark](#chalk-marks) on it: the others see your name on it.
- The [label](#labels) says who they are and how far, and points at them, even behind a wall or out of view.
- The game does not stop for the pause menu or when you change windows: the others are still playing.
- There are no [cheats](#cheats), saved games, recordings, ghost or [table of scores](#names-and-scores), and it does not count for the stars
  or to open levels. Those are for one person alone.

Things to know:

- All the computers need the same version of the game. It checks this when they meet, and also that they calculate exactly the same.
- The first time you create a game, Windows may ask whether to let Mesh Maze through the firewall. Say yes. It uses UDP ports 5029, for the
  game, and 5030, to be found. The computers that join do not need it.
- Windows has separate permissions for private and public networks, and it often takes the one at home for a public one. If so, make it
  private in the Windows network settings, or the permission will be no use.
- It is made for a home network. Over the internet, UDP port 5029 of the person who creates the game has to be open in their router, and
  the others have to type the address. That has not been tested.
- To try it with one computer, open the game several times with `mesh_maze.exe --local`: then it only listens inside the computer, and the
  firewall does not ask. `--data other/progress.txt` gives each one its own name and settings.

If something does not work, or before you start, "Play together" → "Test the network". Open it on all the computers at once. It says:

- Whether this computer is connected and with which address, whether the ports are free, and whether the Windows firewall lets the game
  through. It only looks: the permission is changed in Windows.
- Which other computers it sees. It sends them ten messages per second through the same ports as the game, and shows how long they take to
  come back, normally and when it goes badly, and how many are lost in five seconds.

| What it says | When |
|---|---|
| Very good | nearly all the messages come back in 60 ms or less, and at most 3% are lost |
| With some delay | up to 200 ms, and up to 10% lost |
| Too slow | anything worse |
| It can be heard, but it doesn't answer | its messages arrive and yours do not: usually, its firewall |
| It has another version of the game | they cannot play together |

How it works. It is what the original DOOM did, and strategy games like Age of Empires: *lockstep*.

- The computers do not send each other how the maze is, only [what each person does](https://gafferongames.com/post/deterministic_lockstep/):
  walking, turning, shooting. Each one plays the whole game, and with the same orders it always comes out the same. So it takes very
  little, however many guards there are: about 2 KB per second for each person if there are two. With four, whoever created the game sends
  about 12, because everything goes through their computer.
- What you do happens a moment later, about 50 ms, which is the time it takes to reach the other computers; with three or four people and
  a wireless network, about 75. The game adjusts that margin by itself to how the network is, the same for everybody. Your view turns at once,
  because that is where you would notice.
- It goes over UDP, with the [ENet](https://github.com/lsalzman/enet) library. A lost packet does not have to be asked for again: each one
  carries everything that the other computer has not yet said it has.
- Every half a second they compare a summary of their games. If one were not the same as the others, it would leave the game and say so.

It is in `src/net`, which knows nothing about windows or menus, and the screens are in `src/game/company_screens.cpp`.

### Deathmatch

Everybody against everybody, as in DOOM. You meet as for [playing together](#playing-together), and whoever created the game changes "Mode" to
"Deathmatch" and chooses the arena, how many points it takes to win (5, 10, 15, 20 or 30) and how long it lasts (5, 10, 15 or 20 minutes, or
no limit).

- Bringing someone down is worth one point, with any weapon or with a barrel. Falling by yourself, in the fire or with your own rocket,
  takes one away. If someone has hurt you in the last five seconds, the point is theirs, even if the maze finishes the job.
- Whoever gets to the points first wins, or whoever has the most when the time runs out. If there is a tie, it goes on until it is broken.
- You have five hearts and a pistol. When you [fall](#low-health-and-falling), which here takes just over half a second, you come back in
  another place, far from the others and where they do not see you, if there is one. You leave behind the weapons you had. For two seconds
  nobody can hurt you, unless you shoot first.
- A shot takes more hearts the better the weapon, up to three, and there is hardly any truce between one shot and the next.
- What someone picks up is gone for everybody, and comes back after a while: ammunition and medikits after 20 seconds, weapons after 15, and
  powers after 45. Barrels, after 30.
- There is no exit, and no guards, keys or crystals. The map is open from the start, but it does not say where the others are. With the
  mesh you see through the walls, but not the people behind them. You can hear their steps when they are near.
- At the top right are the points and, below, who has just brought down whom, and with what.

| Arena | What it is like |
|---|---|
| The ring | one floor: a corridor around a hall with four doors and the rocket launcher in the middle |
| The rooftop | rooms below and a rooftop above, with two lifts and two ladders |
| The baths | the best things are in the pool, where you are slow, and its middle is [toxic](#toxic-water) |
| The foundry | the rocket launcher lies between two [crushers](#crushers), and there is a walkway above |
| In orbit | no gravity: they can come at you from all six sides |
| Random arena | a new one each time, in three sizes, with gravity or without |

Your [own levels](#the-level-editor) are in the list, too. The guards, keys, crystals and doors with a lock are taken out of them, and if they
have no weapons, some are put in. Everything else stays: water, fire, traps, teleporters...

None of the arenas in the table has a dead end: it would be a trap for whoever runs away. The best weapon is where you can be reached from
every side, and you come back [apart from the others and out of their sight](https://developer.valvesoftware.com/wiki/Deathmatch_Map_Design_Theory).
The points are [those of DOOM](https://doomwiki.org/wiki/Deathmatch). The rules are in `src/core/versus.h`, and the arenas in `src/core/arena.h`.

### Horde

Wave after wave of guards, and you hold out as long as you can, as in the Horde Mode that Quake got in 2021. It is played in
[the same arenas](#deathmatch), your own levels included, alone or with up to three more people:

- Alone: "Horde", in the main menu.
- In company: whoever created the game changes "Mode" to "Horde" in the waiting room.

Before you begin you choose the arena, the difficulty and how many waves you have to hold out: 3, 6, 9 or endless.

- Each wave brings more guards, and up to the fifth, a new kind: the plain ones, [shooters, hunters](#shooters-and-hunters),
  [flyers](#flyers) and [spiders](#spiders). Every third wave brings [a colossus](#the-colossus); from the twelfth, two. With more people,
  more guards come. They appear one by one, far from you and where nobody sees them, and they know where you are.
- You have five hearts and a pistol. Here a guard does not catch you: it takes one heart, or two if it is a colossus, and for a second
  nothing else can touch you.
- What you pick up comes back after a while, as in a deathmatch, and everything at the end of each wave. The plasma rifle and the
  rocket launcher are not there at first: each colossus lets one out when it falls.
- Guards drop ammunition. You can carry up to five times what each weapon comes with.
- The map shows where they all are, so that you do not spend ages looking for the last one.
- Between waves there are ten seconds to stock up.
- Whoever falls in company waits for the next wave, seeing what somebody else sees, and comes back next to those who are still standing. It
  is over when nobody is.

| | Points |
|---|---|
| A plain guard | 10 |
| A shooter or a hunter | 15 |
| A flyer | 20 |
| A spider | 25 |
| A colossus | 100 |
| Holding out a wave | 20 for the first one, 40 for the second, 60 for the third... |

If you bring down another one within three seconds, it counts double; the next one, three times, and so on up to five. The points go to whoever hurt it last.

Alone, the ten best of each arena are in "Best scores", and you can watch and save the run like [any other](#recordings). It cannot be
[left half-way](#saved-games). In company the friendly fire is up to you. Stroll would leave the arena empty, so it is played as Calm; and in
Nightmare the fallen do not get up.

The nine waves take about five minutes. In Normal, a simulated player with an ordinary aim held them out in 15 of 60 tries in "The ring", 29 in
"The rooftop", 23 in "The baths" and none in "The foundry", the hardest one. The rules are in `src/core/horde.h`.

### The level editor

It is a program of its own, `mesh_maze_editor.exe`, next to the game. You use it with mouse and keyboard. There are three ways to open it:

- Open `mesh_maze_editor.exe`: it starts with a new level.
- In the game, "My levels" → "New level", or "Edit" on an existing one. The game stays open, and its list is up to date when you go back to it.
- Drop the file of a level on the program, or on its window.

| Keys | Button | What it does |
|---|---|---|
| `Ctrl+N` | New | an empty level |
| `Ctrl+O` | Open | a level from any folder. If there is something wrong in the file, it says in which line |
| `Ctrl+S` | Save | in the same file; a new level goes to "My levels" and is named after it |
| `Ctrl+Shift+S` | | saves it in the file you choose |
| `F5` `F6` `F7` | Test, Fly | opens the game with the level as it is, saved or not. Closing the game takes you back, and testing again closes the last test |
| `F1` | ? | how to make a level, in six steps with a drawing each, and the most useful keys |
| `F11` | | full screen |

Before you lose changes that are not saved, it asks. The language, the graphics, the sound and the keys are the ones chosen in the options of the game. The
editor makes no noise, except inside the level or with the tool for sounds, and goes silent while you test.

While you edit, a copy is saved on its own every ten seconds, next to your progress (`autosave-1.txt`). If the editor or the computer goes down, the
next time you open the editor it offers to recover the level. The copy goes away when you save or close. It is in `src/editor/autosave.cpp`.

In the middle is the plan of one floor and, on the right, the level in 3D; `Tab` swaps them. The 3D is a model of the level as it will
look, cut just below the ceiling of the floor on the plan, and it changes as you draw. Every tool works on it as on the plan: you click
on the floor, next to a wall or on the rock. `V` changes it for the whole level in lines, with all its floors, where you click on the
dot of each cell. The buttons above the 3D look at it from [other sides](#views-of-the-level). A new level has three floors; with only one, the maze is 2D.

| Key | Tool | Left button | Right button |
|---|---|---|---|
| `1` | Passages | dragging opens a corridor or, with "Whole room", a room from corner to corner, with no walls or doors inside; a click next to a wall removes it or puts it back | dragging closes the corridor, or fills the room in |
| `2` | Ways up, floor | opens the way to the floor above, with a ladder, a lift, [stairs, a ramp](#stairs-and-ramps) or a [freight lift](#freight-lifts); or puts the two ends of a teleporter, one click each; or, also by dragging, makes the floor burn or fills the cell with [water](#water): up to the ceiling or up to the knees, clean or [toxic](#toxic-water); or turns the ceiling into a [crusher](#crushers) or lowers it, for a [low passage](#crouching-and-low-passages); or puts a [moving platform](#moving-platforms) over the fire or the water; or makes the room below a [tall one](#tall-rooms); or [raises the floor](#steps-and-platforms) or [lowers the ceiling](#lower-ceilings), from one step to three. With "Current", dragging makes the water [flow](#currents) that way, and a click turns it | closes the way; removes the teleporter, the fire, the water, the crusher, the low passage, the platform or the tall room, or stops the current; puts the floor or the ceiling back |
| `3` `4` | Start and exit | places or drags them; with the `4` you can also put a [secret exit](#the-secret-exit) | removes the secret exit |
| `5` | Items, barrels | a crystal, a weapon, a box of ammunition, a barrel that explodes, the idol, a power, a [medikit and the like](#medikits-armor-and-strength), a [fountain](#fountains), a [friend](#a-friend), someone to [rescue](#people-to-rescue), an [innocent person](#innocent-people), a [security camera](#security-cameras), a [gas mask](#toxic-gas) or a [broken cable](#broken-cables): the one chosen on the left, where each one has its picture; also by dragging. With the idol in the level, "Escape" changes the time to get out | removes it |
| `6` | Characters | guards: adds, selects or drags one, and chooses its round, its kind (common, spider, shooter, hunter, boss, wraith, flyer, pursuer or zombie) and [what it is like](#what-each-guard-is-like); explorers, robots and critters: adds or drags one | removes it |
| `7` | Doors, windows | near a side of the cell, or on `▲` `▼`, the door; in the middle, its key; a click on the key changes it for a lever, another one for a [timed](#timed-doors) lever, another one for a [target](#targets), and another one back. With "no key", "secret", "cracked" and "ambush", as many as you like. "Window" and "no glass" put a window, also in the outer walls; "low wall", a [low wall](#low-walls); and "nail trap", a [nail trap](#nail-traps), which shoots from that wall towards the cell you click; the dashed line shows where the nails go | removes it; where there was a secret, a cracked one or an ambush, it leaves the wall |
| `8` | Walls, outdoors | what the walls of that cell are made of, those of a [room](#rooms) included, or "Field" and "Open air", to take it [outdoors](#outdoors); also by dragging. With one of the drawings of "Ceiling", it puts [beams, arches or a vault](#shaped-ceilings) over it | makes them plain; with "Ceiling", leaves it flat |
| `9` | Objects | puts one against the wall you click next to; on one already there, changes the model | removes it |
| `0` | Light | lit, dim, dark, [flickering](#failing-lamps), [fog](#fog) or [toxic gas](#toxic-gas) of one of three colors; also by dragging. With "Flashlight", the cell where the player finds it. Lamps and sconces, as the objects: on, off or [loose](#loose-lamps) | lit; removes the fog, the gas, the flashlight or the lamp |
| `B` | Copy, paste | dragging chooses a [piece of the floor](#copying-and-pasting) | forgets it, or stops pasting |
| `N` | Sounds, music | puts a [sound](#sounds-and-music) in the cell, or moves it by dragging; with "Zone" and "Music", also by dragging, what is heard all over some cells and which music plays in them | removes it |
| `T` | Signs | opens the text of a [sign](#signs-and-notes) on the wall next to it, to write it or change it | removes it |
| `E` | Triggers | with two clicks, [something happens](#triggers) when something else does: first the cell where it goes off, and then what it acts on | removes the ones of the cell or, if there are none, the ones that act on it |
| `C` | Crooked walls | moves a corner of the grid, [and its walls with it](#crooked-walls); or makes a room round, or a zigzag straight, by dragging from one end to the other | puts the corner back |

Pressing the key of the current tool again goes to its next option: the next wall, object, door color, weapon...

- **Guards**: "Clever, as a team" makes all of them [clever](#clever-guards). Selecting one shows where it walks,
  and lets you choose whether it moves at random, stands still or follows a route. With "Route", each click adds a
  stop; at the end it starts again. "Spider" turns it into a big spider, with its little ones.
- **What each guard is like**: the buttons under its kind say whether it is clever, how it sees in the dark, how many hits it takes,
  how fast it goes and in which [difficulties](#difficulty) it is there. They start with what is usual for its kind. Each click changes to the next option, and the ones you have
  changed are lit. Point at a guard on the plan to read them all in the help line. There can be up to nine. [More about it](#what-each-guard-is-like).
- **Harmless characters**: like the objects, they are placed by themselves until you touch them; "Automatic" goes
  back. A click on one with another kind chosen changes it. There can be up to 12.
- **Objects**: until you touch them, they are placed by themselves, and follow the walls you choose. The first
  change makes them yours; "Automatic" goes back. An object that loses its wall, its floor or its ceiling
  disappears. They are in three groups: "Basic", "Outdoors" and "Rooms".
- **Big furniture**: "Car", "Big furniture" and "Machine" fill their cell. One click closes the cell and puts it there; another one changes the model, and
  one near another side turns it that way. The right button takes it away and opens the cell again. They need gravity. "Counter" goes on a [low wall](#low-walls),
  and takes its place: a net, a counter or a row of seats.
- **Lamps**: a lit lamp or sconce in a dark cell lights it, and a little the ones next to it. Lamps hang from the
  ceiling and sewer covers go in the floor, wherever you click; the rest go on the wall you click next to.
- **Outdoors**: with the `8`, paint the ground of "Field" and open passages in it; the cells you leave closed are woods. Then the roofs and
  bridges, of "Open air". There is more about it in [its own section](#outdoors).
- **Light**: dark cells have a black square inside, dim ones a gray one, and flickering ones stripes. Without a flashlight in the level,
  the player carries one from the start.
- **Floors**: the wheel, `Page Up` and `Page Down`, or the numbers on the left. If you change floor while
  dragging a corridor, the corridor goes up or down.
- **3D**: dragging with the middle button turns it and, with `Shift`, moves it; dragging the background with the left one turns it too. The
  arrows turn it, `W` `A` `S` `D` move it, the wheel zooms and `Home` puts it back as it was. A click with the middle button, or `F`, on a
  cell of the plan or of the 3D takes the view there. It isn't a double click because the left button edits: clicking again on a key, for
  instance, changes it for a lever. In the model seen from above, low and shaped ceilings are left
  out, because they would hide what is below. In lines, the floor shown on the plan is bright and the others are dimmed.
  To look at it from the top, the front or the side, see [Views of the level](#views-of-the-level).
- **Way out**: the "Way out · 32 steps" button draws it, passing by any keys it needs and anyone to rescue. You can see at a
  glance whether the crystals are off the path and the guards are on it.
- **Test**: `F5` plays the level from the start and `F6`, from the cell under the mouse. `F7` flies through it by itself, with
  the [guided flight](#cheats): a quick way to see that it can be finished. In the game, `F5` closes it and goes back to the editor. You can
  also leave it open and go on editing in the other window. A test doesn't count for your progress. It starts in the
  [difficulty](#difficulty) of the main menu; to try another one, press `Esc`.
- **From inside**: `F8` puts you in the cell under the mouse, to [edit it from there](#editing-from-inside).
- **Problems**: the bottom line says whether the level can be finished and what is missing or left over. Click on it to see where. `F3` lists
  every problem on the right: a click takes you to it and, when something just has to go, "Remove" takes it away. An unfinished level can be
  saved, but not played.
- **Find**: below the problems, the same list has everything there is in the level: doors, keys, guards, crystals... A click takes you to the
  first one, and another click, to the next.
- `Ctrl+Z` and `Ctrl+Y` undo and redo up to 200 steps.
- "Random passages" makes a new maze without touching the rest: a good starting point.

#### Copying and pasting

With the `B` tool, drag to choose a rectangle of the floor. `Ctrl+C` copies it, `Ctrl+X` cuts it and `Del` empties it.

After `Ctrl+V`, the piece goes with the mouse, and the plan already shows how it would look. Each click leaves a copy; `R` turns it a quarter
and `M` mirrors it. The right button or `Esc` stop pasting.

- It takes the passages, doors without key, windows, nail traps, walls, light, fog, gas, water, fire, crushers, crystals and the rest of the
  items. Objects and harmless characters too, once they are yours ("Automatic" is off).
- There are things it never takes, because there is only one of each or they are counted: the start, the exits, the colored doors and their
  keys, teleporters, guards, the flashlight, the idol and the friend. Pasting on top of them leaves them where they are. The ways up don't
  go either.
- The passages that lead out of the piece are not copied, and those around the place where you paste it don't change. What falls outside the
  level is lost.
- Emptying a room also puts its [crooked corners](#crooked-walls) back in their place, unless another wall uses them.
- You can paste in another level: after copying, open it in the same window.

It is in `src/editor/block.cpp`.

#### Editing from inside

`F8` goes into the level, at the cell under the mouse, and goes back to the plan where you are. You fly through the walls with the keys of
the game, twice as fast, and nobody moves.

- The tools are the same, with the same numbers; the wheel goes through their options. They work on what is under the cross, which has a
  frame around it: a wall for doors, windows, nail traps, objects and lamps, and a whole cell for the rest. To choose a cell, look at its
  floor.
- With "Passages", a click opens the wall, the floor or the ceiling in front of you, and the right button puts a wall on that side of your
  own cell.
- `F` turns on a flashlight, `V` changes how the walls look, `Ctrl+Z` undoes, and `F6` tests the level from where you are.
- Copying and pasting, and doors on a way up, are only on the plan.

The ray that finds what you point at is `spotAhead` (`src/editor/editor.cpp`); the rest is in `src/editor/editor_screen.cpp`.

#### Sounds and music

With the `N` tool you decide what is heard in your level. Whatever you choose on the left, you hear it for a moment.

- **Music of the level**: heavy, thrash or doom metal, calm music or silence, and which of the nine songs of that style, with the `♪` button. With
  "The player's", each one hears the style chosen in the options. "Options" → "Sound" → "Music chosen by each level" → "No" always leaves the player's.
- **Sound**: wind, rain, thunder, waves, dripping, a machine, a clock, a bell, birds or crickets, in one cell. It comes along the corridors, from
  its side and louder the closer you are, up to 4, 8 or 16 steps away: the plan shows from where it is heard. It can sound always, or only now
  and then. There can be up to 40, one per cell, and they take no room: the cell can have anything else in it.
- **Zone**: one of those sounds all over the cells you paint, the same everywhere: the rain of a courtyard, the crickets of a field.
- **Music**: another music, or silence, in the cells you paint. The song changes a moment after going in, so walking along the edge does not make
  it jump.

None of this changes the game: the guards don't hear it, and the records of the level are kept. There are no music files of your own, so that a level
is still a short text that you can paste in a message. Some of [the levels drawn by hand](#the-levels-drawn-by-hand) have their own sounds: the bell
of the village, the waves of the harbor, the birds around the castle.

#### Signs and notes

With the `T` tool, click next to a wall and write: a wooden sign, a note pinned to it or a metal plaque. `Enter` leaves it there and `Esc`, as it was;
clicking on one opens it again, and with nothing written it is removed. It takes the place of the object there was on that wall. Outdoors, where there
is no wall, it goes on a post.

In the game, what it says appears on the screen while you stand in front of it. Up to 40 signs, of 160 letters each. Like the
[sounds](#sounds-and-music), they don't change the records of the level. Some of [the levels drawn by hand](#the-levels-drawn-by-hand) have one too.

#### Triggers

With the `E` tool, something happens when something else does, as in the editors of DOOM and Quake. On the left you choose both things; then you
click the cell where it goes off and, after it, what it acts on.

| When... | |
| --- | --- |
| Someone steps here | a player goes into the cell. In the cell of the start, on beginning to walk |
| Something is taken | a player takes what is in the cell: a crystal, a key, a weapon, the idol, a trapped person... or pulls its lever, or hits its target |
| The guard falls | the guard who starts in the cell is brought down |

| ...this happens | |
| --- | --- |
| A wall opens | a wall like the ones of the [ambushes](#ambushes). Click next to it: if it is a plain wall, it becomes one of these |
| A wall closes | a wall comes down in an open gap and shuts it. Click next to the gap. Between those that open and those that close, up to 6 |
| The water rises | it floods the level from the lowest floor it can fall to, up to the floor of the cell you click. On the left you choose how long each floor takes, from 5 to 60 seconds |
| The water goes down | all the water joined to the cell you click goes away, from the highest floor down to that one. You choose the seconds for each floor here too |
| The light changes | in the cell you click and the ones of its floor joined to it, up to a door or to another light. On the left you choose if it goes on, dim or off, or if it starts to fail |
| A guard comes | the guard who starts in that cell is not there until then, and goes to where the player is. It doesn't come out on top of anybody |
| A sound | one of the [sounds](#sounds-and-music), once, loud enough to be heard from anywhere |
| A message | a text of up to 160 letters, on the screen of everybody. You write it after the first click |

The threads between the cells only show with this tool. Nothing of it is seen in the game. Each trigger goes off only once in each game, except as
said below, and there can be up to 40. When you move a guard or a key, its triggers go along.

- The way to the exit can go through a wall that opens like this: the hint, the arrows and the test flight know where to go first. The editor warns if
  the cell of its trigger can't be reached. A wall that waits for a guard to fall can't be in the only way, since you may not be able to bring it down.
- A wall that closes never traps anybody: it waits while someone is under it, and it doesn't come down at all if that would leave a player without a
  way out. The editor warns if it would never come down.
- The water that rises is a [pond](#ponds) at first, and you wade through it. When it gets to your eyes you have to
  [swim](#water), with your air running out. It carries away the guards it catches, puts out the fire and takes the gas and the fog. It
  goes under the doors, but not out to the open air, nor where there is a lift or a platform. The editor colors where it will get to.
- The water that goes down is the one that was there from the beginning. The hint takes you to the pump before it makes you swim. What was at the
  bottom can be reached on foot, also by the guards. If one was waiting under the water, it comes out when its cell is dry.
- When the light changes, its lamps go on or off with it, and so does how far the guards see you. To make a light follow the players, put several
  patches in a row, each with a light a bit different from the one beside it, and turn on one and turn off the one before.
- When someone goes back to the start, the water drains, the walls that closed rise again, and their triggers wait once more. What was pumped
  out doesn't come back, nor do the lights change again.
- In Stroll there are no guards, and the triggers about them go away. A wall that only a guard would open is left open.
- [The colossus](#the-colossus) can be the one who comes: the exit is open until then, and closes until it falls.
- When you copy a piece of the level, its triggers go with it if both cells are in it; the ones about guards don't, as the guards are not copied.
- In a match against each other there are no triggers.
- Sounds and messages don't change the records of the level; walls, water and guards do.

Some of [the levels drawn by hand](#the-levels-drawn-by-hand) have one: a bell rings when you take a key, or a storm breaks. L10M03 is made with them from beginning to end: open it as text to see how. In L10M04 they close walls, and in L10M05, they also make the water rise. In L10M06 they pump it out, and in L10M07, they move the spotlights. In L10M08 the lights go out behind you, and in L10M10 the water goes down in one place and up in another. In L11M01 and L11M02 they let somebody out. What a trigger is, is in `src/core/trigger.h`,
and what it does in the game, in `fire` and `stepTriggers` (`src/core/session.cpp`).

### Views of the level

The buttons above the 3D, large or small, choose where you look from:

| Button | What you see | Good for |
|---|---|---|
| 3D | the whole level, from one side; you turn it as you like | seeing how it is turning out |
| Top | one floor from above, flat, like the plan of a house but with everything in it | rooms, furniture, proportions |
| Front | the level cut along a row, seen from the south | what the plan can't show: how the floors fit together, ladders, stairs, tall rooms, ceilings |
| Side | the same, cut along a column and seen from the east | the same |
| First person | the level from inside, as when you play, starting where the 3D is centered | whether it is dark, narrow or easy to get lost in |

- **Cuts**: "Front" and "Side" have two more buttons, `−` and `+`, to go from row to row. A golden band on the plan shows where the cut is and which way you look. `F`, or a
  click with the middle button, on a cell of the plan takes the cut there. The cut hides what is in front of it.
- **Editing**: every tool works on them too. Only the one for bent walls is left out of the cuts, because it needs to see the corners from above. In a cut, the edges of a cell are its walls, its floor and its ceiling.
- **Turning** "Top" goes back to the 3D. The cuts can be turned a little, without losing them.
- **"Click: zoom in"**: with this box ticked, a click on the 3D gets closer to that point, the right button moves away and dragging turns it. Nothing is edited there, so
  it is also the easy way with a touchpad. On the plan you keep editing. The editor remembers it.

The camera is in `src/editor/level_camera.cpp`.

### My levels

Each level of your own is a text file in `%APPDATA%\Mesh Maze\levels`. The first time, there is an example. If
you like a random maze, you can save it there from the pause menu or when you finish it. They are played in the
[difficulty](#difficulty) of the main menu, and have their own records in each one.

They are not in the folder of the game because a new version comes with a new folder, and they would stay behind in the old one. The levels that come with the game are there, in
[`levels`](#levels-that-come-with-the-game): those marked "Extra" are listed here after yours, and can't be deleted.

To share them there are four ways:

- **As a message.** "Copy as text", or `Ctrl+C`, on the screen of the level, copies it as one line of letters and digits, from
  `[MESH-MAZE:` to `]`, to paste in a chat or an e-mail. The longest of the campaign takes about 2,200 letters. The other person copies the
  message, with whatever there is around it, and chooses "Paste a level" in "My levels", or `Ctrl+V` in any menu outside a maze.
- **As a file.** Send the file of the level ("Open the folder" shows it). The other person drops it on the window of the game, also
  in any menu outside a maze. Several can go at once.
- **Playing together.** Whoever is a guest can save the maze that they are playing, from the pause menu or at the end.
- **Exchanging them** with the people who are waiting to [play together](#playing-together).

What arrives from outside is always shown first: its plan, who made it and whether it can be finished. Nothing is saved until you say so, and
it never replaces a level of yours: if there is another with the same name, its file gets a number. A level is only text, with no programs or
pictures inside, and the game rejects what it does not understand or what is too big.

#### Packs

A pack is several mazes in a single file, in order, with a title and the name of who made it: a campaign of your own, like the WADs of DOOM.

- **Make one**: "My levels" → "New pack". Type the title and choose the mazes, in the order in which they are played; choosing one again takes it out. A pack can
  have up to 100. It keeps its own copy of them: if you change one afterwards in "My levels", "Change the pack" takes the new one, and you only have to save.
- **Play it**: its mazes open one by one, as in the campaign, and at the end of each one you go on to the next. They have their stars, best times, ghosts and scores, and you can
  save the game half-way. The maze that you are playing can be kept in "My levels", from the pause menu, to change it.
- **Share it**: send its file, which is with those of the levels. The other person drops it on the window. When you [play together](#playing-together), whoever
  creates the game can choose one, and all go from maze to maze.

The file is a normal ZIP, with a text file for each maze, played in order of name (`2 patio` goes before `10 tower`), and `pack.txt`, with the `title:` and the `author:`. You can open it, or make one, with the
file explorer: a ZIP with nothing but levels is good too. If one of its mazes can't be read or finished, the game says which and why, and doesn't keep the pack. Nothing is taken
out of it to the disk. It is in `src/core/level_pack.cpp` and `src/core/zip_file.cpp`, and the screens, in `src/game/pack_screens.cpp`.

#### Later on

**Not done yet**: "Web gallery" is in "My levels", but switched off, as a reminder. The idea is a list of levels by other people that you
can look through from the game, to see their plan and keep them, as in "Paste a level". The simplest way is a folder of level files
in a public repository, with no server or accounts of our own; new ones would be looked at before they go in.

#### The file of a level

When you save a level in the editor, it keeps [your name](#names-and-scores) on the `author:` line. If someone else made it, theirs stays.

The text of a message is that of the file without its comments, compressed and in base64. It is in `src/core/level_code.cpp`, and the screens,
in `src/game/level_screens.cpp` and `src/game/exchange_screens.cpp`.

The file is a drawing, floor by floor, and you can also change it with any text editor. It is always in
English, whatever the language of the game, so that it can be shared:

```
mesh-maze 1
name: Two floors
author: Ana
gravity: yes
guard 1: route 3,2,1 1,2,1

floor 1
+---+---+---+
|S   a   ^  |
+   +---+---+
|          *|
+---+---+---+

floor 2
+---+---+---+
|  1        |
+-A-+---+---+
|          E|
+---+---+---+
```

- `S` start, `E` exit, `e` a [secret exit](#the-secret-exit), `*` crystal, `1` `2` `3` guards, `F` flashlight (without it, you carry one from the start).
- `P` a pistol, `G` a shotgun, `X` an axe, `Z` a plasma rifle, `J` a rocket launcher, `!` a box of ammunition for all of them
  and `O` a barrel that explodes.
- `R` the [idol](#the-idol-and-the-escape), only one, and `escape: 40`, a line above the drawing: the seconds to get out with it. Without that
  line, the game works them out from the distance.
- `I` invisibility, `N` night vision and `M` a map of the level: the [powers](#powers).
- `K` a medikit, `H` an extra heart, `V` an armor, `U` a protective suit and `Q` strength: [what helps you](#medikits-armor-and-strength).
- `p` two pistols, one in each hand, `n` a [knife](#the-knife), `g` a double shotgun, `r` a [precision rifle](#the-precision-rifle).
- `T` two [bottles](#bottles) to throw, `o` two [grenades](#grenades-and-smoke-bombs) and `s` two smoke bombs.
- `W` a [fountain](#fountains). It hangs on one of the walls of its cell, so it needs one that is whole, and it cannot be under water.
- `@` a [friend](#a-friend), only one. And `Y` each person to [rescue](#people-to-rescue).
- `i` an [innocent person](#innocent-people) in hiding. With no guards in the level, nobody looks for them, and the editor tells you.
- `w` a [security camera](#security-cameras). It hangs from the ceiling, so there can be no hatch above it, and it needs a corridor to look along.
- `m` a [gas mask](#toxic-gas). If there is gas and no mask in the drawing, you carry one from the start.
- `k` a [broken cable](#broken-cables). It hangs from the ceiling, like the camera. Over a pond, it gives the shock to all its water.
- `a` `b` `c` are the keys, and `A` `B` `C`, their doors: violet, orange and white. A door goes in the gap of
  a wall, or in place of `^` if it is in a hatch.
- `levers: a c`, a line above the drawing: those keys are [levers](#levers). `timed: c`: and that one is [timed](#timed-doors).
  `targets: a`: and that one is a [target](#targets).
- `platform: 3,1,2 6,1,2`, one line for each [moving platform](#moving-platforms): the two ends of its way (column, floor and row,
  counting from 1), in a straight line and all of it over burning floor or a pond.
- `x` `y` `z`: [teleporters](#teleporters), each one drawn twice. With gravity, they need a floor under them.
- `D`: a door without a key, in the same places as the others.
- `?`: a secret door, in the gap of a wall. The exit and the keys must be reachable without it.
- `%`: a cracked wall. The same goes for it, and it needs a rocket launcher or grenades in the level, or a barrel in
  one of the two cells it separates or in the next one.
- `&`: an [ambush](#ambushes), also in the gap of a wall. The nearest thing to take opens it, or its [trigger](#triggers) if it has one; put a guard behind.
- `_`: a [low wall](#low-walls), in place of a wall: `+-_-+`, or `_` instead of `|`.
- `=`: a window, and `:`, one without glass, in place of a wall: `+-=-+`, or `=` instead of `|`. In the outer walls they show
  the landscape.
- `<` `>` `v`, and `^` in the gap of a wall: a [nail trap](#nail-traps), and the way it shoots. In the outer walls, inwards.
- `^`, inside a cell: there is a way to the floor above; `L`, the same, but with a [lift](#lifts), which needs a floor under it; and `h`,
  with the shaft of a [freight lift](#freight-lifts), all one if there are several in a row. They go only on
  the lower floor.
- Each cell is three letters wide; the order inside it does not matter.
- A guard is `random`, `still` or on a `route` through some stops: column, floor and row, counting from 1. For a big
  spider, write `spider 1:` instead of `guard 1:`; its little ones come by themselves. And `shooter 1:` or `hunter 1:`
  for one that [shoots or cuts you off](#shooters-and-hunters), `boss 1:` for [the colossus](#the-colossus), `wraith 1:` for
  one that [only the mirrors show](#wraiths), `flyer 1:` for [one that flies](#flyers), `pursuer 1:` for [one that nothing brings down](#the-pursuer) and `zombie 1:` for
  [one that gets up again](#zombies).
  Only the flyers can have stops in the shaft of a freight lift.
- After that, on the same line, [what makes it different](#what-each-guard-is-like) from the rest of its kind, if anything: `clever` or
  `simple`; `plain-eyes`, `flashlight` or `night-eyes`; `weak` or `tough`; `slow` or `fast`. And if it is not in every
  [difficulty](#difficulty), `from-normal` or `only-nightmare`. For example, `guard 1: random night-eyes tough only-nightmare`.
- Optional lines: `author:`, who made it; `tip:`, the tip shown at the start; `seed:`, which decides the cracks, the objects, the harmless
  characters and the random walks; and one `walls 1` block per floor, with one letter per cell: `B` brick, `S`
  stone, `M` metal, `W` wood, `T` tile, `C` castle and `.` plain; for a [room](#rooms), `H` hotel, `L` marble, `K` kitchen, `P` swimming pool, `G` garage and `Y` gym; and, [outdoors](#outdoors), `F` field and `A` open air.
- `land: coast`, `farm`, `jungle`, `snow` or `space` changes the [landscape](#outdoors). Without it, it is a meadow.
- For the dark, a `lights 1` block per floor, also with one letter per cell: `.` lit, `-` dim, `x` dark and
  `~` where [the lamps fail](#failing-lamps). The floors without it are lit.
- For the [burning floor](#burning-floor), a `ground 1` block per floor: `~` burns and `.` does not.
- `falls: yes` makes [falling](#dangerous-falls) from three floors or more hurt.
- `clever: yes` makes the guards [clever](#clever-guards), and `skill: stroll`, `skill: calm` or `skill: nightmare`
  changes the [difficulty](#difficulty).
- For the [fog](#fog), a `fog 1` block per floor: `~` is foggy and `.` is not. And for the [water](#water), a `water 1` block:
  `~` is flooded up to the ceiling and `-` is a [pond](#ponds); and if it is [toxic](#toxic-water), `X` and `x`.
- For the [toxic gas](#toxic-gas), a `gas 1` block per floor: `g` is green, `y` is yellow, `v` is violet and `.` is clean air.
- For the [currents](#currents), a `current 1` block per floor: `>`, `<`, `^` and `v` are where the water flows as you look at the
  drawing, `u` is up, `d` is down and `.` is still.
- For the [crushers](#crushers), the [low passages](#crouching-and-low-passages) and the [tall rooms](#tall-rooms), a `ceiling 1` block per
  floor: `v` is a crusher, `n` is low, `h` is the upper part of a tall room and `.` is none of them.
- For the [stairs](#stairs-and-ramps), a `stairs 1` block per floor, and for the ramps, a `ramps 1` one: `>`, `<`, `^` and `v` are where they go up as you look at the drawing, and `.` is
  none. In the drawing of the floors, that cell has its `^` too.
- For the [raised floors](#steps-and-platforms), a `raised 1` block per floor, with the steps each one goes up: `1`, `2` or `3`, and `.` is none. For the
  [lower ceilings](#lower-ceilings), a `lowered 1` one, with the steps each one comes down.
- For the [shaped ceilings](#shaped-ceilings), a `vaults 1` block per floor: `b` has beams, `a` arches, `v` is a vault and `.` is flat.
- For the [crooked walls](#crooked-walls), a single `corners` block for all the floors, with a row for each line of the grid and two letters for each corner: how far it is
  to the east and to the south, from `a` (0.3 cells the other way) to `y`. `m` is in its place, and `..` has not moved.
- To place the objects yourself, an `objects` block with one per line: `picture 3,1,2 north 5` is the kind, the
  cell (column, floor and row), the wall and, if you want, the model. The kinds are `barrel`, `crate`, `plant`,
  `vine`, `vase`, `shelf`, `picture`, `mirror`, `tree`, `bush`, `banner`, `armor`, `hay`, `bed`, `statue`, `snowman`, `prow`, `sails`, `outlet` (a drainpipe) and `sconce`; for a [room](#rooms), `sofa`, `cabinet`, `curtain`, `cooker`, `rack`, `barrier`, `car`, `furniture` and `machine`; and, with `down` and `up` instead of a
  wall, `drain` (a sewer cover), `puddle`, `rug`, `marking`, `tombstone`, `mast` and `lamp`. Models 1 to 3 of `sconce` and `lamp` are lit, 4 to 6 are off, and 7 to 9 are [loose](#loose-lamps). An
  empty block means no objects; without the block, they are placed by themselves.
- For the [sounds](#sounds-and-music), a `sounds` block with one per line: `bell 3,1,2 16 sometimes` is the kind, the cell, from how many steps it is
  heard (up to 40) and, if it only sounds now and then, `sometimes`. The kinds are `wind`, `rain`, `thunder`, `waves`, `dripping`, `machine`,
  `clock`, `bell`, `birds` and `crickets`. For those of a zone, an `ambience 1` block per floor, with one letter per cell: `w` wind, `r` rain,
  `t` thunder, `v` waves, `d` dripping, `m` machine, `k` clock, `b` bell, `i` birds, `c` crickets and `.` nothing.
- For the [signs](#signs-and-notes), a `signs` block with one per line: `board 3,1,2 north Beware of the spider` is the kind (`board`, `note` or
  `plaque`), the cell, the wall and what it says.
- For the [triggers](#triggers), a `triggers` block with one per line: when (`step`, `take` or `fall`) and in which cell, and then what happens:
  `step 3,1,2 open 5,1,2 north`, `take 3,1,2 appear 5,1,4`, `fall 3,1,2 sound 5,1,4 bell` or `step 3,1,2 say Run!`. Also
  `take 3,1,2 close 5,1,2 north`, and `step 3,1,2 flood 5,4,2 20`, which floods up to that cell with 20 seconds for each floor;
  `take 3,1,2 drain 5,1,2 20`, which empties down to that one, and `step 3,1,2 light 5,1,2 off`, or `on`, `dim` or `failing`.
- `music: doom 3`, a line above the drawing, is the [music](#sounds-and-music) of the level: `heavy`, `thrash`, `doom`, `calm` or `silence` and, if you
  want, which song. For another one in some cells, a `music 1` block per floor: `h`, `t`, `d`, `c`, `s`, and `.` for the one of the level.
- To place the harmless characters yourself, a `characters` block with one per line: `robot 3,1,2` is the kind and the
  cell. The kinds are `explorer`, `robot` and `critter`. As with the objects, an empty block means none.
- The drawing sets the size: from 2 to 24 cells wide and deep and up to 12 floors, with 2000 cells in all.
  With a single floor it is a 2D maze.

If something is written wrong, the game says what and on which line. It also warns you if the level cannot be
finished.

The record of a level of your own goes with its content: if you change the level, it starts from zero; if you
only change its name, its author, its tip, its signs, its messages or what is heard in it, it does not.

### Darkness and the flashlight

Some corridors are dim, and others have no light at all: you only see what is right next to you and what shines
by itself, like the exit, the crystals, the keys and the guards. They are in L1M09, L2M02, L2M08, L2M10, L3M02, L3M04, L3M05, L3M09,
L3M10, from L4M07 to L4M09, L5M09, from L6M06 to L6M08, from L6M10 to L7M03, from L7M05 to L7M09, in L8M01, L8M03, L8M04, L8M09, L9M01, L9M04, L9M05, L9M08, L9M09, L10M03, L10M04 and from L10M06 to L11M02, and in some random mazes. In "Custom" you choose: "Light: Dark zones" or "Nowhere".

- The flashlight (`F`) lights where you look. It has no battery: use it as much as you like.
- In L1M09 you have to find it first. In the rest you always carry it.
- It has a price: with it on, guards see you from as far as in the light, 5 cells. With it off, they see you from
  3 cells in dim light and from only 1 in the dark. When you are in the dark with it off, a sign above the tool
  bar says "hidden".
- With it off, most guards [grope their way](#what-each-guard-is-like) in the dark: slowly, and stopping at each step.
- [In company](#playing-together), the beam of the others is seen from the side, like that of the hunters: that is how you know where they look.
- Some see more than that. [Hunters](#shooters-and-hunters) carry a flashlight, and [wraiths](#wraiths) and [flyers](#flyers) see in
  the dark. If there is one of these last two in the level, the sign says so. [What each guard is like](#what-each-guard-is-like) explains it.
- In L3M04, and in your own levels, there are lamps in the dark areas. Under one, guards see you as in the light.
- The map also shows the dark areas, dimmer.

How bright each kind of cell is, and how far guards see in it, is in `src/core/light.cpp`.

### Failing lamps

As in DOOM, in some places the lights go on and off. They are in L6M09, L7M05, L10M05, L10M09, L11M01 and L11M02, once you start its pump in L10M06 and its generator in L10M08, and in some random mazes; in "Custom", with "Light: Flickering".

- All of them go out at once, stay out for a couple of seconds, and glow weakly for a moment before they come back: that is
  your warning.
- The rhythm never changes. With the light on, guards see you from as far as always; with it off, only from 1 cell.
  So wait for the dark, and cross.
- You hear them hum, and a clunk when they go on and off.
- The flashlight lights your way when they go out, but then the guards see you.
- On the map, those cells have stripes.

The rhythm is in `src/core/light.h`, and `stepLights` (`src/core/session.cpp`) follows it.

### Loose lamps

Some lamps and sconces have a bad contact: they burn steadily for a while, then flicker, and now and then they stay out for a couple of
seconds. One out of four, in the mazes that place their own, and a few in the drawn ones.

- Each one has its own rhythm, and lights its cell and a little of the next ones.
- They are only there for the mood. **For the guards the lamp is on**: they see you as far as always.
- None goes out more than three times in a second, and with [soft flashes](#graphics) they only brighten and dim slowly.
- Close by, you hear their hum come and go.

Their rhythm is `loosePowerAt` (`src/core/light.cpp`); how they light the walls, `looseLight` (`src/render/shaders.h`).

### Fog

Some corridors are full of fog. It is in L5M03, from L7M03 to L7M05 and in L8M03, L8M09, L9M07 and L10M08, and in random mazes, in banks of a few cells.

- Nobody sees far through it, neither you nor the guards: with fog anywhere between you, they only see you from 2
  cells. Inside it, a sign above the tool bar says "hidden".
- The flashlight does not help, and does not give you away either: the light stays in the fog.
- You can tell that a guard is near by the red glow around it.
- The map only learns what you can make out, so in the fog it draws itself more slowly.

Where it goes in random mazes, and how far guards see through it, is in `src/core/fog.cpp` and `fog.h`; how it is drawn,
in `getFog` and, for the simple one of the [graphics options](#graphics), `getPlainFog` (`src/render/shaders.h`).

### Toxic gas

Some corridors are full of toxic gas: green, yellow or violet. It is in L7M02, L7M04, L7M09, L9M09, L10M08 and L10M09 and in random mazes, in up to four
clouds of a few cells. The three colors do the same.

- Without a mask, you cough and lose a heart every 1.6 seconds. Two cells in a row, or three when you fly, can be crossed without a scratch
  if you do not stop; more can not. The edges of the screen take the color of the gas while it chokes you.
- It also makes you dizzy: the view tilts and ripples, you see double and the music sounds muffled. The more you breathe, the worse it gets,
  and once you are out it takes up to six seconds to pass. It is only what you see: you walk and aim just the same, and the middle of
  the view, where you aim, stays still. If the movement bothers you, turn off "Sway when dizzy" in [Graphics](#graphics).
- With the **gas mask** on, it does nothing to you. In some levels you have to find it, and in the others you carry it from the
  start, like the flashlight. Once you have it, it does not wear out.
- The price is that you see worse: only through its two round glasses, with dark edges, scratches and your breath misting them over. You also
  hear yourself breathe. So take it off when you are out of the gas: the game reminds you the first time.
- The [protective suit](#medikits-armor-and-strength) also keeps the gas out, and does not get in the way of your eyes.
- It hides you like the [fog](#fog), and hides the guards from you. They do not mind breathing it.
- It glows a little, so you also see it in the dark, and on the map its cells have its color. You hear it hiss from a few cells away.
- In your own levels, the editor warns you if there is too much of it in a row and no mask before it.

How much you can take, and where it goes in random mazes, is in `src/core/gas.h` and `gas.cpp`; it is drawn by `getFog`, what you see from
inside the mask, in `src/game/mask_view.cpp`, and the dizziness, by `kScreenFragment` (`src/render/shaders.h`).

### Water

Some corridors are flooded up to the ceiling. They are in L6M06, L6M08, L6M10, L7M07, L8M07, L8M10, L9M03, L9M08, L10M05, where the water [rises](#triggers), and L10M06 and L10M10, where it also [goes down](#triggers), and in random mazes, in corners that you enter only from
above (up to 3, or 4 with "Custom").

- In the water you swim where you look, up and down too, with gravity and without it: you weigh nothing and go slower than
  walking. `Space` and `Shift` take you straight to a hatch, even if you are not quite under it.
- Your air lasts 15 seconds, and a bar shows how much is left. After that you lose a heart every two seconds. Out of the water
  you get it all back in two seconds.
- Guards do not go in, do not see you down there and do not hear you: diving is a way to lose them. The little spiders let go of you.
- With a [protective suit](#medikits-armor-and-strength) you can breathe.
- Your [friend](#a-friend) dives with you. Explorers, robots and critters stay dry.
- In your own levels, the editor warns you if the water would run out through a side or through the floor, or if there is too much
  of it in a row. Without gravity it stays where you put it.

The rules are in `src/core/water.h` and `water.cpp`, and `swim` and `breathe` (`src/core/session.cpp`); how it is drawn, in the
same place as the fog.

### Currents

In some flooded corridors the water flows, and carries you along even if you do nothing: the river in L6M10, for example, or in L7M07 and L8M10. In random mazes, some of the flooded corners
have a current; with "Custom" you choose how many.

- Streaks of foam show where it goes, and on the map there are arrows. You hear it rush from up to five steps away, also from
  outside.
- With it you go more than half as fast again. Against it you do move forward, but at less than half your pace, so **count your
  air before you go in**: the way back is the long one, or the way in.
- The hint, the arrow and the guided flight look for the easiest way: they go round if that is less effort than swimming against it.
- Your [friend](#a-friend) swims well enough not to be dragged away.
- In your own levels, the editor counts the corridors against the current as longer when it warns you about the air.

Its strength is `kCurrentPace` (`src/core/water.h`); where it pushes, `pushAt` (`src/core/water.cpp`); and what a step against it
costs, `Maze::effortOf`.

### Ponds

In a pond the water only comes up to your knees. There is a big one in L6M08, a moat in L8M01, a river in L8M04, and some in L7M07, L9M01, L9M06, L10M02, L10M08, L10M10, L11M02 and in random mazes with gravity (up to 3, or 4 with "Custom").

- You wade slowly, at two thirds of your pace, and splash. The guards up to five steps away hear it and come to look. Jumping in is
  louder: eight steps.
- So choose: quick and noisy, or the long way round. Out of the water nobody hears your steps.
- Guards cross the ponds without a second thought, and so does your [friend](#a-friend). Explorers, robots and critters go
  around them.
- They reflect everything, like the [puddles](#mirrors-and-puddles), [wraiths](#wraiths) included.

### Toxic water

It is in L6M08, L7M07, L9M01 and L10M01, green and glowing in the dark, and you hear it bubble a few cells away. It takes your hearts, like the [burning
floor](#burning-floor), but more slowly.

- The edges of the screen turn green while it poisons you. You lose a heart every two and a half seconds, so two cells in a row
  can be crossed without a scratch, if you do not stop. Three can not.
- It may be a pond, which you can also jump over, or reach the ceiling. Then you have to dive in it, and your air runs out too.
- With a [protective suit](#medikits-armor-and-strength) it does nothing to you, and you can breathe in it.
- Guards do not mind it, so it is no place to hide.
- The random mazes with gravity have ponds of up to two cells (up to 3 ponds, or 4 with "Custom"), and longer ones with a
  [platform](#moving-platforms) to cross them. In your own levels, the editor warns
  you if there is too much of it in a row and no suit.

The rules of ponds and toxic water are with those of the rest of the water; `wade` and `touchFire` (`src/core/session.cpp`) apply them. They are drawn by
`getPond` and `getToxic` (`src/render/shaders.h`).

### Fountains

A stone lion spits water into a basin. There are fountains in L6M08, L7M07, L8M02, L8M05 and L8M08 and on the walls of random mazes, mostly at the crossings (up to 2, or 4 with "Custom").

- You hear the water fall from up to nine steps away, from the side you would reach it by. So they help you find your way, even in the
  dark.
- **Drinking gives you one heart back**, once in each fountain. Just walk up to it. If you have all your hearts, it waits for you.
- Until you drink, something sparkles over the basin. Afterwards the water keeps falling, and on the map the fountain turns grey.

Where they go is in `src/core/fountain.cpp`; how they are made, in `addFountain` (`src/render/prop_maker.cpp`).

### Guards

They are monsters with a red light that patrol the corridors: a serpent, a worm and an armored brute. These three do
the same. They appear from L2M06 on, except in L3M01, L3M02, L4M01, L4M03, L4M05, L4M07, L5M01, L5M05, L5M07, L6M05,
L7M06, L7M10 and L9M07, and in random mazes (from 0 to 3).

- They see in a straight line, up to 5 cells, or what the [difficulty](#difficulty) says; less if you are in the dark. When they spot you they stop for a
  moment and then follow you, a little slower than you; on ladders, at half speed. If they lose sight of you for
  two and a half seconds, they go back to their round.
- If they touch you, you go back to the start. You keep the crystals and what you have explored; the clock
  does not stop. The starting cell is a refuge: there they neither see you nor catch you.
- In the mesh view you see them through the walls. In the other two you have to go by their light and their
  hum, which comes from the side they would reach you from.
- In most levels they wander at random near their place. In the ones drawn by hand they follow a fixed round, or
  stand still.
- Where there are guards, the maze has more open passages, so that you can go around them.
- Doors do not stop them, but closed ones block their view.
- With a [weapon](#weapons) you can shoot them, or the barrel next to them.

To change their speed or their memory, see the top of `src/core/guard.cpp`.

### What each guard is like

Each kind has its own way of being, and in the editor you can change it guard by guard:

| | Usual | You can also choose |
|---|---|---|
| Wits | what the level says: not clever, or [clever](#clever-guards) | the other one |
| In the dark | it depends on the kind | normal eyes, a flashlight or night vision |
| Hits it takes | 4; [a zombie](#zombies), 3; a flyer, 6; a big spider, 8; the colossus, 30; [the pursuer](#the-pursuer), all of them | half or twice as many |
| Speed | a little slower than you; a zombie, much slower | slow, or fast: you can hardly get away from it by running |
| When it is there | in every [difficulty](#difficulty) with guards | from Normal up, or only in Nightmare |

With the last one, a level can have more guards the harder it is played, and you decide where: one asleep in front of a key, for example. On the
plan of the editor, the ones that are not in every difficulty are dimmer. If in one difficulty there are none left, what is only of use against them
goes away too, as in Stroll.

How they see in the dark, when your flashlight is off:

- **Normal eyes**: only from 1 cell away. The plain guards, the spiders, the shooters, the colossus, the pursuer and the zombies. They cannot see where they are going
  either: they grope their way at half their speed, and stop for a moment at each step. If one is after you, turn the flashlight off:
  with it on, your light guides it.
- **A flashlight**: the hunters. They see what they light up, 5 cells ahead, as if it were day, and nothing else until you are
  next to them. The beam in the air and the light on the walls give them away from afar: keep out of it, or come up behind them.
- **Night vision**: the wraiths and the flyers. The dark does not hide you from them. Their eyes glow in it, even those of a wraith,
  which is otherwise only seen in a mirror.

The [fog](#fog), the [smoke](#grenades-and-smoke-bombs), [low walls](#low-walls), the dark sphere and being underwater hide you from all of them.

What is usual for each kind is in `src/core/guard_traits.cpp`; how far each one sees, in `sightOf`, `listBeam` and `isBlind` (`src/core/session.cpp`).

### Clever guards

From L6M01 to the end, except in L6M05 and L9M07, in the extreme random mazes and half of the hard ones, and in all the levels in
[Nightmare](#difficulty), the guards work as a team. The sign at the top
left says so. It goes for every kind of guard, spiders too. In your own levels you can also make [only some of them](#what-each-guard-is-like)
clever: they call each other, and the rest mind their own business.

- When one spots you, it calls the others: those less than 10 steps away come to see.
- When they lose sight of you they do not give up: they go to where you were and look into the corridors around it, up
  to three places, before going back to their round. If several are looking, each one takes a different way.
- With the [guard labels](#labels) on, the one over them says "looking for you".
- They do not look for you in the starting cell. The dark and the [fog](#fog) still hide you.
- It also works in your favor: while they all look for you in one place, there is nobody in the others.

Where they look is in `src/core/search.cpp`, and how many places and how far the call reaches, in `search.h`.

### Shooters and hunters

Two other kinds of guard. They chase and catch you like the rest, and each one does something more. They are in L5M01,
L5M02, L5M06, L5M08, L7M04, L8M01, L8M02, L8M04, from L8M06 to L9M03 and from L9M08 to L9M10, from L10M04 to L10M10 and in L11M02, and in random mazes some of the guards are one or the other.

- **Shooters** look like a big blue insect without legs. When they see you, they stop, glow for less than a second and
  throw a ball of fire where you are. It is faster than you, but it goes straight: step aside, or turn a corner. In
  [Nightmare](#difficulty) they throw it where you are going: change direction.
- A ball takes one of your three hearts. With none left, you go back to the start, as with the [spiders](#spiders).
- It breaks window glass and goes on, and sets off [barrels](#barrels-and-cracked-walls). A closed door stops it. Shooting
  them while they aim spoils their shot, and from very near they do not shoot: they come for you.
- **Hunters** look like a soldier in green armor with tentacles. When another guard is chasing you, they do not follow
  you: they go to the cell where you will be in four steps, on the way to the exit or the next key. If you turn
  back, they come to where you are. If the [guard labels](#labels) are on, "cutting you off" shows where they come from.
- In the dark they carry a [flashlight](#what-each-guard-is-like).

When they shoot and how long they take is at the top of `src/core/guard.cpp`; how the balls fly, in `stepMissiles`, and
where the hunters are sent, in `callHunters` (`src/core/session.cpp`).

### When they fight each other

As in DOOM, if a ball of fire hits a monster of another kind, it gets angry with the one who threw it, and they fight. You can
bring it about: let a shooter see you when there is another one in between, and step aside.

- While they fight they do not look at you, and they do not hurt you. It is the moment to walk past. If the [guard labels](#labels) are on, a green one says "fighting".
- A fight ends when one of them falls, or if they cannot get at each other for a while. The one that is left goes back to its
  round, with its wounds.
- Shoot one of them, and it comes for you again.
- The balls do nothing to those of the same kind. The little spiders stay out of it.

The fights are in `duel` and `strike` (`src/core/session.cpp`), and how each one fights, in `Guard::duel` (`src/core/guard.cpp`).

### The colossus

The boss: a machine on three legs, as tall as the corridor, in L7M10, L8M06, L9M10 and L10M10. In your own levels you can put one too. The exit is
closed until it falls.

- It holds out 30 hits, seven times as many as a guard, and shooting it does not stop it. The bar at the top shows what it has left.
- From afar it throws three balls of fire in a row, and then it takes almost three seconds to do it again. It sees you from 9 cells away.
- Its blow takes two hearts. Then it stops for a moment. It is slower than you.
- Barrels, nails and other monsters hurt it as well: a barrel or a rocket takes 6 hits, and a nail trap, one each time.
- If it catches you, you start again, but it keeps its wounds.

Its numbers are in `src/core/guard_traits.h` and at the top of `guard.cpp`.

### Wraiths

A pale thing, all bones, with a single white eye, that you can only see in a [mirror or a puddle](#mirrors-and-puddles). There are
two in L6M05, one in L9M05, one in L10M03 and one in L10M07, and you can put them in your own levels.

- Look for it where it is reflected, and work out where it stands. Its red light is only there too. Nothing else gives it
  away, in the light: not the map, nor the signs on the screen, nor the crosshair, nor the walls of the mesh view. But you do hear it.
- It patrols, sees and chases like a guard, a little slower than you. Its claws take one of your three hearts, and then it stops for
  two and a half seconds.
- It [sees in the dark](#what-each-guard-is-like), but there its eyes glow, and you see them without a mirror.
- You can shoot it. For a moment, when it is hit, you see it directly, and when it falls it stays in sight.
- With "Reflections" off in the options there would be no way to see it, so then you do, very faintly.

What it takes is in `src/core/session.cpp`, and when it hides, in `Guard::isUnseen` (`src/core/guard.h`).

### Flyers

A big round head with horns and a mouth full of teeth, which floats in the air like the cacodemon of DOOM. There is one in L10M01, another
in L10M02, one more in L10M09 and some in random mazes, and you can put them in your own levels.

- They go up and down the shafts of the [freight lifts](#freight-lifts), which stop everybody else: do not count on losing them on
  another floor. The hatches with a ladder and the [low passages](#crouching-and-low-passages) are too small for them, and the
  [water](#water) stops them as it stops the others.
- They also cross the air of a [tall room](#tall-rooms), from one floor to another.
- They also see you through the shaft, from any floor, and throw balls of fire like the [shooters](#shooters-and-hunters). You can shoot
  them there too, up or down.
- The platform is in their way. While it is between you, they neither see you, nor shoot, nor pass: leave it there.
- They are a little slower than you, and much slower when they go up or down. A bite takes one heart, and then they stop for two and a
  half seconds.
- They [see in the dark](#what-each-guard-is-like), where their eyes glow.
- They go down with 6 hits, and fall: in a shaft, down to the platform or the bottom.

How they move is in `src/core/traveler.cpp` and `guard.cpp`, and where, in `Session::roadsOf` (`src/core/session.cpp`).

### The pursuer

Something huge and black, with red cracks, that nothing brings down. As Mr. X in Resident Evil 2 or the alien of Alien: Isolation, it is not there
to be fought. There is one in L11M01 and two in L11M02 (one in Calm), and you can put them in your own levels.

- Bullets, rockets, barrels, nails, crushers, floods and other monsters do nothing to it: only sparks fly, and it learns where you are.
- It is slow. You leave it behind without running, but it takes twice as long as the others to forget you.
- It is never far. Every few seconds it heads for somewhere around you, even if it has not seen you, unless you are still at the start.
- You hear it before you see it: its steps are so heavy that they reach you along the corridors, louder the closer it is. With
  [written sounds](#written-sounds), an arrow says where they come from.
- It does not fit in the [low passages](#crouching-and-low-passages): you are safe in there. The noise of a [bottle](#bottles) sends it somewhere else, the
  [smoke](#grenades-and-smoke-bombs) hides you from it, and in the dark it [gropes its way](#what-each-guard-is-like).
- If it catches you, you start again, as with a guard. With an [armor](#medikits-armor-and-strength), it only stops for a moment.
- Leave a way around it in your levels, a loop or a low passage: the editor warns you if there is none. Random mazes, the
  [descent](#descent) and the [horde](#horde) do not have them.

It goes after you in `Session::sendPursuers` (`src/core/session.cpp`) and `Guard::track` (`src/core/guard.cpp`).

### Zombies

Slow, stubborn and never alone. One is easy to leave behind; the trouble is the other five, and that they do not stay down.

- They drag their feet: you leave them behind just by walking. But they hear a noise from half as far again as the other guards, and take
  twice as long to forget you.
- Three pistol shots bring one down, and after a few seconds **it gets up again where it fell**, as good as new: 15 seconds in Calm, 10 in Normal and
  5 in Nightmare. It does not while there is somebody on top of it.
- To finish one for good, use something that hits hard: any shotgun from close by, the rifle, an axe, a knife from behind, an explosion, a
  [crusher](#crushers) or a [flood](#triggers). The pistol, the plasma and the nails only buy you time.
- One that is on the floor can be finished there, with an axe or a knife: go up to it and strike.
- They grab you and take one heart. Then you have a moment to get away, however many there are.
- They have no red light and they do not hum: they groan. In the dark they do not see you, and [grope their way](#what-each-guard-is-like).
- They do not fit in the [low passages](#crouching-and-low-passages), and they drop no ammunition.
- They come in three looks, one after another as you add them: a guest, a bellhop and a cook.

They are in [Hotel of the dead](#hotel-of-the-dead), and you can put them in your levels. They look best several at a time: there can be up to nine guards in a level. Random mazes, the [descent](#descent) and the [horde](#horde) do not
have them. When one gets up is in `Session::canStandUp`, and what finishes it, in `Guard::hurt` and `Session::findDowned`.

### Spiders

A big spider patrols, sees and chases like a guard, but it does not send you back to the start: it bites. Four little
ones go with it. They are in L3M01, L3M02, L8M03, L8M09, L8M10, L9M01, L9M04, L9M05, L9M08, L10M02, L10M03, L10M06 and L10M09, and in some random mazes: up to three, counting the guards.

- You have three hearts, at the top of the screen. Each bite takes one, and then the spider stops for two and a half
  seconds, so that you can get away. With the third bite you go back to the start, as with a guard.
- The hearts come back when you step on the starting cell, and a [medikit](#medikits-armor-and-strength) gives you one.
- **The little ones** do no damage. If they see you from three cells away or less, they run and climb onto your face:
  you see them walking in front of your eyes, and each one makes you 8 % slower. They let go after four seconds.
- The flashlight scares the little ones: point at them and they run away, and leave you alone for a while. The ones on
  your face let go in less than a second. Their mother does not mind it, and in the dark it lets her see you from
  further away.
- The cobwebs in the corners of the ceiling show where the nest is.

The bites are in `src/core/session.cpp`, and how the little ones move, in `src/core/spiderling.cpp`.

### Low health and falling

- With a single heart left, the edges of the view are stained with blood and throb with your heartbeat, which you hear. The middle stays clean, so
  you see as well as before. It goes away as soon as you get a heart back. You can turn it off with "Blood at low health" in [Graphics](#graphics).
- When you die, whatever it was, you fall to the floor: the view drops, tips over and goes dark, and then you are back at the start. If you
  were floating or under water, you only drift. It takes one second, and any key skips it.
- When you play alone the maze waits meanwhile, clock included. It changes nothing in the rules, so the [recordings](#recordings) you had are still good,
  and they show it too.
- [In company](#playing-together) the others see you wince when something takes a heart from you. If you die, they see you drop to your knees and
  collapse where you were, and you lie there for a few seconds. A rocket, a barrel or a [crusher](#crushers) blows you to pieces, as in DOOM. The
  game does not wait for you.

### Weapons

There is a pistol in L3M06, L3M07, L3M10, L4M10, L5M06, L7M01 and from L8M01 on, except in L9M07; a pistol and a shotgun in L3M09, an axe in L5M09, a rocket launcher in
L5M10, and a pistol, a shotgun and a plasma rifle in L7M10. In L8M01 there are also a shotgun and an axe, in L8M06, a shotgun and a rocket launcher, and in L9M10 and L10M10, a rocket launcher. Random mazes have one, two or all nine. There is a knife in L11M02. The two pistols, the double shotgun and the precision rifle are only in those with all of them, like more knives, in the [arenas](#deathmatch), also in [horde mode](#horde), and in the levels you make. You pick weapons up, and the
boxes of ammunition, by passing over them. Wherever there is a gun there is at least one box, except in L5M06, where making do with ten
bullets is the challenge. You never need a weapon to finish a level, except in L5M09 and where [the colossus](#the-colossus) is.

| | Each shot | Ready again in | Heard from | It comes with | Each box adds |
|---|---|---|---|---|---|
| Pistol | 1 hit, precise at any distance | 0.4 s | 6 steps | 10 shots | 8 |
| Shotgun | up to 7 hits up close; it spreads with distance | 1 s | 14 steps | 4 shots | 3 |
| Axe | 2 hits, only next to you; 6 to whoever is not ready | 0.55 s | nowhere | it needs no ammunition | |
| Plasma rifle | 1 hit; hold the button for a burst | 0.14 s | 10 steps | 40 shots | 15 |
| Rocket launcher | explodes like a [barrel](#barrels-and-cracked-walls), and hurts you too | 1.1 s | 6 steps, and the blast 20 | 3 rockets | 1 |
| Two pistols | 1 hit; right and left in turn, and from afar they miss | 0.2 s | 9 steps | 20 shots | 12 |
| Knife | 1 hit, only next to you; 4 to whoever is not ready | 0.3 s | nowhere | it needs no ammunition | |
| Double shotgun | up to 14 hits up close, with two shells | 1.6 s | 18 steps | 8 shells | 4 |
| Precision rifle | 4 hits, at any distance, through its sight | 1.5 s | 20 steps | 5 bullets | 2 |

- A guard goes down with 4 hits, a big spider with 8 and a little one with 1. The ones on your face are too close to hit.
- **The axe** makes no noise and no flash. A guard is not ready while it has not seen you, and for the 0.6 s it takes to
  react when it does: strike then, and it falls in one blow. In the dark, with the flashlight off, you can get that close.
- **The plasma** and **the rockets** take a moment to arrive, so aim ahead of whoever moves. They go out through an opening, and
  the first one breaks the glass.
- **The rocket** goes off where it hits, and brings down cracked walls. From less than a cell and a half away it hurts you as
  well, up to two hearts. The [strength](#medikits-armor-and-strength) does not make it stronger.
- **The two pistols** fire twice as fast as one, but each shot goes a little to its side: up close it does not matter, and from
  about nine cells away they miss. The crosshair is open by what they miss.
- **The double shotgun** brings down a big spider in one shot up close, and then you have to open it and load it again.
- **The crosshair** turns red when the shot would hit someone, and an X shows that it did. With the shotguns, its two
  brackets cover what the shot spreads over. It is gray when there is no ammunition left.
- A shot counts anywhere between the floor and the ceiling of the cell they are in: as in DOOM, you hardly have to aim up
  or down.
- **The noise gives you away.** The guards who hear it go to look where the shot was. If the [guard labels](#labels) are on, an orange one
  says "heard you". It is also a way to move them: shoot on one side and go around the other. They do not enter the starting cell.
- In the dark, the flash lets them see you as if you had the flashlight on.
- The one you hit stops for a moment and then knows where you are.
- The dead do not come back, not even if another one catches you. You keep your weapons and your ammunition.
- **Whoever falls drops half a box of ammunition**: guards, shooters and hunters, where there is some gun that uses it. Spiders,
  wraiths, flyers and the colossus carry none. In Nightmare, where they get up again, they drop it only the first time.
- Closed doors stop the shots, but not the noise. Explorers, robots and critters cannot be hurt.
- When the ammunition of one runs out, you draw another one, but never the rocket launcher: that is up to you. The end of the level says how many guards you brought down;
  they give no star.

The numbers of each weapon are in `src/core/weapon.cpp`; what a shot does, in `shoot` and `stepMissiles`
(`src/core/session.cpp`).

### The precision rifle

It has a telescopic sight: hold the right button ([or press it once](#changing-the-controls)) and everything looks six times nearer, in a
circle with a cross. One shot brings down a guard, however far it is.

- Without the sight it misses from about six cells away: each shot goes a little to one side, right and left in turn.
- Through the sight you do not see what is around you, and you turn more slowly. Between one shot and the next you have to
  work the bolt.
- The cross turns red when the shot would hit someone. What is far away looks brighter through it than without it, but the dark
  is still dark: there you need the [goggles](#powers).
- It is heard from very far, so shoot and move.
- In company it takes two hearts from whoever it hits, and in a [deathmatch](#deathmatch), three of the five: nobody falls to a single
  shot.

What the sight shows is in `src/game/scope_view.cpp`; how much each weapon strays, in `swayOf` (`src/core/session.cpp`).

### The knife

It stabs faster than the axe but not as hard, and it can also be thrown, with the same key as the bottles. It is the only weapon
that reaches far without making any noise.

- Thrown, it takes 2 hits, or 8 if the one it hits is not ready: a guard who has not seen you falls, however far it is.
- It stays on the floor, next to whoever it hit or below the wall it struck. Until you go and pick it up, you do not have it.
  If you have not used any other weapon meanwhile, it goes back to your hand.
- You cannot lose it. It never falls where you cannot go: if it goes out through a window, breaking the glass, or over a gap, it
  drops on the last cell you can reach. And if someone catches you while it is in the air, it falls there.
- It hits [targets](#targets), but does not set off barrels.
- In company, anyone can pick it up. It belongs to whoever does.

How fast it flies is in `src/core/missile.h`; where it falls, in `dropKnife` (`src/core/session.cpp`).

### Bottles

As in Thief, you can throw something so that the guards go somewhere else. There are bottles, two in each place, in L6M07, L6M09, L7M01, L7M03, L7M05, L8M02, L8M04, L8M05, from L8M07 to L9M04, L9M06, from L9M08 to L10M04, L10M07, L10M08 and from L10M10 to L11M02 and in
random mazes with guards (in up to 4 places). The number you have left is at the bottom left, and `R` throws one.

- It flies straight to where you look and breaks on the first thing it hits. It goes through windows, and breaks their glass.
- **The guards less than 10 steps away go to see what broke**, look around for a moment and go back. Going through the windows with
  no glass, the noise can be in a place you cannot reach.
- It does no harm. The guard you hit knows where you are, and comes for you. A bottle does not set off barrels.
- In the dark, with the flashlight off, a guard on its way to the noise walks past you if you are two cells out of its path.
- If you get caught, the bottles are back in their places, so you cannot run out of them.

How far they are heard is in `src/core/missile.h`; what they do, in `throwThing` and `smash` (`src/core/session.cpp`).

### Grenades and smoke bombs

They are thrown with the same key as the bottles. If you carry more than one kind, `T` chooses which one is next. They are, two in each place, in random
mazes with guards (in up to 4 places), in the [arenas](#deathmatch), also in [horde mode](#horde), and in the levels you make. Of the
others, only L11M01 and L11M02 have smoke bombs.

Neither goes straight, like a bottle: they fly in an arc, bounce off the walls and roll on the floor. So they turn corners, and fall through
the hatches. They go through windows, and break their glass.

- **A grenade** goes off after two seconds, or before if it hits someone. It does the same as a [barrel](#barrels-and-cracked-walls): it kills guards,
  brings down cracked walls, sets off other barrels, and is heard from 20 steps away. And **it hurts you too**, up to two hearts: throw it and
  get away.
- **A smoke bomb** opens when it falls, and does no harm. It fills its cell and the ones around it for about ten seconds. The smoke hides like
  [fog](#fog): nobody sees farther than two cells through it, not the guards, not the cameras and not you, not even with the goggles. It is good for
  passing in front of someone, or for losing whoever is chasing you. In the water it does nothing.
- If you get caught, they are back in their places.

How they fly is in `src/core/throwable.cpp`; the smoke, in `src/core/smoke.h`.

### Barrels and cracked walls

The dark metal barrels with a red and yellow shield explode with a single shot. They are in L3M06, L3M10, L7M10 and L10M10, and in the
random mazes with weapons. The wooden ones and the drums in bright colors are harmless: they are only objects.

Vases and wooden crates and barrels break with a shot, or with a blast next to them, and leave their pieces on the floor.
One in five has something inside: a box of ammunition or, where you can lose hearts, sometimes a medikit. In each maze it is
always the same ones. A mirror breaks too, but there is nothing behind it. They do not stop a bullet that was going to hit someone. Metal drums and crates do not break.

This is what the ones that explode do:

- The blast reaches the cell of the barrel and the ones next to it, if no wall is in between. It kills guards and little
  spiders, and takes 6 of the 8 hits of a big spider.
- **It hurts you too**: next to the barrel it takes two of your three hearts and, up to a cell and a half away, one. With
  none left, you go back to the start. The hearts come back when you step on the starting cell.
- A barrel sets off the ones in the next cells, one after another. It also breaks the windows around.
- It is louder than any weapon: it is heard from 20 steps away, and the guards go to look where the barrel was.
- **Cracked walls** fall when a barrel, a rocket or a [grenade](#grenades-and-smoke-bombs) explodes next to them, and leave a hole to walk through. They are in L3M10
  and L5M10, and one in each random maze that has weapons and secret doors. Pushing them does nothing.
- They count as [secret doors](#secret-doors): behind them there is a shortcut or a crystal, and you never need them to
  reach the exit. The map shows them in dark orange as soon as you see them.

What a blast does is in `explode` (`src/core/session.cpp`); where the barrels go in random mazes, in `src/core/barrel.cpp`.

### Explorers, robots and critters

They wander around every level and do no harm. With gravity they walk; without it, they float.

- **Explorers**, the soldiers, stop when they see you and point to where you have to go next, with a yellow arrow
  beside them: to the key, its door or the exit. It is the same as the hint, but only one step, and it costs no
  time. In the dark you can see their lantern.
- **Robots**, with their metal legs, mind their own business.
- **Critters**, the flying balls, run away when you get close. If they have nowhere to go, they hide in a corner.
- They never block the way: they stand in a corner to let you pass. They change nothing in the rules, the clock or
  the records.
- They stay near their place, do not go through doors and, with gravity, do not change floor.

How many there are is in `src/core/blueprint.cpp`; how they behave, in `src/core/character.cpp`.

### A friend

In L5M04 and in some random mazes with guards, someone waits for you: a sailor with a red beret. Go up to them and
they come with you.

- They walk behind you and step into a corner to let you pass. If they fall behind, for example when you take a
  teleporter, they turn up again next to you.
- They warn you of the guards less than 6 steps away. If the [guard labels](#labels) are on, a blue one over each of them says "nearby", even if
  there is a wall in between.
- If they see the one chasing you, up to 4 cells away, they shoot. The guard is stunned for 5 seconds: it forgets you,
  and you can walk past it.
- They need 10 seconds to reload. The bar at the top left shows it.
- Nobody hurts them. If you get caught, they go back to the start with you.

How they behave is in `src/core/friend.cpp`, and the times, in `friend.h`.

### People to rescue

In L6M10, L7M01, L7M07, L8M10 and L9M07 and in some random mazes with guards there are up to three people trapped, in orange overalls and a yellow helmet. **The exit stays closed
until they are all with you**. A counter at the top left says how many you have.

- They shout for help when you are up to 7 steps away, and the [exit label](#labels), if it is on, the hint and the arrow lead you to the nearest one. Go up to
  them and they follow you in a line, by your same doors, ladders and flooded corridors.
- The guards chase you, not them. But if one touches somebody in the line, that person gets scared, kneels down and stays there. You
  have to go back for them, so **the last in line pays for a chase**: lose the guard before you turn round.
- Once picked up again, they hold out for 4 seconds: enough to get away from the guard who scared them.
- If you get caught, the ones who follow you go back to the start with you. The scared ones stay where they were.
- A [crusher](#crushers) that touches one of them goes back up.
- With an [idol](#the-idol-and-the-escape) in the maze too, fetch it last: with it in your hands, the clock is running.

How they behave is in `src/core/survivor.cpp`; how they walk behind you, as your friend does, in `follower.cpp`; and the line, in
`Session::stepSurvivors`.

### Innocent people

In L9M04, L10M07 and L10M08 and in some random mazes with guards there are people who only want nobody to find them: they wait in a
corner, crouching, in a white shirt and blue trousers. **A guard who finds them kills them.** They don't follow you and the exit
doesn't wait for them, but the counter at the top left goes red if somebody dies, and at the end you read how many are safe.

- Crouching, they are seen from half as far, as you are: from 2 cells in the light and from 1 where it is dim. In the dark, only
  someone who [sees without light](#what-each-guard-is-like) finds them before bumping into them. Behind a [low wall](#low-walls) they are not seen.
- When one is found, they shout and run to the place where it takes the guard longest to arrive, and hide again. They run a little slower than
  whoever is after them. In a dead end, there is nowhere to run.
- **You can save them**: shoot the guard, or let it see you: it prefers you. A noise, like a [bottle](#bottles), also takes away the ones
  that have not seen anybody yet. So does not bringing a chase their way.
- Your bullets go past them, but an explosion, a [crusher](#crushers) or water that rises over their heads kills them.
- They open the doors without a key and fit through the [low passages](#crouching-and-low-passages). The start is a safe place for them too.
- In Stroll they are in no danger, and there are none in the [arenas](#horde).

How they hide and run is in `src/core/bystander.cpp`; who goes after them, in `Session::stepBystanders`.

### What they look like

Guards, spiders, characters, weapons and barrels are drawn as in DOOM: pictures that always face you, with each
creature drawn from eight sides. But they are not flat: the game works out how thick each part of a drawing is, as if it were a balloon, and

- the light falls on them from where it comes: the lamps from above, your flashlight from where you are, the sun outdoors and the glow of another creature
  from its side. What faces the other way is in shadow.
- when one turns, or you walk around it, the body turns a little too, instead of jumping from one of the eight drawings to the next.
- there is a soft shadow under their feet.

What you hold in your hand, the things to pick up, the sparks and the blood are still flat. The thickness is made in `src/render/relief.cpp` when the game starts, from
the same drawings: there are no more files.

The drawings are not the ones from DOOM, which are not free, but the ones from
[Freedoom](https://freedoom.github.io), its free replacement; the pursuer is its biggest monster, painted black, and the zombies, its undead soldiers, in other clothes. Only the axe, the knife, the grenades, the smoke bombs and the extra heart are our own.

They are in `assets/sprites`, and go inside the program when you build it. The name of each file starts with what it is:

- `monster_`: a guard or a spider, like `monster_soldier.png`; with `_death` at the end, how it falls.
- `character_`: the explorer, the robot, the critter, the friend, the people to rescue and the innocent ones. The explorer is also the one that
  [plays with you](#playing-together), and that is why it has a `_death`, and a `_burst` for when something blows it up.
- `weapon_`: a weapon in your hand.
- `shot_`: what flies: a fireball, plasma, a rocket, a bottle, a knife, a grenade or a smoke bomb.
- `barrel.png` is the barrel and its explosion; `items.png`, everything you pick up; and `impacts.png`, sparks and blood.

You can change them with any image editor that keeps the grid; `tools/make_sprites.py` explains it, and makes the sheets
from a copy of Freedoom. Which one each creature uses, and its size, is in `src/render/figure.cpp`.

### Keys and doors

There are violet, orange and white doors, and each one opens with the key of its color. Each color has its shape too, so you can tell them
apart without it: a circle, a triangle and a square. You see it on the lock and on the key, the [lever](#levers) or the [target](#targets), at the top of
the screen, on the map and in the messages. They appear from
L3M09 on, except in L3M10, L4M07, L4M08, L4M09, L5M01, from L5M03 to L6M01, L6M03, L6M05, L6M07, L6M09, L6M10, L7M08 and L7M10, and in random mazes (from 0 to 3).

- You pick up keys by passing over them. If you have its key, a door opens by itself when you get close, and
  it never closes again.
- The key of a door is always before it, so you cannot get locked in.
- The only doors with a key are the ones on the way to the exit: you have to open them all. The exception is the
  white door in L6M04, which only hides a crystal.
- The top of the screen shows which keys you have. The key light that leads to a closed door is hollow, with a
  border of the door's color, and the map shows the keys and the doors you have seen.
- The hint leads to the next thing you need: the key, its door or the exit.
- If a guard catches you, you keep the keys and the doors stay open.

Many doors and guards in a small maze sometimes make it very hard: the corridors are narrow and there is not
always a way around.

### Nail traps

As in Quake, some walls shoot nails: a metal plate with holes, which sends a volley down the whole corridor every few seconds. They
are in L5M07, L5M10, L7M06, L7M08 and L7M10, and in random mazes (up to 5).

- **They warn you**: the holes click and glow red for a moment before they shoot. Cross right after.
- Stepping aside does not help, because the nails fill the corridor. Turning a corner does. They are faster than you.
- They take one heart. With none left, you go back to the start. In the starting cell they do nothing.
- Walls and closed doors stop them. They break window glass and go on.
- The guards know where they are, and only get hurt when they run after you: a good way to wear them down.
- In random mazes they sweep three cells at most, so there is always time to cross. The map shows the ones you have seen, in pale yellow.

How often they shoot is at the top of `src/core/trap.h`; where they go in random mazes, in `placeTraps` (`src/core/trap.cpp`).

### Crushers

As in DOOM, some ceilings come down: a block of iron with a yellow and black edge, which drops every few seconds and goes back up
slowly. They are in L6M09, L7M06, L7M08, L8M08, L9M06, L10M07 and L10M10 and in random mazes (up to 3, or 5 with "Custom").

- **They warn you**: the block shakes and creaks for a moment before it drops. The stripes on the floor show where it lands, also
  when it is up.
- It flattens whoever is under it: you go back to the start, with your crystals. An [armor](#medikits-armor-and-strength) takes
  the blow, and the block goes back up.
- While it is down, it is a wall: nobody passes, and the guards cannot see you through it.
- The guards on their round wait for it to go up. The ones running after you do not look: **let one see you from the other side**,
  and with some luck it drops on them. A [bottle](#bottles) that breaks under it also draws them there. They die; [the colossus](#the-colossus) only loses ten hits.
- There may be a crystal or a key under it.
- On the map they are a square of yellow dashes.

How long each part takes is at the top of `src/core/crusher.h`; what it does to each one, in `crush` (`src/core/session.cpp`).

### Crouching and low passages

With gravity, hold `Shift` (`B` on the gamepad) on the ground to crouch, or [press it once](#changing-the-controls), if you prefer. You go at half the speed and can't jump, but the guards see
you from half as far, and in a [pond](#ponds) you don't splash. On a ladder or a [lift](#lifts), the same key takes you down.

Some passages are so low that you only fit crouching. They are in L9M01, L9M04, L9M08, L9M09, L10M06, L10M07 and from L10M10 to L11M02, in random mazes with gravity (up to 3, or 5 with "Custom"), and you
can place them in the editor.

- Next to one, the `Shift` key lights up in green. Once inside you can let go of it: you don't stand up until there is room.
- **Guards don't fit**, and from outside they only see you if they are right in front of the opening. If one is after you, go in:
  it stays there, and after a while it forgets you. Nobody hears a shot fired inside.
- **Spiders do fit**, big and small.
- Nothing taller than a crystal or a key fits inside. [A friend](#a-friend) and the [people you rescue](#people-to-rescue) crouch and
  follow you.
- On the map they are thin green boards over the passage.

Where they fit, how they are drawn and how they are placed at random is in `src/core/low_passage.cpp`; crouching, in
`src/core/movement.cpp`.

### Broken cables

A cable that hangs from a hole in the ceiling, with the copper bare. Every few seconds it gives a shock. They are in L6M09, L7M04 and L9M06,
and in random mazes (up to 3, or 5 with "Custom").

- **They warn you**: they spit a spark now and then and, for almost a second before the shock, more and more of them. Cross right after.
- The shock reaches the whole cell and takes one heart. With none left, you go back to the start. An
  [armor](#medikits-armor-and-strength) takes it for you, and with the protective suit it does nothing to you.
- **Over a [pond](#ponds), it reaches all the water**: anyone with their feet in it. Jump, or wait on dry land.
- The guards know where they are, and only get hurt when they run after you.
- In random mazes they are at least four steps from the start and from one another, and away from other dangers.
- On the map they are a small yellow cable, once you have seen them.

Their times are at the top of `src/core/cable.h`; what the shock does, in `stepCables` (`src/core/session.cpp`); and the sparks, in `addCables`
(`src/view/scene_builder.cpp`).

### Security cameras

In L7M01, L7M04, L7M09, L9M09 and L10M04 and in some random mazes with guards there are up to four cameras on the ceiling. They do not hurt you, but they call the ones who do.

- A camera looks along each corridor that leaves its cell, one after another: a little over 2 seconds each. **While it turns, it sees
  nothing.** In a dead end it looks at the wall half of the time.
- The two rows of lights on the floor run away from it as far as it sees: 5 cells, or less if there is a wall or a closed door.
- It has the same eyes as a plain guard: in the dark it only sees the next cell, [fog](#fog) shortens its sight, and it does not see you
  under water or with [invisibility](#powers). Nor right below it, or at the start.
- When it sees you it stops, beeps and turns yellow. You have one second to get out of its way. After that it turns red and
  **every guard in the maze comes to where you are**, again and again while it sees you.
- One shot breaks it, and so does an explosion next to it. The guards may hear the shot.
- You can also use one: let it see you, leave, and the guards will be there and not where you are going.
- On the map they are a small green camera, until you break them.

Its times are at the top of `src/core/security_camera.h`; what it sees, in `isSeenBy` (`src/core/session.cpp`).

### Levers

Some of those doors open with a lever instead of a key. They are in L4M05, L6M09, L7M04, L7M06, L7M09, L8M01, L8M02, L8M07, L8M08, L9M01, L9M02, from L9M04 to L9M06, L9M09, L9M10, L10M04, from L10M06 to L10M10 and in L11M02, and in some random mazes.

- Stand next to the lever and pull it with `E`. The door of its color opens at once, wherever it is, and never closes again,
  unless it is a [timed one](#timed-doors).
- The door says it: instead of a keyhole it has a lever drawn on it.
- Everything else is as with the keys: the lever is always before its door, the top of the screen and the map show it, the
  hint leads to it, and what you have opened stays open if a guard catches you.

A lever is a `Lock` with `isLever` (`src/core/lock.h`); `push` (`src/core/session.cpp`) pulls it.

### Targets

A target is a lever that you can shoot: a round thing on a post, in the color of its door. They are in L10M01 and L10M02 and in some random mazes, and you can put
them in your own levels.

- Any gun does it, a [bottle](#bottles) or a thrown [knife](#the-knife) too, and so does a [barrel](#barrels-and-cracked-walls) that explodes nearby. An axe does not
  reach. The shot can go through a [window](#windows), so the target may be somewhere you cannot get to.
- If you can get to it, `E` works as well.
- The door says it with a target drawn on it. When you hit one, it falls over and its door opens for good.
- The hint and the guiding arrow lead to something to shoot with, if you have nothing, and then to where the target is right in front
  of you. With the arrow you only have to turn to where it points.
- You cannot be left with nothing to shoot: while there is a target to hit, if you run out and there is nothing left within reach, a box
  of ammunition you had already taken comes back.

It is a `Lock` with `isTarget` (`src/core/lock.h`). `listAims` says where you can hit it from, and `Session::restock`
(`src/core/session.cpp`) brings the ammunition back.

### Timed doors

As in DOOM, some levers open their door only for a while: you pull, you run and you get there before it closes. They are in
L6M09 and L7M06 and in random mazes with levers.

- The door has a clock drawn on it, and so does its lever at the top of the screen and on the map.
- Next to the lever, the game says how many seconds you have. Once pulled, it counts them down and ticks, and the lever goes
  slowly back to its place.
- The time is worked out from the distance, with a little to spare. If you do not make it, or a guard catches you, pull again.
- It never closes on you, and from behind it opens by itself: nobody gets shut in.
- The hint, the guiding arrow and the guided flight count on all this.

The time is set in `setTimer` (`src/core/lock.cpp`), and `runTimer` (`src/core/session.cpp`) counts it.

### Teleporters

Rings of light that rise from the floor, blue, lime or pink: you go into one and come out of the other one of its color.
They are in L4M06 and L9M05 and in random mazes (up to 3 pairs).

- You cannot walk past one in a corridor. To go back, leave its cell and enter it again.
- Nobody else uses them: with a guard behind you, they are the way to lose it. You do not carry the noise with you either.
- In random mazes they join two dead ends that are far apart, never past a locked door that is still closed.
- The hint and the explorers count on them.

What they do is in `touchTeleports` (`src/core/session.cpp`); where they go in random mazes, in `src/core/teleport.cpp`.

### Burning floor

Dark slabs with fire in the cracks. They are in L4M07, L4M08, L5M05, L7M03, L7M06, L9M07, L9M10, L10M01 and L10M05, and in random mazes (up to 6 cells,
or 9 with "Custom").

- Standing on it heats you up: the bottom of the screen glows red. After one second it takes one of your three hearts, and
  it starts again. Away from it you cool down in two seconds.
- One cell can be crossed without stopping. Two in a row cost a heart, unless you jump: only your feet burn. When you fly,
  the heat fills the whole cell and jumping does not help.
- With no hearts left, you go back to the start. They come back when you step on the starting cell.
- In random mazes they are always single cells, or there is a [platform](#moving-platforms) to cross them, so you never have to lose a
  heart.
- With a [protective suit](#medikits-armor-and-strength) it does nothing to you.
- Guards do not mind it. Explorers, robots and critters do not step on it.

The heat is in `touchFire` (`src/core/session.cpp`); where it goes in random mazes, in `src/core/fire.cpp`.

### Lifts

A platform with a yellow edge, instead of a ladder. They are in L4M07, L4M08, L7M07, L8M07 and L8M09, and in random mazes with
gravity (up to 3, or 5 with "Custom").

- It comes to your floor by itself when you get close. Stand on it, and after half a second it leaves for the other one.
- `Space` and `Shift` send it up or down at once. To make it go back by itself, step off and on again.
- It never crushes you: it goes past anyone standing under it.
- Without gravity there is no platform, and you fly through.

How they move is in `src/core/lift.cpp`.

### Dangerous falls

In most mazes, falling does not hurt, no matter how far. Where it does, it says so under the name, next to "With gravity":

| You fall | |
|---|---|
| One or two floors | nothing |
| Three | one heart |
| Four | two hearts |
| Five or more | back to the start, with your crystals |

- **What saves you**: grabbing a ladder on the way down, with `Space`, and falling into [water](#water), even into a [pond](#ponds).
- The armor does not help.
- They hurt in L9M02, L9M03, L9M07 and L9M09 and in some of the hard and extreme random mazes, and you can turn them on in "Custom" and in the editor, under "Gravity".

The rule is `Session::land`, in `src/core/session.cpp`.

### Freight lifts

An open shaft that takes the whole cell and goes through several floors, with a platform and no doors. They are in L9M02, L9M03, L9M05, L9M07, L9M09, L10M02 and L10M06 and in random mazes with
gravity (up to 3), and you can place them in the editor.

- **It does not come by itself.** The post next to the shaft has a light: green, the platform is here; red, it is on another floor.
  `E` calls it, and the light blinks while it comes.
- **Where the platform is not, there is only the hole**: if you walk in, you fall. In some mazes, [it hurts](#dangerous-falls).
- On it, `Space` and `Shift` send it one floor up or down. Hold the key to go on to the next one.
- It never crushes anybody: if there is someone below, it waits above them until they step out.
- Guards, spiders and critters do not go near the shaft. [A friend](#a-friend) climbs the rails.
- There may be a crystal or a key in the shaft: you take it from the platform.
- On the map it is an orange frame.

In the editor, each click opens the shaft to the floor above, and several in a row make one long freight lift. The rules are in
`src/core/hoist.cpp`.

### Tall rooms

A room can be two or more floors high, with no ceiling in between and, if you like, with balconies around it. There is one in L3M05, L10M02, L10M07 and L10M10, and
you can make them in the editor.

- **From a balcony you see and shoot down, over the railing**, and from below, up. Nobody jumps or falls over it: to come down, use the ladders or the stairs.
- The guards see you too, from any floor of the room, and [a shooter](#shooters-and-hunters) on a balcony throws its balls down. Right under the
  balcony you are out of its sight.
- [The flyers](#flyers) cross the room through the air. The other guards go around, by the balconies, the ladders and the stairs.
- An explosion reaches whoever is on the other side of the railing.

In the editor, choose "Tall room" in the tool `2` and drag over the floor above the room. The cells with no passages are just air, and the ones with
passages, a balcony. Mark the balconies too: if you do not, there is a wall between them and the room. For three floors, mark the two above. A cell
with no passages that you do not mark is solid: that is how you make a pillar. It needs gravity, and it does not fit outdoors, where everything is open already, nor
with a crusher, a low passage or water up to the ceiling. What hung from the ceiling that is no longer there goes away: hang it from the new one. Random
mazes do not have them.

They are in `src/core/hall.cpp`, and `Maze::opensHall` (`src/core/maze.cpp`) says what is open.

### Stairs and ramps

Some ways up are not a ladder but eight steps, which you walk up and down without touching any other key. They are in L3M05 and L10M02.
A ramp is the same without the steps: there are two in L8M07. You can put both in the editor.

- They start on one floor and come out on the next one, one cell further on. There is no floor over the steps: from above you see who is coming up.
- You go a little slower on them, and you can jump, crouch and shoot. Guards, spiders, friends and rescued people use them too.
- The steps cover you: from below, nobody sees or hits you if you step back from the edge.
- In a tall room, or outdoors, they are open at the sides, with a banister. Nobody jumps or falls over it.

In the editor, choose "Stairs" in the tool `2` and click on the cell where they start. They go up the way that suits the corridors best, and another click turns
them. Drag sideways, or click beside them, and they become wider. "Ramp" works in the same way, and one click turns stairs into a ramp, or back. They need gravity, and those two cells for themselves: a way in at the
bottom and a way out at the top. The rest of the sides are closed, and nothing else fits there: no crystals, no guards standing on them, no water. But the walls and the ceiling
over the steps can have a picture, a sign or a lamp, and there can be a door at each end. If you open another way into them, they go back to being a ladder. Random mazes do not have them.

They are in `src/core/stair.cpp`, and `Maze::slopeAt` (`src/core/maze.cpp`) says how high the ground is at each point: for whoever walks, the steps are a ramp too.

### Steps and platforms

Some floors are higher than the ones around them. The stage of L10M07 is like that, and so is the pedestal of the idol in L10M04. You can put them in the editor.

- **A step** is as high as a real one: you walk up onto it without touching any other key.
- **A platform** is twice as high: you jump onto it (`Space`), or walk up from a step. The first time you are next to one, a notice tells you, and the key lights up.
- **There can be one step more**, but you only get onto it from a lower one. In a [tall room](#tall-rooms) you stand on it; under a normal ceiling you have to [crouch](#lower-ceilings).
- You step off them without getting hurt, and on the first two you still fit standing under the ceiling.
- Guards, spiders and friends go up without slowing down: being up there does not keep you safe.
- They stop shots and balls of fire that come in low, and whatever is behind them on the floor is hidden from sight.
- What there is on them goes up too: crystals, barrels, objects, characters. What hangs on the walls stays where it was.
- When the [water rises](#triggers), it takes longer to cover them.

In the editor, choose one of the three colors of "Raised floor" in the tool `2`, one for each height, and click or drag. They need gravity and a floor that is not grass, burning or under water,
with no way up or down, teleporter, crusher, fountain or broken cable; and no stairs, freight lift or low passage beside them. If you put one of those there later, the floor goes
down again. Doors, windows and [low walls](#low-walls) can go beside them. From one cell to the next, the floor goes up two steps at most.

Where they fit is in `src/core/raised_floor.cpp`, and how you walk up, in `stepWalk` (`src/core/movement.cpp`). Random mazes only have them if you choose
"Uneven floors and ceilings" in "Custom": "A little" or "A lot".

### Lower ceilings

Ceilings can come down too, one, two or three steps like the ones of the [floor](#steps-and-platforms), so each cell can have its own height. The rock of L9M10 is like that. They are optional: everywhere else the
ceiling is where it always was, and in random mazes they come with "Uneven floors and ceilings".

- What counts is what is left between the floor and the ceiling. If they take one or two steps between them, you fit standing. **If they take three, you have to
  [crouch](#crouching-and-low-passages)**, as in a low passage: the `Shift` key lights up when you are next to one.
- Where you have to crouch, guards don't fit, and spiders do.
- To jump onto a platform you need the ceiling in its place, both over it and in front of it. So the editor does not let you make one that nobody can get onto.
- The lamps and the vines come down with the ceiling. What hangs on the walls stays where it was, so the pieces that would not fit are not there.

In the editor, choose one of the three colors of "Lower ceiling" in the tool `2`, and click or drag. If it does not fit that low, it stays as low as it can, and what you
change later can make it go up. They need gravity and a ceiling, so they can't be outdoors or below a way up or a tall room; nor with a crusher, a [camera](#security-cameras), a fountain, a broken
cable, a teleporter, a moving platform or water up to the ceiling; nor in a low passage or beside stairs or a freight lift. By a window the ceiling comes down one step, and over a way down, one too. Where you have to crouch
there can't be things, levers, signs, nails, the start or the exit.

Where they fit, what is drawn and how they are placed at random is in `src/core/cell_height.cpp`.

### Shaped ceilings

Not every ceiling is flat. They are only for looks: they do not change where you can go, who sees you or what you hit, and they never come as low as your eyes.

- **Beams** go from one wall to the other, across the corridor or the room. They are in the rooms of L3M05, in the galleries of L6M10 and in the great hall of L8M01.
- **Arches** stand between each cell and the next, as wide as the room, with a pilaster at each end. They are around the cloister of L8M05 and in the main corridor of L3M05.
- **A vault** is a round ceiling with ribs. Where two corridors cross, so do their vaults, and in a wide room there is one over each cell. The nave and
  the crypt of L10M02 have them, and so do the cellar of L6M07, the dungeons of L8M01 and the tunnels of L9M04.

In the editor, choose one of the three drawings of "Ceiling" in the tool `8`, and click or drag; the right button leaves the ceiling flat. The plan marks them with the same drawing. You do not have to turn anything: they follow
the walls around, and change with them. They are made of the same thing as the walls; the beams are of wood, or of iron where the walls are. They need a
ceiling in its place, so they do not fit outdoors, below a way up or a tall room, with a crusher, in a low passage or where the ceiling is [lower](#lower-ceilings); but they do on top of a tall room, also over the part that
is just air. In the mesh view you only see the ribs of a vault, so as not to hide what is behind it.

What goes where is in `src/core/ceiling_shape.cpp`, and the drawing, in `src/render/ceiling_maker.cpp`. Random mazes do not have them.

### Crooked walls

Mazes are made of square cells, but their walls do not have to be: every corner of the grid can be moved a little, up to 0.3 cells each way, and the walls that
meet at it follow. That way they go at any angle, a room can be round, and a zigzag, a straight slanted corridor. The crater of L9M10 is round, and the
tunnels of L6M10 are crooked.

- **They are optional.** Everything else is still made of straight walls, and so are the random mazes unless you choose "Crooked walls" in "Custom": "A little" or "A lot".
- **It is still the same maze**: the same cells and the same ways through. The guards, the map and the checks of the editor work as always.
- You slide along them, and they stop you at the same distance at any angle. Shots and balls of fire stop where the wall is drawn.
- A corner is the same on every floor, so moving it moves the walls above and below too.

In the editor, press `C`, which has three options. The right button on a corner puts it back in its place.

- **"Move a corner"**: drag one, and it goes as far as it can.
- **"Round a room"**: drag from one end of a room to the other, and its walls bend towards an oval. The columns in the middle stay as they were.
- **"Straight line"**: drag through the middle of a zigzag of walls, and they become a single slanted one.

Some corners can't be moved, because there is something next to them made to fit a square cell or a straight wall: a door, a window, a lever, a sign, a nail trap, a fountain,
water up to the ceiling, a crusher, a lift, a moving platform, stairs or the shaft of a freight lift; or a wall with fog or gas on one side only. By a hatch, they move less towards it.
If you put one of those there later, the corners it needs go back to their place. This tool needs the plan, so it is not there when you edit from inside the level.

Where a corner can go is in `src/core/bent_wall.cpp`, and how you slide along the walls, in `slide` (`src/core/maze.cpp`).

### Moving platforms

A platform that comes and goes in a straight line, level with the floor, over a [burning floor](#burning-floor) or a
[pond](#ponds). Over fire it is made of iron and runs on two rails; on water, of planks. They are in L10M01 and L10M02 and in random mazes with
gravity (up to 3), over three to five cells of fire or [toxic water](#toxic-water), and you can put them in your own levels.

- It stops for a second and a half at each end. Nobody calls it: wait for it and step on.
- On it you do not get hot, nor wet, nor poisoned, and you make no noise. You can walk and jump, and it carries you along. If
  you fall off, run.
- The guiding arrow goes out while you have to wait, and while it carries you.
- Guards take no notice of it, and walk through the fire as always: look behind you while you wait.
- On the map it is a sand-colored square, with a line where it goes.
- With several people, everybody who fits can ride it.

In the editor, click on burning floor or on a pond: the platform covers all there is in a straight line, and another click
turns it. Where it is depends only on the time, so it is always in the same place for everybody (`Raft::centerAt`, in
`src/core/raft.cpp`).

### The idol and the escape

In L4M08, L7M08, L9M09 and L10M04, and in some random mazes, the exit is shut: dark and still. You need the golden idol, which stands on a pedestal
somewhere else.

- The [exit label](#labels), if it is on, points to the idol first, and so do the hint and the explorers.
- Taking it opens the exit and starts a countdown, in place of the clock. In the last ten seconds it beeps.
- When the time is up, or if anything else sends you back to the start, the idol goes back to its pedestal. The keys, the
  crystals and the open doors are still yours.

The countdown is in `stepEscape` (`src/core/session.cpp`); where the idol goes in random mazes, in `src/core/escape.cpp`.

### Powers

They are on the floor, like the weapons, and you pick them up by passing over them. They are in L4M09, L11M01, L11M02 and in random mazes
(up to 3).

- **The dark sphere** makes you invisible for 20 seconds. Guards still hear your shots, see their flash, and catch you if you
  bump into them.
- **The night vision goggles** show the dark areas as if they were lit, all in green, and nobody sees you because of them. They go
  on when you pick them up, and their battery lasts for 40 seconds. Take them off with `N` where there is light: only while you wear
  them does it run down. Another pair fills it up again. What was already well lit dazzles a little.
- **The map** draws the whole maze on yours, except the secret doors. It does not wear off.
- The bars under the level name show how much is left. In the last seconds the screen blinks.

How long they last, and where they go in random mazes, is in `src/core/power.h` and `power.cpp`.

### Medikits, armor and strength

As in DOOM and Quake, some things on the floor help you to hold out. From L3M01 on, there is at least one, or a [fountain](#fountains), in nearly every maze of the
game where you can lose hearts. Random mazes have up to 6, but only those that are of some use there.

- **The medikit** gives you back one heart. The first one is in L3M01.
- **The extra heart** fills them all and adds one more. When you lose that one, it does not come back. It is well hidden:
  behind a secret door in L5M05, L7M08 and L7M10, out of the way in L9M07, L9M10 and from L10M05 to L10M10, in a closet of L10M03 and, in random mazes, in the dead end that is furthest out of your way.
- **The armor** takes the next blow for you, whatever it is: a guard that catches you, a bite, a ball of fire, some nails, a shock or a blast.
  Then it breaks, and stuns the guards less than two cells away for two and a half seconds. It does not help with the burning floor. The first one is in L5M01.
- **The protective suit** lets you walk on the [burning floor](#burning-floor), breathe under [water](#water) and in the [toxic
  gas](#toxic-gas), get into the [toxic water](#toxic-water) and touch the [broken cables](#broken-cables), for 30 seconds.
- **The strength**, a purple sphere, makes each hit count for four, for 20 seconds: a guard goes down with one bullet, and a
  big spider, with two. It does nothing to a blast.
- What you do not need yet stays where it is: a medikit with all your hearts, or a second armor.
- The armor is next to the hearts, at the top. The bars under the level name show how much is left of the suit and the strength.

Where they go in random mazes, and what is inside the crates, is in `src/core/power.cpp`; how the armor breaks, in
`breakArmor` (`src/core/session.cpp`).

### Doors without a key

They are made of wood or metal, like the walls around them. In a hatch they are a lid: a manhole cover or some
planks. They are in L3M03, L3M04, L3M05, L3M09, L5M06, L7M03, L7M04, L7M10 and from L8M01 on, and in random mazes (up to 12).

- They open by themselves when anyone gets close, and close behind them. Stepping on a lid makes you fall.
- Closed, they block the view: go through one, and the guard loses sight of you.
- You hear them creak from three cells away. If you did not open it, someone is coming.

How they open is in `touchDoors` (`src/core/session.cpp`); where they go, in `src/core/door.cpp`.

### Secret doors

As in DOOM, some walls are doors. Stand in front of one and push it with `E`: it goes up into the ceiling and stays
open. They are in L3M05, L3M08, L4M01, L4M03, L5M05, L5M06, L6M02, L6M06, L7M04, L7M08, L7M10, L8M01, L8M03, L8M05, L8M10 and from L10M06 to L11M01, and in random mazes (up to 5).

- **How to spot one**: it does not quite fit, and leaves a thin slit all around, just inside its edges. In the solid
  and DOOM views the slit is dark; in the mesh view, a brighter line. It also has no cracks, pipes or objects.
- An ordinary wall just sounds dull. Pushing costs nothing.
- They hide a shortcut or a crystal. You never need one to reach the exit, and they never skip a locked door.
- Nobody else knows about them: until you open one, guards and spiders neither use it nor see through it, and the hint
  ignores it. Once open, it is one more passage, for them too.
- The map shows the ones you have found, in pink. The end of the level says how many there were; they give no star.

How they open is in `push` (`src/core/session.cpp`); where they go in random mazes, in `src/core/secret.cpp`.

### The secret exit

As in DOOM, one of the levels has another exit, and it leads to a hidden level. It is a pink cell instead of a golden one,
and nothing points to it: neither a label, nor the hint, nor the friend, nor the explorers.

- When you finish that level by the usual exit, the last screen says that there is another one.
- The hidden level appears at the end of the list, as `L11M01` and in a tab of its own, once you have found it. It counts for the
  four difficulties, and its three stars are added to the total of the main menu. The [cheat](#cheats) that opens all the levels
  shows it too.
- After it you go on with the level that came next.
- In your own levels you can put one too, with the `4` of the editor. There it is just another way to finish.

Which level leads to which is in `Level::hiddenBehind` (`src/core/level.h`): do not look if you want to find it by yourself.

### Ambushes

Some things are bait: when you take them, a wall near by goes up into the ceiling, and whoever was waiting behind it comes
for you. They are in L4M10, L7M08, L8M03, L8M06 and L9M08 and in random mazes, next to a key, a lever or a crystal (up to 3, and never with more than
three guards in all). In random mazes with locked doors, you never have to walk past an open one to finish.

- **How to spot one**: like a [secret door](#secret-doors), the wall does not quite fit. Pushing it does nothing.
- You have a second or so while the wall goes up: decide which way to run before you take the bait.
- It opens only once, and stays open. If you get caught, whoever was behind it goes back there.
- They do not count as secrets. The map shows them in dark red once they have opened.
- The editor warns about one that never opens: there is nothing to take, or it is behind another ambush that waits for this one.
- With a [trigger](#triggers), you choose what opens it: another thing, a cell or a guard that falls.

What opens each one, and where they go in random mazes, is in `src/core/ambush.cpp`; how they open, in `spring`
(`src/core/session.cpp`).

### Windows

Some walls have a window. The ones in the outer walls show a landscape: mountains, woods and lakes. The others show another
part of the maze, one that takes a while to reach. Some have no glass: they are just an opening. They are in every level
made by the generator, in L3M07, from L4M05 to L5M09, in L6M01, from L6M06 to L6M09, in L7M03, L7M05, L7M09, L7M10, from L8M01 to L8M05 and from L8M07 to L11M02 and in random mazes; "Custom" can turn them off.

- Nobody goes through a window, with or without glass.
- **You see through them, and so do the guards**: one that spots you through a window comes for you the long way around.
  What you see through one also goes on the map, where windows are pale blue and openings, darker blue.
- Shots go through them. The first one breaks the glass.
- Outside it is day or sunset, always the same in each level; where there are dark areas, it is night. Then the moon
  lights a little the cells with a window to the outside: there the guards see you from further away.

Where they go in random mazes is in `src/core/window.cpp`; the landscape, in `kLandscape` (`src/render/shaders.h`).

### Low walls

Some walls are cut at the height of your waist: you see and shoot over them. The rows of seats in L10M07 are like that, and you can put them in the
editor.

- **The guards see you over them too, unless you crouch**: whoever crouches behind a low wall is out of sight for anyone on the other side, on the same floor.
  A camera on the ceiling still sees you.
- Shots and balls of fire go over them, and an explosion reaches the other side.
- Nobody jumps over them. Only [the flyers](#flyers) go past, through the air.
- In a field, they are low hedges. When the [water rises](#triggers), it goes over them.
- On the map they are thin, sand-colored lines.

In the editor, choose "low wall" in the tool `7` and click near a side of the cell. It needs gravity and a cell you can stand in at one side at least, and it does not fit beside
stairs, the shaft of a freight lift, a crusher, a low passage or water up to the ceiling, nor in the outer walls. Removing it leaves a whole wall.
With some of the [objects of a room](#rooms), it is a counter, a tennis net or a row of seats instead.

If the floor is higher on one side, the wall starts from the lower one; at the edge of a platform, only a low edge shows from above, but it stops you all the same.

Where they fit, and who they hide, is in `src/core/low_wall.cpp`. Random mazes do not have them.

### Rooms

Six kinds of wall are for the inside of a building, and each one brings its own floor and ceiling. In the tool `8` of the [editor](#the-level-editor):

| Walls | What it looks like | What it gets by itself |
|---|---|---|
| Hotel | striped wallpaper over wooden panels, a patterned carpet and a plaster ceiling | sofas, a desk, a wardrobe, a minibar with a television, pictures, plants |
| Marble | marble panels with gold edges, a checkered floor and a coffered ceiling, for a lobby or a hall | sofas, plants, vases, pictures |
| Kitchen | white tiles, a red and white floor | cookers with their hood, sinks, a cold store, worktops, crates |
| Swimming pool | white and blue tiles; for bathrooms and changing rooms too. The water is a [pond](#ponds) | plants, vases |
| Garage | bare concrete, with a yellow and black stripe | drums and metal crates |
| Gym | blue pads up to the waist and a wooden floor | wall bars, dumbbells, mats, a punching bag, plants |

The lamps of the first two are of brass, with a big chandelier in a [tall room](#tall-rooms), and their doors are of wood; the others have fluorescent tubes. From outside, all of them are
of brick.

The objects that go with them are in "Rooms", in the tool `9`:

- **Against a wall**: sofas, armchairs and benches; cabinets, which are desks, wardrobes, the key rack of a reception, lockers or the shelves of a bar; curtains, also on a
  window; the units of a kitchen, and washing machines; and the equipment of a gym.
- **On the floor**: rugs, and white lines to paint a tennis court, parking places or arrows. When you turn or mirror a [piece of the plan](#the-level-editor), the lines turn with it.
- **Instead of a [low wall](#low-walls)**: a tennis net, a counter, of wood or of steel, or a row of theater seats.
- **In a cell of their own**: cars of six colors, a table laid for dinner, a double bed, a grand piano, a billiard table, a kitchen table, a lounger with its parasol,
  a treadmill, an exercise bike and a weight bench. Nobody gets through, but you see and shoot over them, and you can crouch behind them.

[Hotel of the dead](#hotel-of-the-dead) has examples of everything. The textures are in `src/render/room_textures.cpp` and the furniture in `src/render/room_props.cpp`. Random mazes
do not have them.

### Outdoors

Level 8 is outdoors: a castle, a village, a cemetery, a ravine, a monastery, a tournament, a harbor, a mill, a ski station and some ruins; and level 9 goes on with a bunker, a building site, an oil rig, the subway, an amusement park, a power station, a burning tower, a zoo, a silo and a volcano. Level 10 has a steelworks, a cathedral, a haunted house, a museum, an ocean liner, a flooded mine, a theater, a hospital, a space station and a fortress; and level 11, a police station and a hotel. In your own levels you can go outdoors too. There are two kinds of open-air cell, both
in the tool `8` of the [editor](#the-level-editor):

- **Field**: grass, with the sky above. Between two cells with no passage there is a hedge, and where the field ends, a fence. A cell with
  no passages at all is a wood, which you can not enter or see through. Paint the closed cells around the field too: without paint, they are
  gray blocks as tall as the level.
- **Open air**: a roof, a wall walk or a bridge, with battlements where it ends. With no passages, it is just air.

What is above an open-air cell is air by itself: there is no need to paint it.

- **You see over the battlements, and so do the guards**: from a roof to the field, and from one tower to another. Shots go over them
  too, but nobody jumps or falls: to come down, use the ladders.
- From the outside you see the building with its walls, roofs and windows. Beyond the fence, the field goes on to the mountains.
- It is day or sunset, always the same in each level. If any open-air cell is dark, it is night, with moonlight: those cells are dim, never dark.
- "Castle", in the same list, is a wall of big stones, with moss and wooden ceilings. Its sconces are torches, and its lamps, chandeliers. Any other wall
  will do for a building outdoors as well.
- A house of brick, stone, wood, tiles or plain walls gets a gable roof if there is nothing above it but air, and a tower one cell wide, a pointed one.
  If you can walk on it, it has a railing instead.
- A balcony or a footbridge is made of the same as the building it comes out of; a bridge between two meadows is made of wood.
- Among the objects there are trees, bushes, banners, suits of armor, tombstones and hay. The first two are placed by themselves in the field, and the
  next two, in castles. At night some of the trees are dead.
- For a moat, put a [pond](#ponds) in the field.
- Random mazes do not go outdoors.

The **landscape** says what kind of country it is. Choose it in the settings of the editor, or write a `land:` line in the file. It changes the grass, the hedges, the trees, what you
see beyond the fence and through the windows, and some of the walls:

| Landscape | In the file | What you see |
|---|---|---|
| Meadow | (no line needed) | grass and hedges, with woods and mountains |
| Coast | `land: coast` | sand, big leaves instead of hedges, palms and pines, and the sea all around, level with the water of the maze. Open air ends in a quay with bollards and a chain |
| Farmland | `land: farm` | corn instead of hedges, poplars and autumn oaks, and plowed fields as far as the hills |
| Jungle | `land: jungle` | big leaves instead of hedges, palms and thick forest. Open air ends in broken walls with moss |
| Snow | `land: snow` | snow on the ground, the hedges and the pines, and it snows. The tile walls are ice, for a cave |
| Outer space | `land: space` | black sky, stars, the sun and the Earth. With fields you are on the Moon: gray dust, craters, and rocks instead of hedges and trees. Without them you are in orbit, with nothing below, and there are handrails where the open air ends. The tile walls are the white hull of a ship, its windows are of steel, and the roofs have aerials and solar panels |

There are more objects for these places, and they fit in any of them. A statue and a snowman stand against a wall, and so does a bed: three are from a hospital, with bars and wheels, and three are of wood. The mast needs the open sky above. The prow and
the sails go on the outside of a wall that looks onto the open air: the first makes a ship out of a wooden house, and the second, with four blades that turn, a windmill out of a tower.

To see one done, open L8M01 as text: it is `kCastleDrawing`, and the others come after it, in `src/core/handmade_levels.cpp`. Which cells are outdoors, and what there is between them, is in
`src/core/outdoors.cpp`; the hedges, the trees, the roofs and the battlements, in `src/render/outdoor_props.cpp`, and the daylight, in `getDaylight`
(`src/render/shaders.h`).

### Mirrors and puddles

Some of the pictures on the walls are mirrors instead: wide, full-length or oval. They show what is in front of them, in the
three views: the corridor behind you, a guard coming around the corner, and yourself, in white armor. Where there is gravity there are also
puddles, most of them under the drainpipes and on stone floors, and they reflect the walls and the ceiling.

- They are only for looking: guards do not see you in a mirror, and stepping on a puddle makes no noise; wading through a [pond](#ponds) does.
- While you are invisible, you are not in the mirror either. Guards always are, and the [wraiths](#wraiths) are nowhere else.
- There is one more, as big as the whole wall. It is only in L6M05 and wherever you put it with the editor.
- A shot in the glass breaks it, and so does a blast next to it. The frame stays on the wall.
- A mirror seen in another mirror is plain silver.
- Each reflection means drawing the maze once more, so there are three at most, the nearest ones; the others are plain
  silver, or still water. If the game does not run smoothly, turn them off in "Options" → "Graphics".

Where they go is in `placeReflections` (`src/core/prop.cpp`); how they are drawn, in `src/render/reflection.h`, and the glass
and the water, in `kMirrorFragment` (`src/render/shaders.h`).

### Cheats

They are in "Options" → "Cheats", from the main menu or in the middle of a run, in a list with their codes and what each
one does. You can also type the codes while you play, without opening anything, as in DOOM. Typing a code again turns the cheat off.

| Cheat | Code | What it does |
|---|---|---|
| God mode | `IDDQD` | guards and spiders follow you, but cannot hurt you |
| Walk through walls | `IDCLIP` | you fly through walls and closed doors, even in levels with gravity |
| All the keys | `IDKFA` | every door opens when you get close |
| Endless hint | `IDMYPOS` | the way is always shown, and costs no time |
| Whole map | `IDDT` | the [map](#the-map) shows the whole maze, guards and secret doors included; what you have not seen, in gray |
| All levels open | `IDCLEV` | opens every level; the code also takes you to the list |
| Endless ammo | `IDFA` | all the weapons, in any level, and they never run out |
| Guided flight | `IDFLY` | you fly to the exit by yourself, and nobody sees you or touches you |
| Guiding arrow | `IDGPS` | an arrow at the top of the screen points where to go next |
| Game speed | | from 50 % to 200 % |

In DOOM, `IDMYPOS` tells you where you are; here, where to go next.

- A level finished with cheats counts as finished and opens the next one, but the crystal and time stars and the
  record do not count. "All levels open" is the exception: it changes nothing in a run.
- If you use a cheat at any moment, it counts for that whole run; the top of the screen says so. Turn the cheats
  off and restart the level for a clean run.
- They stay on until you turn them off or close the game. They are not saved.
- The guided flight is for testing a maze. It goes the way of the hint: first to the keys, the levers or the idol it needs,
  then to each door, and then to the exit. It does not go through walls. If you press a key to move, you fly the way you want,
  and when you let go it carries on from there. If there is no way to the exit, it says so and stays still. How it steers is
  in `src/core/pilot.cpp`.
- The guiding arrow goes the same way, but you do the moving, and guards still see you. It takes the color of the key, lever
  or door it leads to, and gold for the idol and the exit; below, it says how many steps are left, and "go up" or "go down".
  It points along the passages, never through a wall, and around the holes in the floor.

To add one, start with `src/core/cheats.h`.

### Sound

Headphones are recommended: the sound helps you find your way. If you can't hear it, you can [read it](#written-sounds).

"Options" → "Sound" has four volumes: the general one, the effects, the voices and the music. You hear each change as you make it.

- The exit sings. You hear it from about ten cells away along the path, from the side you would reach it by.
  If there is a closed door in between, it is silent.
- Long, straight corridors have an echo and a light breeze. Bends do not.
- While you are being chased the music gets quieter by itself, so that you can hear the guard's hum.
- The people speak, in the language of the game: your [friend](#a-friend), the explorers, the [people to rescue](#people-to-rescue) and the [innocent ones](#innocent-people). What they say is also written
  on the screen. With "Voices" off, you only read it.
- Each monster has its own voice. It roars when it sees you, growls now and then, complains when it is hit and cries out
  when it dies. You hear it from the side it would come from.
- Doors, lifts, secret walls, fireballs and nail traps also sound from where they are. The floor that burns and the [broken cables](#broken-cables) crackle and the
  toxic water bubbles and the [toxic gas](#toxic-gas) hisses, a few cells away; the [currents](#currents) rush, and [fountains](#fountains) are heard from further.
- Under water there are only bubbles, and the music comes through muffled.
- "Music style" changes the kind of music: heavy metal, which is the one it starts with, thrash metal (faster),
  doom metal (slow and heavy) or calm, long chords in the background. In the first three each level has its own song,
  always the same.
- A level, or part of it, can ask for its own music, or for silence, and have its own [sounds](#sounds-and-music). "Music chosen by each level" → "No"
  always leaves yours.

No music is recorded. The game plays the strings, the amplifiers and the drums itself. The riffs are ours, written as text at
the top of `src/audio/metal_tune.cpp`: adding one takes one line, and the comment there explains the letters.

The voices, the cries, the shots and what moves, breaks or burns are recordings, in `assets/sounds`, and go inside the
program when you build it. Nobody has read the phrases aloud: a program,
[Piper](https://github.com/OHF-Voice/piper1-gpl), says them. What breaks comes from a [pack by
rubberduck](https://opengameart.org/content/75-cc0-breaking-falling-hit-sfx), and the rest, from
[Freedoom](https://freedoom.github.io), like the drawings. `tools/make_sounds.py` makes them all: run it again if you
change a phrase in `src/core/talk.cpp` or its translation. All the other sounds are computed when the game starts.

### Written sounds

"Options" → "Sound" → "Written sounds" writes on the left of the screen what you would hear, with an arrow: "Hum of guards", "Guard: growl",
"A door opens". It is off until you turn it on.

- The arrow points where you would hear it from, the way it reaches you along the corridors: up is in front of you, and down, behind you.
  If it is above or below, it says so.
- The strongest is written brighter. What you could hardly hear is not written, so it does not tell you more than your ears would.
- There are up to five at once. One that sounds again keeps its line, and each goes away soon after it stops.
- The weather of a whole zone, such as the rain of a courtyard, is not written: it comes from everywhere. Neither is the noise you make yourself.
- They also appear over the map, in the [recordings](#recordings) and in the [videos](#videos).

What each sound is called, and which ones stay, is in `src/core/caption.cpp`; how they are drawn, in `src/game/caption_view.cpp`.

### Graphics

"Options" → "Graphics". From the pause menu you see the maze behind while you change them.

| Setting | What it does |
|---|---|
| Quality | Low, Medium or High: sets the next five at once. If you then change one of them, it says "Custom" |
| Resolution | how many pixels the maze is drawn with, out of a hundred of those it takes up: from 50 to 150. Texts and menus are always sharp |
| Smooth edges | samples per pixel (MSAA): none, 2, 4 or 8 |
| Reflections | in [mirrors and puddles](#mirrors-and-puddles) |
| Fog | full, with moving wisps, or simple, smooth and still. Both hide the same, so nobody sees more than anybody else; that is why it can not be turned off. It is the same for [gas](#toxic-gas). In mazes with [deep water](#water) it is always full |
| Glow | a halo around lamps, fire, plasma and everything very bright |
| Brightness | with less than 5, darker; with more, dark places are easier to see |
| Soft flashes | takes away the bursts of light: gunshots and explosions light up much less, the white of the [teleporters](#teleporters) is faint, and [failing](#failing-lamps) and [loose](#loose-lamps) lamps go on and off little by little. It helps if they bother you, but it does not promise to be safe for people with photosensitive epilepsy |
| Sway when dizzy | the view tilts and ripples when the [toxic gas](#toxic-gas) makes you dizzy. Without it, you only see double |
| Blood at low health | the blood at the edges of the view and the heartbeat when you have [one heart left](#low-health-and-falling). With soft flashes, the blood does not throb |
| Field of view | degrees from top to bottom, from 50 to 95. The usual 75 are about 107 from side to side on a 16:9 screen. If moving makes you dizzy, try more |
| Screen | in a window, or full screen, which is also `F11`. Full screen does not change the resolution of the monitor, so switching to another program is instant |
| Window size | the usual ones that fit on your screen. You can also drag the edges, and it opens the next time as you left it |
| V-Sync | waits for the screen to show each frame. Without it the image can tear, but it answers a bit sooner |
| Frame limit | frames per second at most. With 30, a laptop gets less hot and the battery lasts longer |
| Show the fps | the frames per second, at the top left |

If the game does not run smoothly, lower the quality. On the laptop where it was measured, each frame takes in Low about a third of the
time it takes in High. What weighs most is the smooth edges and the resolution.

On a laptop with two graphics cards, the game asks for the powerful one, which draws the big mazes several times faster (the variables at the top of `src/base/program.cpp`).
It also uses more battery. You can choose the other one in Windows: "Settings" → "System" → "Display" → "Graphics", and add `mesh_maze.exe`.

These only change what you see: guards, distances and times are the same. In a game [with other people](#playing-together), each
computer has its own.

The maze is drawn on an image apart, with the chosen pixels, and then stretched over the window (`Renderer::draw`). The glow comes from that
image: its brightest parts are blurred and added on top (`src/render/bloom.cpp`). The menu is in `src/game/graphics_screen.cpp`, and what
each quality sets, in `kQualities` (`src/core/progress.cpp`).

## Build

You need [CMake](https://cmake.org) 3.21 or later and [MSYS2](https://www.msys2.org) in `C:\msys64`, with
these packages (from its UCRT64 terminal):

```
pacman -S mingw-w64-ucrt-x86_64-{gcc,make,sdl3,sdl3-ttf,enet}
```

From this folder, in any terminal:

```
cmake --preset release
cmake --build --preset release
ctest --preset release
```

`ctest` runs the tests in parts, several at a time: about a minute instead of seven.

To debug, the same with `debug`.

### Levels that come with the game

Next to the programs there is a `levels` folder, with two more inside:

- `campaign`: a copy of every maze of the game, one per file, to open in the editor and see how it is made. `L08M01-the-castle.txt` is the first maze of level 8, and
  `hotel-of-the-dead-01-late-arrival.txt`, the first one of [the hotel](#hotel-of-the-dead). The game doesn't read them.
- `extra`: levels and [packs](#packs) to give away with the game. The levels come from `levels/extra`, in this repository: copy there the file of a level of yours, and it goes in the next
  version. The packs are made from the folders in `packs`: each one becomes a ZIP, with its mazes in order of name and the title in `pack.txt`. If one of the mazes can't be finished, the
  build stops and says which. The game shows them all in [My levels](#my-levels).

When you build, `tools/export_levels.cpp` writes both.

If you open one of them in the editor and save it, it is saved as a new one in "My levels", and the original stays as it was.

### Share the game

`cpack --preset release`, after building, makes `build/release/package/Mesh Maze <version>.zip`: the game, the
[editor](#the-level-editor), their DLLs and licenses, the [`levels`](#levels-that-come-with-the-game) folder and a short `README.txt`. The other person unzips it and opens `mesh_maze.exe`; nothing has
to be installed. The version is in the first lines of `CMakeLists.txt`.

- The program is not signed, so Windows warns about it the first time: "More info" → "Run anyway".
- It needs a real graphics driver. In a virtual machine or in Windows Sandbox, a message says that OpenGL 3.3 is
  missing.

## Where to start reading the code

1. `src/core/level.cpp`: the list of levels. Adding one takes one line, plus its translation in `language.cpp`.
   The ones drawn by hand are in `src/core/handmade_levels.cpp`, in the same format as your own levels: you can
   copy one into a file, change it with the editor and bring it back.
2. `src/core/blueprint.h`: the plan of a level, everything that exists before you start playing.
3. `src/core/session.cpp`: what happens during a run.
4. `src/game/app.cpp`: how it all comes together in each frame.
5. `src/net/lockstep.h`: how several computers play the same game. And `src/core/versus.h` and `src/core/horde.h`: how they play in the arenas.
   `src/core/descent.h` is the descent, for one person.
6. `src/editor/editor.cpp`: what each editor tool does. The program is `src/editor/editor_app.cpp`.
7. `src/render/shaders.h`: how the walls are painted. It is the most technical part.

[schema.md](schema.md) says what is in each file. It is in Spanish, like the code comments.

Each folder of `src` is a library, with its own `CMakeLists.txt`, and the game and the editor are the two programs made with them. `src/base` knows nothing
about mazes: it opens the window, runs the main loop, draws in 2D, and has the menus and the scripts below. For another game, copy that folder and
`cmake/parts.cmake`, and write a class like `App`, with `Program` (`src/base/program.h`) as its base.

### Languages

In the code, the texts the player sees are written in English and inside `tr`: `tr("Play")`. The translation
goes in `src/core/language.cpp`. A test searches the code for untranslated texts and fails if any is missing.
Another language needs its own table in that file and its name in `kLanguageNames` (`src/game/screens.cpp`).

## Test the game without touching it

`mesh_maze.exe --script script.txt` plays by itself, without showing the window, and saves screenshots. The
commands are in `src/base/script.h`. A script makes no noise and does not touch the saved progress. The editor has `--script` too.

`mesh_maze_play level.txt` tries out a maze with the simulated player of the tests, in the four difficulties: straight to the way out, and again for everything there is.
It says how long it takes and how many times it is caught. There are mazes that need an idea it does not have, so if it gets stuck, try that one yourself.

`python tools/take_photos.py` takes the photos at the top of this page again, and with a maze, a cell and a file, any other. It needs Pillow.

## Things you might not expect

- Progress and options are saved in `%APPDATA%\Mesh Maze\progress.txt`, as text. Deleting it starts from
  zero; your own levels, the ghosts and the recordings are separate, in the `levels`, `ghosts` and `recordings` folders next to it. With
  `--data other/progress.txt`, everything goes to that folder, also the videos and the photos. The file used to be called `progreso.txt`: the
  game renames it by itself when it opens.
- The same seed gives the same maze as in the web version. A test guards this: if the generator changes, all
  the levels change. With guards or doors they do not match, because passages are opened and closed.
- The game advances in fixed steps of 1/120 s, so it runs the same on any screen.
- The textures of the walls, the objects and the music have no files: the code computes them. The landscape is computed too,
  as it is drawn. The only images are the ones of the creatures, the weapons, the barrels and the other things you pick
  up, and the only recordings, the ones in `assets/sounds`.
- The text uses the Windows fonts (Segoe UI).
- It has only been tested on Windows. It needs a graphics card with OpenGL 3.3.

## License

[MIT](../LICENSE). `third_party/doctest` has its own, also MIT, next to it, and so does ENet, which plays over the network, in `third_party/enet`. The drawings in
`assets/sprites` are from the Freedoom project, all but the heart, the axe, the knife, the bottles, the grenades, the smoke bombs, the gas mask and the sight of the rifle, under a BSD license that is in the same folder. Those in `assets/sounds` also
have their own licenses, all of them free, in that folder.
