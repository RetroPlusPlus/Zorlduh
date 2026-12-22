# CombatKit

**Date:** 2026-12-18
**Status:** In testing — the module, its tests, and its guide pages are in place; WorldKit's scene runs it,
an example program, a boxing gym, shows it, and the game's combat is built on it (`combat`).

## Concept

CombatKit is the part of the WorldKit module for actors that fight. It reduces a fight to a few primitives
that compose for any genre — a top-down adventure's sword, an action game's combo, a fighting game's
hitstop:

| Primitive | What it is |
|---|---|
| a body | a box that strikes hit, of one team |
| a strike | a box that hits the bodies of the teams it lists |
| a hazard | a strike of a fighter's own, out on every tick |
| a move | startup, active, and recovery ticks, with strikes out through the active ones, and the ticks in which another move may start over it |
| a start | a member of the game's input that starts a move |
| a contact | one strike meeting one body, reported once a meeting |

An actor fights through a part it carries, a `CombatKit::Fighter`. One call a tick, `CombatKit::tick`,
right after ActorKit's, starts moves, places every body and strike, finds the contacts, and applies what
each strike and body declares. On WorldKit's scene that call is the scene's: a game writes its fighters in
the world and reads them through `scene.fighters()`. What a hit means — health, death, a drop, a sound —
is the game's, in the actors' scripts and its own code.

## Design decisions

- **The module reports contact; the game decides what contact means.** A hit sets off `CombatKit::Hurt` on
  the struck and `CombatKit::Hit` on the striker, each with the side the other actor lies on, and writes
  the strike's payload, a number, to a value the struck fighter names. Health and death are a `Hurt`
  script over that value.
- **Four reactions are the module's, each off by default.** A strike declares `hitstop` (both actors stop
  for a few ticks), `knockback` (the struck pushed away from the striker over some ticks, against walls,
  its facing kept), and `stun` (the struck stands, its moves waiting); a body declares `invincible` (out of
  play for some ticks after a hit). These land on an exact tick and move an actor against walls, and a
  script reacting to a hit runs a tick later.
- **Height and every other condition are expressions.** A body and a strike are in play while their `on`,
  an expression over the actor's values, holds: a jump, a shield, a boss's weak point opening, spikes
  switched by the game.
- **Boxes turn with their owner.** A body or a strike is a box for each way the actor faces; `Faced::turned`
  makes the other three from the one below, turned about the frame the caller gives. Every size is the
  caller's.
- **A strike can be out through ticks of its own.** A move's strike is out through its `during` ticks of
  the move, the active ticks by default: three strikes out one after another make a sword that sweeps
  through an arc.
- **Each time a move plays, it hits each body once.** Whichever of its strikes meets a body first hits it,
  and the move's other strikes pass that body over until the move plays again; a strike's `again` hits a
  body it stays on every so many ticks.
- **The module reads ActorKit and writes through three calls ActorKit offers.** `push` for knockback and
  for standing still, `raise` for `Hit` and `Hurt`, and `set` of the payload value. A hit's hitstop is
  reported by `Fighters::stopped`, and the freeze belongs to whoever runs the actors.
- **The scene runs it.** `WorldKit::Scene` keeps a `Fighters` set beside its actors, calls `CombatKit::tick`
  right after ActorKit's — both held while a scroll or a fade runs — and freezes an actor its fighters
  report stopped, from the next tick for the stop's length, whatever its awake rule says. A game on the
  scene writes nothing to wire combat; a game on ActorKit alone makes the call and the freeze itself.
- **Moves start from the input, from a script, or from the game.** A fighter's `starts` read members of
  the game's input on the tick of the press; `Fighters::begin` starts a move from a handler or the game's
  code. Buffering a press and reading a motion are the game's input code, which sets a start's member.
- **A pure level beneath.** `Faced`, the `Timeline` of moves, and the `Latches` that find contacts stand on
  the engine and ScriptKit alone, for a game that places its own boxes.

## Implementation details

| Part | Where |
|---|---|
| the pure level | `modules/WorldKit/include/CombatKit/` — `faced.h`, `move.h`, `latches.h` |
| the actor level | `modules/WorldKit/include/CombatKit/` — `triggers.h`, `fighter.h`, `fighters.h`, `tick.h` |
| the target | `CombatKit::CombatKit`, on `ActorKit::ActorKit`, defined in WorldKit's `CMakeLists.txt`; a game that includes `WorldKit/scene.h` links it |
| on the scene | `modules/WorldKit/include/WorldKit/scene.h`: `Scene::fighters()`, the tick's step 6, and the awake rule |
| the example | `modules/WorldKit/examples/gym/`, built as `WorldKit-example-gym`: a boxing ring of one area, its map and art read from PNGs, a boxer, a sparring partner, a heavy bag, a sandbag, and thrown medicine balls |
| the guide | WorldKit's one guide: `combat-kit.md`, `gym.md`, ten combat recipes in `how-to.md`, "Strikes and flicker" in `drawing.md`, combat in `scene.md`, and combat's parts of `concepts.md`, the index, `troubleshooting.md`, and `testing.md`; a "Combat" section of WorldKit's README |
| the tests | `tests/test_CombatKit.cpp`, and `tests/test_CombatKit_scene.cpp` for the scene running it |
| the game on it | the hero's sweeping sword and the lake's two enemies (`combat`, `docs/features/combat.md`) |

The gym, a fighter of each kind:

| Actor | Its fighter | What it shows |
|---|---|---|
| the boxer | a body out of play for a second after a hit; a jab whose last ticks are a cancel window into a hook; a hook with hitstop, knockback, stun, and a payload of 3 | starts from the input, a cancel window, the four reactions, `holds` |
| the sparring partner | a body out of play for 750 ms; a jab started by its script through `Fighters::begin`; a payload value | a move started by a script, invincibility and its flicker, `Hurt` by side |
| the heavy bag | a body in play while it hangs still, and a payload value; a mover of its own whose push leaves it in place | `on` over a value, a fighter that is a body alone |
| the sandbag | a hazard that crosses the floor | a hazard that moves |
| a medicine ball | a hazard on a thrown actor, removed by its `Hit` script or when it stops | a projectile, `Hit` |

The program counts the hits the boxer lands and takes from `contacts()`, draws each puncher's glove on
its strike's box while the punch is out and drops a flickering fighter's sprite, both through the scene's
`dress` function, and raises its own trigger on the boxer to throw a ball the way it faces.

| Do this in the gym | What you see |
|---|---|
| Z, then X in the jab's last ticks | the hook starts over the jab |
| X with the partner ahead | both freeze for a moment; the partner is knocked back, leans away, flickers, and scores 3 |
| punch the bag | it swings in place and scores; punches pass it while it swings |
| stand near the partner | it closes in and jabs; the boxer is knocked back and flickers |
| walk into the sandbag | it knocks the boxer back |
| C facing a way | a ball rolls that way, gone on a hit or at the ropes |

A tick of combat, in order: stops counted down; moves advanced and started; invincibility counted down;
every body and strike placed at the actor's position for the way it faces; contacts read area by area;
the reactions applied for each contact; the pushes for the next walk handed to ActorKit.

| Within one tick | When |
|---|---|
| a press starts a move | that tick |
| a strike meets a body | that tick, as a contact |
| hitstop, knockback, stun, invincibility | from the next tick |
| a script on `Hurt` or `Hit` starts | in the next tick's triggers step |
| what that script asks for is written | the tick after that |

## Open questions / future work

- **An input module** for a press kept through a move and for motion inputs.
