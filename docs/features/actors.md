# Actors

**Date:** 2026-12-18
**Status:** In testing — the hero, every sign, the rock, the guarded gate's cast in the field, the lake's
two enemies, and the heart each enemy leaves are actors of the game's scene; the hero and the enemies fight
as `combat.md` describes.

## Concept

The game runs its world as a `WorldKit::Scene`. The hero, every sign, and the rock beside the lake's dungeon
door are actors written in the world (`gameWorld`, `src/game/areas.cpp`), spawned into the scene's one set
when a game starts. The scene walks the hero by the pad, carries it through the openings, moves the camera
with it, and starts the scripts of the actor it faces when Interact is pressed. What a readable thing says
is its script: the script asks for the game's `say` command, and the game shows the message.

The field holds a guarded gate across its forest path, the way down into the forest. A guard paces before
it and blocks the hero's way. A chest in the field's northwest corner holds a pass, and one in its
northeast corner twenty coins, counted in the HUD strip. A pressure plate beside the guard's beat raises an
alarm. Shown the pass, the guard steps aside and the gate opens for good. Every one of them is an actor,
and everything they do is a script over values: the gate is a guarded obstacle built from every kind of
thing the game's scripts can do.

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
- **Actors affect each other through values alone.** The game's values — `HasPass`, `Coins`, `GuardAside`,
  `AlarmRaised`, `PassChestOpen`, and `CoinChestOpen` — are members of `GameState`, bound in
  `gameBindings`. A chest sets the pass; the guard reads it. The plate raises the alarm; the guard answers
  it. The guard stands aside; the gate reads that and opens. No script names another actor.
- **The plate runs its own scripts.** `pressWhile(Pressed, ActorKit::Touched)` keeps its look pressed while
  the hero stands on it, and `raiseAlarm` raises the alarm for five seconds on a touch while it is down.
  The plate lies on the `"underfoot"` actor slot, under the actors, so the hero is drawn over it.
- **One script function makes the script of each chest.** `chest(opened, text, gives)` starts on Interact
  from below, while `opened` is false: it sets `opened`, which shows the open lid and keeps the script
  from starting again, shows the chest's message, and does `gives` — `set(HasPass, true)` for one chest,
  `set(Coins, Coins + kCoinsInTheChest)` for the other.
- **The gate is a value's.** It is solid while `GuardAside` is false and drawn shut; once it is true the gate
  is drawn open and the hero walks through. It has no script.
- **The guard turns to the hero by heading toward the hero for one tick.** A walker faces the way it is
  pushed, and the hero stands against him, so `facePlayer` turns him and leaves him where he is. His talk
  and his alarm both `call` it.
- **The guard blocks within reach of his beat.** The hero's box coming within 48 pixels of his starts
  `blockTheGate`, which walks him along his row to stand level with the hero, held between his beat's
  ends, for as long as the hero stays within 64 pixels on both axes and in the field. His beat carries on
  from where it was held.
- **The guard steps aside away from the hero.** He walks along his row to the place aside on the side away
  from the hero, so the hero standing against him is never in his way, and stays there: `GuardAside` keeps
  his beat and his blocking from starting again, and his talk stops both as he goes.
- **The alarm's end starts his beat over.** `blockOnAlarm` holds his beat while the alarm is up and ends
  with `restart(patrol)`, so the beat starts from its first step, walking right.
- **Two scripts on one press speak in priority order.** While the alarm is up, Interact starts both
  `guardAlarm` (priority 1) and `guardTalk`; both ask for `say` on one tick, in that order, and the game's
  queue shows them one after another.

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
| the gate's places, names, and texts | `src/game/gate.h` |
| the game's values, the actors' own values, and `toward` | `src/game/scripting.h` |
| `GuardConfig`, `Guard`, `Chest`, `Plate`, and `Gate` | `src/game/actors.{h,cpp}` |
| the gate's scripts, one to a file | `src/game/scripts/` |
| the field's cast in the world | `gameWorld`, `src/game/areas.cpp` |
| the coin count in the HUD strip | `CoinCount`, `src/render/coin_count.{h,cpp}` |
| `HeartPickup`, the heart an enemy leaves, and its script `pickUpHeart` | `src/game/actors.{h,cpp}`, `src/game/scripts/pick_up_heart.h` |
| the guard, chest, plate, and gate sheets and palettes | `tools/placeholder_art.py`, `assets/gfx/sprites/`, `assets/palettes/sprites/` |
| the tests | `tests/test_gate.cpp`, `test_signs.cpp`, `test_signs_animation.cpp`, `test_player.cpp`, `test_areas.cpp`, `test_menus.cpp`, `test_area_name.cpp`, `test_assets.cpp` |

A tick in play, in order:

