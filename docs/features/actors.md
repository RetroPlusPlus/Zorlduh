# Actors

**Date:** 2026-12-09
**Status:** In testing — the hero, every sign, and the rock are actors of the game's scene; a guarded gate's
cast and a wandering enemy are built on it next.

## Concept

The game runs its world as a `WorldKit::Scene`. The hero, every sign, and the rock beside the lake's dungeon
door are actors written in the world (`gameWorld`, `src/game/areas.cpp`), spawned into the scene's one set
when a game starts. The scene walks the hero by the pad, carries it through the openings, moves the camera
with it, and starts the scripts of the actor it faces when Interact is pressed. What a readable thing says
is its script: the script asks for the game's `say` command, and the game shows the message.

## Design decisions

- **The hero is written on the world.** It is a `WorldActor` in the start area, named `hero`
  (`kHeroName`), so it goes through every opening of every layout. The scene follows it, and `newGame`
  finds its id by that name.
- **A readable thing is an unseen actor on its cell.** Its box is one cell and it is passable: the area's
  map draws the sign or the rock, and the collision map holds the cell solid. ActorKit acts on the actor under the point one pixel past the middle of the hero's facing side,
  so a readable thing is read from every side.
- **One script function makes the script of each readable thing.** `read(text, material, style)`
  (`src/game/scripts/read.h`) starts on Interact, asks for `say`, and runs until the message's box has
  closed (`waitWhile(MessageShowing)`), so each press reads the thing once.
- **A message is a command.** `say(text, material, style)` asks the game to show a message. The game's
  handler puts it at the back of a queue in the game's state, and the tick opens the first message waiting
  once the box is closed, so messages asked for on one tick open one after another, in the order asked.
  The command reads and changes only what the handler does with it; a script waits on `MessageShowing`, a
  value the game binds, true from the tick a message is queued until its box has closed.
- **A message opens on the tick after the press.** A script started by Interact asks for its message in
  the last step of that tick; the scene writes the request at the start of the next tick, and the box
  opens at the end of it. The world holds still under the message from the tick after that. At 60 ticks a
  second the step is out of sight.
- **The whole world holds still under a message or a menu.** The tick skips the scene, so every actor,
  script, and wait stays where it is.
- **A new game is a new scene.** `newGame` builds the state; `returnToTitle` replaces it with a new one,
  keeping the message speed and the menus' window style.
- **WARP moves the hero by hand.** `Actors::moveTo` puts it in the chosen area, the camera is put there on
  its box, and the hero is shown fresh, so it appears where it lands.

## Implementation details

| Part | Where |
|---|---|
| the input actions and the `Input` value the tick and the actors read | `src/game/controls.h` |
| ActorKit's triggers for the scripts, `MessageShowing`, the `say` command, `Message`, `gameBindings`, and `gameHandlers` | `src/game/scripting.{h,cpp}` |
| the readable thing's script | `src/game/scripts/read.h` |
| `kHeroName`, `Hero`, and `Readable` | `src/game/actors.{h,cpp}` |
| the world's actor entries | `gameWorld`, `src/game/areas.cpp` |
| `GameState` (the scene, the hero's id, and the message queue), `newGame`, and `tick` | `src/game/sim.{h,cpp}` |
| the frame: the scene's layers, the HUD, the message box, the pause menu, and the scene's fade | `src/main.cpp` |
| the tests | `tests/test_signs.cpp`, `test_signs_animation.cpp`, `test_player.cpp`, `test_areas.cpp`, `test_menus.cpp`, `test_area_name.cpp` |

A tick in play, in order:

| Step | What happens |
|---|---|
| 1 | With a message showing, Interact finishes whatever the message is doing, and the tick ends there. |
| 2 | The scene ticks: the hero walks by the pad, Interact acts on the actor the hero faces, every awake script steps, and the camera follows the hero through any opening. Entering an area is an `AreaChanged` event. |
| 3 | With the box closed, the first message waiting opens, in the border of its material and its own style, at the speed TEXT set. |
| 4 | Start, outside a scroll or a fade and with the box closed, opens the pause menu. |

## Open questions / future work

- **A guarded gate in the field:** a guard who paces and blocks, two chests, a pressure plate and its
  alarm, and a gate held shut until the guard steps aside, each of them scripts over values.
- **A wandering enemy,** with combat.
