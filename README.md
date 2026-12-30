# Zorlduh

A top-down action-adventure built on the [Polyrhythm engine](https://github.com/RetroPlusPlus/Polyrhythm),
and the start of a library of reusable components for it.

Polyrhythm gives a game low-level primitives — tiles, palettes, sprites, layers at depths — and a frame
that is described whole, as data, every tick. Zorlduh builds the layer above those primitives: the
pieces nearly every game of its kind needs, each written as a self-contained component that can leave
this repository and be used by another game on the engine. The game is where those components are
proven.

It runs at Game Boy Color resolution (160×144) on a 60 Hz tick, in a world of areas of any size, each its
own map, grouped into layouts — an overworld, a dungeon — and joined by the doors, stairs and open walls
between them, with a camera that follows the player through them.

**Status: early.** The build stands up and opens the game's window, the layer kit that every on-screen
component goes through is in place and tested, the placeholder art and maps load at startup, and the
player walks an overworld of five areas, a dungeon of five rooms and a forest of seven: through doors,
which scroll the next area in; down stairs, which fade to the next; and across open walls, where the
next room is simply there and the player walks on — in the forest from room to room, each one a
different case of how the camera follows. Areas are drawn in layers: the player walks along a path,
under a forest canopy and into the shade of a cave mouth. The HUD strip shows the current area's name,
typed out letter by letter each time the player enters an area. A wooden sign in the meadow and a stone
rock beside the dungeon door can be read: their messages type out in a box framed in wood or stone that
grows out of its middle and shrinks back into it, a page at a time, while the world holds still. In the
shrine, six signs each open their message box in a different way: growing, clipped, squashed, faded,
slid up from below, or standing still. The game opens on a title screen with a menu, and Start pauses
the world under another: options for how fast messages type and how the menus' windows open, nested a
menu over a menu, and a list of every area, a page at a time, that puts the player in the one chosen.
In the field a guard paces before a gate across the way down into the forest and blocks the player's
way; a pressure plate raises an alarm, and two chests hold a pass and twenty coins, counted in the HUD
strip. Shown the pass, the guard steps aside and the gate opens. In the lake two enemies wander; the
player's sword sweeps from its side round to straight ahead with a swish behind it and knocks them back, two hits each, and their
touch takes half a heart and leaves the player flickering and out of reach for a moment. When the last
heart is gone, a new game starts. The hearts are shown in the HUD strip in half-heart steps, and a fallen
enemy leaves a heart that gives one back. Every swing, hit, kill, touch, and heart taken sounds, as does
the game over; the menus sound each move, choice, and opening, and a message sounds each letter as it
types.

## Progress

- [x] **Build** — the engine as a submodule, a lean Release executable, a GoogleTest suite
- [x] **Layer kit** — sprite, tile, raster and image layers that gather components onto the screen
  ([`modules/LayerKit/`](modules/LayerKit/README.md))
- [x] **Top-down movement** — walkers moved by the pad, by a heading or along the engine's routes, in eight
  or four directions with four or eight sprite directions; collision shapes and maps, facing, walk
  animations ([`modules/TopDownMovement/`](modules/TopDownMovement/README.md))
- [x] **Text** — fonts from glyph sheets, wrapped and typed-out text
  ([`modules/TextKit/`](modules/TextKit/README.md))
- [x] **Windows** — boxes of any size from border sheets, opening and closing in five styles, message
  boxes
  ([`modules/WindowKit/`](modules/WindowKit/README.md))
- [x] **Menus** — menus as trees of items, a cursor on a grid that repeats while held, pages and
  scrolling, menus opening over menus, each in a window
  ([`modules/MenuKit/`](modules/MenuKit/README.md))
- [x] **Scripts** — scripts written in C++ as rules over programs, run a little each tick by a script
  processor that hands back what each one asks for, with typed values and commands the game handles
  ([`modules/ScriptKit/`](modules/ScriptKit/README.md))
- [x] **Camera** — a camera value, the follow law, pans
  ([`modules/CameraKit/`](modules/CameraKit/README.md))
- [x] **World** — layouts of areas with their own maps and art, each area drawn in layers at depths the
  game gives with named slots for the things moving in it, openings that scroll, fade or join seamlessly
  to the next area, the camera within an area and across a seam, the world confined to its part of the
  screen; and the scene, the whole world run for a game that hands its camera over — the actors written
  in the world, one followed by the camera, the rest carried through the openings their reach allows
  ([`modules/WorldKit/`](modules/WorldKit/README.md), [scene](modules/WorldKit/docs/scene.md))
- [x] **Actor kit** — actors declared as values and spawned at any time, moved by walkers of the game's
  choosing, with values of their own, triggers and scripts, all run by one call a tick, reporting where
  they are and their sprites when asked; a part of WorldKit
  ([`modules/WorldKit/`](modules/WorldKit/README.md#actors))
- [x] **Combat kit** — bodies, strikes, and moves on a timeline for actors that fight, each strike out
  through ticks of its own, the contact between them, and hitstop, knockback, stun, and invincibility; a
  part of WorldKit, run by the scene
  ([`modules/WorldKit/`](modules/WorldKit/README.md#combat))
- [x] **Assets** — generated placeholder art and the struct that loads it
- [x] **Player** — walking, collision, facing, animation
- [x] **Areas** — an overworld of five areas, a dungeon of five rooms and a forest of seven, joined by
  doors, stairs and open walls; the player goes between them, over a path, under a canopy and under the
  rock of a cave mouth
- [x] **Signs** — a sign and a rock read with Interact, each in a border of its own
- [x] **Title screen and pause menu** — START, CONTINUE and OPTIONS; RESUME, OPTIONS, WARP and TITLE
- [x] **Actors** — the player, the signs, and a guarded gate's cast as actors run by scripts: a guard,
  two chests, a pressure plate, and the gate
- [x] **Combat** — a sweeping sword and its swish, two enemies in the lake, knockback, invulnerability with a flicker,
  death and a new game
- [x] **HUD and pickups** — the hearts in half-heart steps in the HUD strip, and a heart left by every
  fallen enemy
- [x] **Sound** — a sound for each of the fight's events and the game over, for every menu's moves and
  choices, and for a message as it opens, types, and turns its pages

## Building

Requirements are the engine's: CMake 3.28+, a C++20 compiler (GCC 13+, Clang 16+, AppleClang 15+ or
MSVC 19.38+), and the engine's build-time shader toolchain — see the engine's
[build guide](https://github.com/RetroPlusPlus/Polyrhythm/blob/main/docs/guide/build-and-consume.md).
The placeholder art and tones under `assets/` are written by `tools/placeholder_art.py` and
`tools/placeholder_audio.py` (Python 3); `--check` on either confirms the committed files are what it
writes.

```sh
git clone --recurse-submodules https://github.com/RetroPlusPlus/Zorlduh.git
cd Zorlduh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
./build/zorlduh
```

The default build type is Release.

## License

Zorlduh and every module under `modules/` are licensed under the [MIT License](LICENSE); each module
carries its own copy so it can be taken on its own. The Polyrhythm engine they depend on is licensed
separately — PolyForm Noncommercial, with a commercial license available — under its own terms in
[`LICENSE`](https://github.com/RetroPlusPlus/Polyrhythm/blob/main/LICENSE) and
[`LICENSING.md`](https://github.com/RetroPlusPlus/Polyrhythm/blob/main/LICENSING.md). Nothing here runs
without the engine, so using the modules means using the engine under its license.

## Documentation

- [`docs/DESIGN.md`](docs/DESIGN.md) — what the project is, the screen and world model, the constraints
  every system keeps.
- [`docs/FEATURES.md`](docs/FEATURES.md) — every feature and its status.