| Step | What happens |
|---|---|
| 1 | With a message showing, Interact finishes whatever the message is doing, and the tick ends there. |
| 2 | The scene ticks: the hero walks by the pad, Interact acts on the actor the hero faces, every awake script steps, and the camera follows the hero through any opening. Entering an area is an `AreaChanged` event. |
| 3 | With the box closed, the first message waiting opens, in the border of its material and its own style, at the speed TEXT set. |
| 4 | Start, outside a scroll or a fade and with the box closed, opens the pause menu. |

### The guarded gate

The field is 30×16 cells of 8 pixels; its forest path is the doorway in its south wall, columns 13 to 16.
The cast, written on the field:

```cpp
    std::vector<WorldKit::AreaActor>& field = world.layouts[Layout::Overworld].areas[Area::Field].actors;
    field.push_back(WorldKit::AreaActor{.name = std::string{kGuardName}, .actor = Guard(assets), .at = kGuardStart});
    field.push_back(WorldKit::AreaActor{.name = std::string{kPassChestName},
                                        .actor = Chest(assets, PassChestOpen, kPassChestText, set(HasPass, true)),
                                        .at = kPassChestAt});
    field.push_back(WorldKit::AreaActor{
        .name = std::string{kCoinChestName},
        .actor = Chest(assets, CoinChestOpen, kCoinChestText, set(Coins, Coins + kCoinsInTheChest)),
        .at = kCoinChestAt});
    field.push_back(WorldKit::AreaActor{.name = std::string{kPlateName}, .actor = Plate(assets), .at = kPlateAt});
    field.push_back(WorldKit::AreaActor{.name = std::string{kGateName},
                                        .actor = Gate(assets),
                                        .at = {.x = kGateLeft, .y = kGateY}});
```

| Name | Value | What |
|---|---|---|
| `kGateLeft`, `kGateRight`, `kGateY` | 104, 136, 120 | the gate's pixel columns, from its left edge to one past its right, and the top of its row |
| `kBeatLeft`, `kBeatRight` | 104, 120 | where the guard's position runs on his beat |
| `kGuardStart` | (104, 104) | the guard's start, his feet on the row above the gate |
| `kAsideLeft`, `kAsideRight` | 88, 136 | the places he steps aside to, clear of the gate's columns |
| `kNearGuard` | 48 | the gap between the hero's box and his that starts his blocking |
| `kBlockReach` | 64 | how near the hero stays, on both axes, for his blocking to go on |
| `kPlateAt` | (64, 96) | the plate, two cells left of the gate's columns |
| `kPassChestAt`, `kCoinChestAt` | (16, 8), (208, 8) | the chests, in the field's north corners |
| `kAlarmTime` | 5 s | how long the alarm stays up |
| `kCoinsInTheChest` | 20 | |

The game's values and the actors' own:

| Value | Type | Whose | What |
|---|---|---|---|
| `HasPass` | `bool` | the game's | the hero carries the pass |
| `Coins` | `int` | the game's | the coins the hero carries, shown in the HUD strip |
| `GuardAside` | `bool` | the game's | the guard has stepped aside, and the gate stands open |
| `AlarmRaised` | `bool` | the game's | the plate's alarm is up |
| `PassChestOpen`, `CoinChestOpen` | `bool` | the game's | each chest has been opened |
| `MessageShowing` | `bool` | the game's, read only | a message is queued or its box is on screen |
| `Heading` | `retropp::Dir` | the guard's | where his walker heads |
| `Pesters` | `int` | the guard's | how many times the hero has talked to him without the pass |
| `Pressed` | `bool` | the plate's | the hero stands on it |

The scripts:

| Script | Actor | Starts on | What it does |
|---|---|---|---|
| `patrol` | guard | the camera coming into the field, while he guards the gate | walks right to his beat's end, stands half a second, walks left to its other end, stands half a second, and goes round again |
| `blockTheGate` | guard | the hero's box within 48 px, while he guards the gate | walks along his row to stand level with the hero, held between his beat's ends, while the hero stays within 64 px on both axes and in the field; holds `patrol` |
| `guardTalk` | guard | Interact | turns to the hero; with the pass says so, steps aside away from the hero, sets `GuardAside`, and stops `patrol` and `blockTheGate`; without it says "Move along.", and from the third time "I SAID MOVE ALONG!"; holds `patrol`, `blockTheGate`, and `blockOnAlarm` |
| `guardAlarm` | guard | Interact, while the alarm is up; priority 1 | turns to the hero and says "Not now! The alarm is up!" |
| `blockOnAlarm` | guard | `AlarmRaised` becoming true, while he guards the gate | blocks the hero however far away while the alarm is up, then `restart(patrol)`; holds `patrol` and `blockTheGate` |
| `facePlayer` | guard | `call` alone | heads toward the hero for one tick |
| `chest(…)` | each chest | Interact from below, while unopened | sets its value, shows its message, and gives its contents |
| `pressWhile(…)` | plate | a touch | `Pressed` true while the hero stands on it |
| `raiseAlarm` | plate | a touch, while the alarm is down | the alarm up for five seconds |
| `read(…)` | each sign and the rock | Interact | shows its message |

