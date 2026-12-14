# CombatKit

**Date:** 2026-12-14
**Status:** In testing — the module, its tests, and its guide pages are in place; the scene runs it and an
example program shows it next, then the game's combat is built on it.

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
each strike and body declares. What a hit means — health, death, a drop, a sound — is the game's, in the
actors' scripts and its own code.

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
- **Each activation hits each body once.** A move entering its active ticks starts its strikes' meetings
  over; a strike's `again` hits a body it stays on every so many ticks.
- **The module reads ActorKit and writes through three calls ActorKit offers.** `push` for knockback and
  for standing still, `raise` for `Hit` and `Hurt`, and `set` of the payload value. Freezing is the game's:
  a hit's hitstop is reported by `Fighters::stopped`, and the game freezes the actor.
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
| the target | `CombatKit::CombatKit`, on `ActorKit::ActorKit`, defined in WorldKit's `CMakeLists.txt` |
| the guide | WorldKit's one guide: `combat-kit.md`, and combat's parts of `concepts.md`, the index, `troubleshooting.md`, and `testing.md`; a "Combat" section of WorldKit's README |
| the tests | `tests/test_CombatKit.cpp` |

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

- **The scene runs it.** `WorldKit::Scene` gains a `Fighters` set, calls `CombatKit::tick` after ActorKit's,
  and freezes the stopped by its awake rule.
- **An example program,** a boxing gym over art of its own: moves with a cancel window, hitstop, stun, a
  moving hazard, a thrown ball, and the contacts read by the program.
- **The game's combat:** the hero's sword, the enemies in the lake, the hearts lost, and the restart.
- **An input module** for a press kept through a move and for motion inputs.