The scripts show every kind of thing the game's scripts do:

| Shown | By |
|---|---|
| a trigger: interact, and from one side only | the guard; the chests, from below |
| a trigger: entering an area | the guard's beat |
| a trigger: coming near | the guard's blocking |
| a trigger: touch, on an actor walked over | the plate |
| a trigger: a value becoming true | the guard answering the alarm |
| criteria on a script | the beat and the blocking while he guards the gate; `guardAlarm` while the alarm is up |
| a script that runs once, held by the value it sets | the chests |
| typed values: a yes-or-no, a count, a direction | the pass and the alarm; the coins and his patience; his heading |
| the game's values read and set | the pass, the coins, the alarm, the guard aside |
| an actor's own values beside the game's | `Heading`, `Pesters`, `Pressed` |
| a branch, and a branch inside a branch | talking with and without the pass; his patience |
| arithmetic and a comparison on a value | his patience; the coins |
| a loop that runs for good; a loop with a condition | the beat; the blocking |
| `wait`, as a time and as ticks | the beat's half seconds and the alarm's five seconds; `wait(1)` |
| `call` | `guardTalk` and `guardAlarm` calling `facePlayer` |
| many scripts from one function | `chest(…)` on two chests; `read(…)` on eight readable things; `pressWhile` |
| a command | `say`, on eight readable things, two chests, and the guard |
| an expression with a function | `clamp(ActorKit::PlayerX, kBeatLeft, kBeatRight)`, `max(…)` |
| a script held, and carrying on where it was | talking to him mid-beat; the blocking |
| `stop` | stepping aside |
| `restart` | the alarm's end starting his beat over |
| two scripts on one trigger, in priority order | talking to him while the alarm is up |
| several scripts on one actor, side by side and held | the guard |
| an actor solid by a value, across an opening | the gate |
| a look chosen by values | the chests' lids, the plate, the gate |
| an actor spawned by a script, and a script removing its own actor | the heart an enemy leaves; the heart taken |

## Playing it

From the meadow, walk down the south road into the field.

| Do this | What you see |
|---|---|
| Watch the guard | He walks right along the row above the gate, stands half a second, walks left, stands half a second, and goes on. |
| Walk toward the gate | Within reach he walks along his row to stand level with you, held between the gate's ends, and keeps between you and the gate. |
| Walk away from him | Once you are well away he carries on with his beat from where he was. |
| Stand against him and press X | He turns to face you and says "Move along." |
| Press X at him twice more | "Move along." again, then "I SAID MOVE ALONG!", and so on after. |
| Step onto the plate left of the gate | The plate is pressed while you stand on it. The alarm is up for five seconds: he blocks you wherever you are in the field. |
| Press X at him while the alarm is up | "Not now! The alarm is up!", then "Move along." |
| Wait out the alarm | He walks right from where he stands, his beat started over. |
| Walk down into the gate past him | The gate stops you. |
| Open the chest in the northeast corner from below | "Twenty coins!"; the lid opens and the HUD strip reads COINS 20. Pressing X at it again leaves it as it is. |
| Press X at a chest from its side | The chest stays shut. |
| Open the chest in the northwest corner from below | "You found a pass."; the lid opens. |
| Stand against him and press X | "A pass! Go on through." He walks along his row away from you, clear of the gate, and the gate opens. |
| Walk down through the gate | The forest's edge scrolls in. |
| Come back up into the field | He stays where he stepped aside, and the gate stays open. |
| Pause, choose TITLE, then START | A new game: the chests shut, the gate shut, the guard on his beat, COINS 0. |

## The lake's enemies

Two enemies stand in the lake, `enemy-1` west of the pond and `enemy-2` east of it, each awake while the
lake is on screen. Each wanders on its own `Heading` through `wander` (`src/game/scripts/wander.h`): down,
left, up, and right, each leg 24 ticks of walking and 16 of standing. It walks through `SlowWalker`
(`src/game/slow_walker.h`), a TopDownMovement `Walker` that steps on every other tick of a heading and holds
its animation frame between, so each leg is 12 pixels and its two frames play at half speed. It is passable
and its walk goes through the hero; its fighting is in [combat.md](combat.md).

An enemy that dies leaves a heart where it stood: its `Hurt` script spawns a `HeartPickup`, an 8×8 actor at
the actor slot, passable, drawn as the full heart. The heart's script, `pickUpHeart`, starts on the hero's
`Touch`: it gives back one whole heart, up to three, asks for the game's `taken` command, which the game
reports as `PickupTaken`, and removes the heart ([hud-and-pickup.md](hud-and-pickup.md)).

## Open questions / future work

- **More enemies, and of more kinds,** with the game's own design.
