# Actors reference

Every type and function of `actor.h`, `actors.h`, `config.h`, and `tick.h`: the actor value, a set of live
actors, the config you hand ActorKit, and the tick that runs them. Triggers are in
[triggers.md](triggers.md), values and commands in [scripts.md](scripts.md), movers in
[movers.md](movers.md), and looks and sprites in [drawing.md](drawing.md).

```cpp
#include "ActorKit/actor.h"    // Actor, Id, kNoId, Side, ScriptRef, Scripts, ActionRow, Actions, AnyPart, Parts
#include "ActorKit/actors.h"   // Confinement, Actors
#include "ActorKit/config.h"   // Config, AnyBindings, AnyHandlers
#include "ActorKit/tick.h"     // tick
```

`tick.h` includes the other three. A game that runs its world as a [scene](scene.md) reaches the set
through `scene.actors()`, where every member below works as written, and the scene calls `tick` for it.

## Contents

- [Overview](#overview)
- [`Actor`](#actor)
- [`Id`, `kNoId`](#id-knoid)
- [`Side`](#side)
- [`ScriptRef`, `Scripts`](#scriptref-scripts)
- [`ActionRow`, `Actions`](#actionrow-actions)
- [`AnyPart`, `Parts`](#anypart-parts)
- [`Confinement`](#confinement)
- [`Actors`](#actors)
  - [Constructor](#constructor)
  - [`spawn`](#spawn)
  - [`remove`](#remove)
  - [`player`](#player)
  - [`confinement`](#confinement-1)
  - [`freeze`, `wake`, and `frozen`](#freeze-wake-and-frozen)
  - [`has`, `size`, and `ids`](#has-size-and-ids)
  - [`place`, `position`, `box`, and `facing`](#place-position-box-and-facing)
  - [`touching`](#touching)
  - [`moveTo`](#moveto)
  - [`key` and `fresh`](#key-and-fresh)
  - [`get` and `set`](#get-and-set)
  - [`part`](#part)
  - [`act`](#act)
  - [`push`](#push)
  - [`raise`](#raise)
  - [`processor`](#processor)
  - [Copying](#copying)
- [`Config`](#config)
- [`AnyBindings`, `AnyHandlers`](#anybindings-anyhandlers)
- [`tick`](#tick)

## Overview

A gate that opens when the hero faces it and presses Interact. The declarations, at namespace scope:

```cpp
struct Input {
    TopDownMovement::DirectionalInput move;
    bool interact = false;
};

struct State {
    ActorKit::Actors actors;
    WorldKit::Camera camera{0, 0};
    bool gateOpen = false;
};

const ScriptKit::Value<bool> GateOpen;
const ScriptKit::Script open{.name = "open", .on = ActorKit::Interact, .body = {set(GateOpen, true)}};

ActorKit::Actor Gate() {
    return {.slot = "actors",
            .box = {.x = 0, .y = 0, .width = 8, .height = 16},
            .solid = !GateOpen,
            .look = {{GateOpen, gateOpenLook}, {gateShutLook}},
            .scripts = {&open}};
}

ActorKit::Actor Hero() {
    return {.slot = "actors",
            .solid = true,
            .mover = ActorKit::movedBy<TopDownMovement::InputWalker>(heroWalk, &Input::move),
            .actions = {{Action::Interact, &Input::interact}}};
}

const ScriptKit::Bindings<State> bindings{{GateOpen, &State::gateOpen}};
```

At startup, then each tick, and each frame:

```cpp
const ActorKit::Config config{.world = &world, .interactAction = Action::Interact, .bindings = &bindings};

State state{.actors = ActorKit::Actors{engineConfig}};
const ActorKit::Id hero = state.actors.spawn(Hero(), {.layout = 0, .area = 0}, {40, 44});
state.actors.player(hero);
state.actors.spawn(Gate(), {.layout = 0, .area = 0}, {60, 40});

// Each tick.
ActorKit::tick(state.actors, config, state.camera, readInput(in), state);

// Each frame: the sprites of the area on screen at its "actors" slot.
const LayerKit::Sprites sprites = ActorKit::Sprites(state.actors, config, {.layout = 0, .area = 0}, "actors", state);
```

| Name | What it is in your program |
|---|---|
| `world` | your validated `WorldKit::World`, whose area 0 of layout 0 has an `"actors"` slot |
| `engineConfig` | your `retropp::EngineConfig`, whose `timing` sets how long a script's `wait(1s)` is |
| `heroWalk` | a `TopDownMovement::WalkerConfig` with an 8 × 8 collision box |
| `gateOpenLook`, `gateShutLook` | `ActorKit::Look`s |
| `Action` | your enum of input actions, with `Interact` |
| `readInput`, `in` | your function from the engine's `retropp::InputState` to your `Input`, and the tick's input |

The hero, held right, walks to x = 52 and stops with its box against the shut gate. Pressed with
Interact while it faces the gate, the gate's script starts and asks for `GateOpen`; on the next tick the
value is written, the gate turns passable and shows its open look, and the hero walks on through it.

## `Actor`

```cpp
struct Actor {
    std::string slot;
    retropp::IntRect box{};
    ScriptKit::Expr<bool> solid = false;
    ScriptKit::Expr<bool> solidToPlayer = true;
    OwnValues ownValues;
    Looks look;
    Scripts scripts;
    Mover mover;
    Actions actions;
    TriggerKinds setsOff;
    Parts parts;
};
```

What a kind of actor is. Build one value per kind, after the art is loaded, and hand it to
[`Actors::spawn`](#spawn), or write it in the world for a [scene](scene.md), once for each actor you
want. A function that returns an `Actor` describes a family of them: `Hen(brown)`, `Hen(white)`.

```cpp
const ActorKit::Actor chest{
    .slot = "actors",
    .box = {.x = 0, .y = 8, .width = 16, .height = 8},
    .solid = true,
    .ownValues = {{Opened, false}},
    .look = {{Opened, chestOpen}, {chestShut}},
    .scripts = {&openChest},
};
```

`Opened` is a `ScriptKit::Value<bool>`, `chestOpen` and `chestShut` are `ActorKit::Look`s 16 pixels
square, and `openChest` is a `ScriptKit::Script`. The box is the bottom half of that art, so a walker
stops at the chest's base and passes in front of its lid.

| Field | Meaning | Default |
|---|---|---|
| `slot` | The slot its sprite is reported under: [`Sprites`](drawing.md#sprites) returns the actors of one slot. In a WorldKit world it names one of its area's `actorSlots`. | `""` |
| `box` | The rectangle that collides, is touched, and is acted on, relative to the actor's position. An actor with a mover takes its box from the mover. | empty |
| `solid` | Whether walking actors stop against the box: `true`, `false`, or an expression over the actor's values, worked out every tick. | `false` |
| `solidToPlayer` | Whether its own walk stops against its set's [player](#player) while the player is solid: `true`, `false`, or an expression over the actor's values, worked out every tick. `false` lets it walk through the player. | `true` |
| `ownValues` | The values each actor spawned from this one holds an instance of, each with its starting worth ([scripts.md](scripts.md#ownvalue-ownvalues)). | empty |
| `look` | What it shows: one `Look`, or a list of looks with conditions ([drawing.md](drawing.md#lookrule-looks)). | empty: the mover's frame |
| `scripts` | Its scripts ([`Scripts`](#scriptref-scripts)). | empty |
| `mover` | What moves it, made by [`movedBy`](movers.md#movedby). | empty: the actor stays where it is put |
| `actions` | The actions it performs on the actor it faces ([`Actions`](#actionrow-actions)). | empty |
| `setsOff` | The touch and near triggers its body sets off in other actors ([triggers.md](triggers.md#the-detections)). | empty |
| `parts` | Values of any type it carries for other modules and your game, read back by type with [`Actors::part`](#part) ([`Parts`](#anypart-parts)). | empty |

Watch for:

- **Initializer order.** C++ takes designated initializers in declaration order: `slot`, `box`,
  `solid`, `solidToPlayer`, `ownValues`, `look`, `scripts`, `mover`, `actions`, `setsOff`, `parts`.
- **`solidToPlayer` covers the actor's own walk.** Whether the player stops against the actor is its
  `solid`. A hen with `.solid = true, .solidToPlayer = false` walks through the hero, and the hero stops
  against the hen; give it `solid` false as well for the two to pass through each other both ways.
- **A box beside a mover.** Leave `box` empty for an actor with a mover: it takes the bounds of the
  mover's collision shape. `spawn` throws `std::invalid_argument` for an actor with both.
- **An empty box.** Touch, Interact, and solidity all work through the box, so give a box to every actor
  that is touched, acted on, or solid. A solid actor with an empty box stops walkers at the one pixel of
  its position.
- **A slot is drawn by a call.** Each slot name you use needs a `Sprites` call for it in your frame; a
  [scene](scene.md#drawing) draws every slot its areas declare.
- **Copies are cheap and independent.** A copy shares the scripts given by value and what `movedBy`
  captured.

## `Id`, `kNoId`

```cpp
using Id = std::uint32_t;
inline constexpr Id kNoId = 0;
```

The number that names one live actor of a set. `spawn` returns it, and every `Actors` member that asks
about an actor takes it.

```cpp
const ActorKit::Id chestId = state.actors.spawn(chest, {.layout = 0, .area = 2}, {64, 40});
```

| Rule | What it means |
|---|---|
| ids count from 1, in spawn order | the first actor of a set is 1 |
| each id is handed out once | after `remove`, the id stays retired, so an id you kept names the one actor for its whole life |
| `kNoId` is 0 | it stands where an id is absent: `player()` before you record one, `scene.following()` before `follow` |
| each set counts on its own | two `Actors` values both have an actor 1 |

## `Side`

```cpp
enum Side : int { Any, Above, Below, Left, Right };
```

The side of an actor an action comes from, named in a script's `from` to start that script from one side
alone.

```cpp
const ScriptKit::Script ring{.name = "ring", .on = ActorKit::Interact, .from = ActorKit::Below,
                             .body = {set(BellRung, true)}};
```

`BellRung` is a `ScriptKit::Value<bool>`.

| `from` | The acting actor stands | And faces |
|---|---|---|
| `ActorKit::Any` (the default) | on any side | the actor |
| `ActorKit::Above` | above it | down |
| `ActorKit::Below` | below it | up |
| `ActorKit::Left` | to its left | right |
| `ActorKit::Right` | to its right | left |

- **`Side` is a plain enum,** so its enumerators convert to the `int` that `ScriptKit::Script::from` is.
- **A side applies to `ActorKit::Interact`** and to triggers of your own bound to `actedOn`. A script on
  touch, near, enter, or becomes keeps `from` at `Any`: with a side set, that script stays off.

## `ScriptRef`, `Scripts`

```cpp
class ScriptRef {
public:
    ScriptRef(const ScriptKit::Script* script) noexcept;
    ScriptRef(ScriptKit::Script script);

    const ScriptKit::Script* get() const noexcept;
    const std::shared_ptr<const ScriptKit::Script>& shared() const noexcept;
};

using Scripts = std::vector<ScriptRef>;
```

`Scripts` is the type of `Actor::scripts`. You write a braced list, and each element converts to a
`ScriptRef`:

```cpp
.scripts = {&wake, toggle(GateOpen)},
```

`wake` is a `ScriptKit::Script` constant, and `toggle` your function returning a `ScriptKit::Script`.

| Written as | What it is | Lifetime |
|---|---|---|
| `&wake` | a constant, by address | the constant outlives every `Actors` value with an actor that lists it |
| `toggle(GateOpen)` | a script made by a function, by value | the actor value keeps it, and every actor spawned from the value names that one script |

| Member | Returns |
|---|---|
| `get()` | the script; null for a `ScriptRef` made from a null pointer |
| `shared()` | what keeps a script given by value alive, for `spawn` |

- **Each actor runs its own copy of each script:** its own place in the body, its own waits.
- **The scripts of one actor have different names.** `spawn` passes on ScriptKit's `std::logic_error`
  for two of one name.
- **Scripts of one `priority` are stepped in the order listed.**
- **A script given by value has an address of its own.** `call`, `stop`, `restart`, and `interrupts`
  name a script by address, so the scripts they name are constants listed by address
  ([scripts.md](scripts.md#scripts-on-an-actor)).
- **`get()` is the address a processor knows.** For a script given by value, hand
  `actor.scripts[n].get()` to `Actors::processor(id).running(…)`.

## `ActionRow`, `Actions`

```cpp
class ActionRow {
public:
    template <retropp::ActionLike A, class Input>
    ActionRow(A action, bool Input::* drive);

    retropp::ActionId action() const noexcept;
    bool performed(const void* input, const std::type_info& type) const;
};

using Actions = std::vector<ActionRow>;
```

`Actions` is the type of `Actor::actions`. Each row names one of your input actions and the `bool` member
of your input value that drives it.

```cpp
.actions = {{Action::Interact, &Input::interact}},
```

On a tick where `input.interact` is true, the actor performs `Action::Interact` on the actor it faces.
The scripts of the acted-on actor on [`ActorKit::Interact`](triggers.md#actorkits-own-triggers) start
when the action is the one `Config::interactAction` names, and so do its scripts on any trigger of yours
bound to `actedOn` of that action.

| Member | Returns |
|---|---|
| `action()` | the action, as the engine's `retropp::ActionId` |
| `performed(input, type)` | `input.*drive` for an `input` of the row's input type; the call `tick` makes |

- **The member is what your tick read.** Fill it from `InputState::justPressed` for an action performed
  once per press; a member that stays true performs the action on every tick.
- **The action is your own enumerator,** as you give it to the engine's `ActionMap` (the engine's
  `docs/guide/input.md`). ActorKit matches it against your config and your trigger map.
- **Which actor is faced** is in [triggers.md](triggers.md#acted-on).
- **To perform an action from your own code,** call [`Actors::act`](#act).

`performed` throws `std::logic_error`, `ActorKit: an action is driven by a member of an input type other
than the one handed to tick`, when `type` is another type than the row's member belongs to.

## `AnyPart`, `Parts`

```cpp
class AnyPart {
public:
    AnyPart() = default;
    template <class T> AnyPart(T part);

    explicit operator bool() const noexcept;
    template <class T> const T* as() const noexcept;
};

using Parts = std::vector<AnyPart>;
```

A value of any type an actor carries for another module or for your game. `Parts` is the type of
`Actor::parts`. ActorKit keeps each part with the actor and hands it back through
[`Actors::part`](#part); what a part means is up to the code that reads it.

Use a part for data that belongs to a kind of actor and is read by code beside ActorKit: a combat
module's hit boxes, your game's loot table, a name for a readout.

```cpp
struct Loot {
    int coins = 0;
};

const ActorKit::Actor slime{.slot = "actors", .box = {.x = 0, .y = 0, .width = 16, .height = 16},
                            .parts = {Loot{.coins = 5}}};
```

| Member | Returns |
|---|---|
| the default constructor | an empty part |
| `AnyPart(T part)` | a part holding a copy of `part`; it converts implicitly, so `.parts = {Loot{.coins = 5}}` builds |
| `operator bool` | whether it holds a value |
| `as<T>()` | the value when it holds exactly a `T`; `nullptr` for another type or an empty part |

Watch for:

- **A part belongs to the kind.** Every actor spawned from one `Actor` value reads the one part, and a
  copy of the set reads it too. Data that changes per actor belongs in its [own
  values](scripts.md#an-actors-own-values).
- **A part is read-only.** `as` and `part` hand back a pointer to `const`.
- **`T` is matched exactly.** A part held as a `Slime` is found by `part<Slime>`; `part` of a base class
  of `Slime` returns `nullptr`.

## `Confinement`

```cpp
enum class Confinement : std::uint8_t { Area, Layout, None };
```

What an actor's walk is held inside: its area, its layout, or the map's walls alone. Every actor starts at
`Area`; set another with [`Actors::confinement`](#confinement-1) for an actor that walks from area to area.
A [scene](scene.md#the-level-beneath) sets it for you from each actor's reach and `atEdge`.

```cpp
state.actors.confinement(gardener, ActorKit::Confinement::Layout);   // the gardener roams its layout
```

`gardener` is an `ActorKit::Id` your game kept from `spawn`.

| `Confinement` | At an edge opening into an area of its own layout | At an edge opening into another layout |
|---|---|---|
| `Area` (the default) | it is held, its box inside its area | it is held, its box inside its area |
| `Layout` | it walks out | it is held, its box inside its area |
| `None` | it walks out | it walks out |

Walls, and edge openings that lead nowhere, hold every actor whatever its confinement. A spot opening,
such as stairs, is inside the area, and every actor walks over it.

Watch for:

- **Walking out is the whole of it.** An actor that walks out through an opening stays in its area, in
  that area's pixels, beyond its edge, until your game moves it into the next area with
  [`moveTo`](#moveto) ([how-to.md](how-to.md#send-an-actor-to-another-area)). A scene does that move.
- **Beyond the edge** it walks as the player does: past a scroll or a fade the ground is open within the
  opening's span, as far as it walks; past a seam it walks over the next area's own cells, and that
  area's walls hold it.
- **The player** walks out through every opening that leads somewhere, whatever its confinement.
- **Your world decides the layouts.** `Layout` lets an actor through every edge opening whose `leadsTo`
  names an area of the actor's own layout, and holds it at every one that names another.

## `Actors`

```cpp
class Actors {
public:
    explicit Actors(const retropp::EngineConfig& config);

    Id spawn(const Actor& actor, WorldKit::Place place, retropp::Vec2i at);
    bool remove(Id id);

    void player(Id id);
    Id player() const noexcept;

    void confinement(Id id, Confinement confinement);
    Confinement confinement(Id id) const;

    void freeze(Id id);
    void wake(Id id);
    bool frozen(Id id) const;

    bool has(Id id) const noexcept;
    std::size_t size() const noexcept;
    std::span<const Id> ids() const noexcept;

    WorldKit::Place place(Id id) const;
    retropp::Vec2i position(Id id) const;
    retropp::IntRect box(Id id) const;
    retropp::Dir facing(Id id) const;
    bool touching(Id a, Id b) const;

    void moveTo(Id id, WorldKit::Place place, retropp::Vec2i at);

    std::string key(Id id) const;
    void fresh(Id id);

    template <ScriptKit::ValueType T> T get(Id id, ScriptKit::Value<T> value) const;
    template <ScriptKit::ValueType T> void set(Id id, ScriptKit::Value<T> value, T worth);
    template <class T> const T* part(Id id) const;

    template <retropp::ActionLike A> void act(Id id, A action);
    void push(Id id, retropp::Vec2i by);
    void raise(Id id, ScriptKit::Trigger trigger, int side = Any);

    const ScriptKit::ScriptProcessor& processor(Id id) const;
};
```

A set of live actors: every actor from its spawn to its removal, with its place, position, own values,
mover, scripts' progress, confinement, and whether it is frozen. Keep it in your game state and hand it to
[`tick`](#tick) every tick.

Every member that takes an id throws `std::out_of_range`, `ActorKit::Actors: no live actor has id N`,
for any id but a live actor's of this set. `has` and `remove` are the two exceptions: they return
`false`.

### Constructor

```cpp
explicit Actors(const retropp::EngineConfig& config);
```

An empty set. `config.timing` turns the times in the actors' scripts into ticks, as a
`ScriptKit::ScriptProcessor` does. The config is copied.

```cpp
State state{.actors = ActorKit::Actors{engineConfig}};
```

`State` is your game state, with an `ActorKit::Actors actors` member, and `engineConfig` your
`retropp::EngineConfig`.

- **A set takes a number of its own** when it is constructed, 1 and up in construction order. The number
  is part of every sprite key the set reports ([drawing.md](drawing.md#keys)).
- **The member is constructed from your config,** so a state with an `Actors` member is built with it:
  `State{.actors = ActorKit::Actors{engineConfig}}`, or a default initializer on the member.

### `spawn`

```cpp
Id spawn(const Actor& actor, WorldKit::Place place, retropp::Vec2i at);
```

Adds a copy of `actor` in `place`, its top-left at `at` in that area's pixels, and returns its id. The new
actor takes part from the next call to `tick`; `Sprites` reports it at once.

```cpp
const ActorKit::Id chestId = state.actors.spawn(chest, {.layout = 0, .area = 2}, {64, 40});
```

- **`at` is exact,** walls included. Choose a position in open ground.
- **`place` is checked by `tick`** against the world, once the actor is awake there.
- **Its own values start at the worths** listed in its `ownValues`, its confinement at `Area`, and it is
  awake.

| Throws | When |
|---|---|
| `std::invalid_argument`, `ActorKit::Actors::spawn: an actor with a mover takes its box from the mover` | the actor has a mover and a `box` with a size |
| `std::invalid_argument`, `…the value with id N is listed twice in ownValues` | a value is listed twice in `ownValues` |
| `std::invalid_argument`, `…a null script` | a script is a null pointer |
| `std::logic_error`, ScriptKit's | ScriptKit refuses the actor's scripts: two of one name, a `call`, `stop`, `restart`, or `interrupts` naming a script outside the actor's list, a script that calls itself, scripts that interrupt each other in a ring |

### `remove`

```cpp
bool remove(Id id);
```

Removes the actor. Returns `true` when the actor was live, and `false` for an id the set has removed or
has yet to hand out.

```cpp
if (state.actors.remove(chestId)) {
    // the chest is gone, and its id retired
}
```

- **From a handler, during a tick,** the removal takes effect once that tick's requests are all written.
  Until then `has(id)` is still `true`, and a second `remove(id)` returns `false`.
- **Removing the player** sets `player()` to `kNoId`.
- **A script removes its own actor** with `ActorKit::remove()` ([scripts.md](scripts.md#spawn-and-remove)).

### `player`

```cpp
void player(Id id);
Id player() const noexcept;
```

`player(id)` records which actor is the player; `kNoId` clears it. `player()` returns it, or `kNoId`.
Record it once, when you spawn the player's actor. A scene records it for you: `scene.follow` sets it.

```cpp
state.actors.player(hero);
```

| Recording it | Effect |
|---|---|
| its walk | the player walks out through every opening of its area that leads somewhere, whatever its [`confinement`](#confinement-1) |
| `PlayerHere`, `PlayerX`, `PlayerY` | filled in from it for every actor's scripts ([scripts.md](scripts.md#the-six-values)) |

The camera is your game's to move. To follow the player with it, call `WorldKit::Camera::follow` with
`box(player())` ([how-to.md](how-to.md#follow-the-player-with-the-camera)).

`player(id)` throws `std::out_of_range` for any id but `kNoId` and a live actor's.

### `confinement`

```cpp
void confinement(Id id, Confinement confinement);
Confinement confinement(Id id) const;
```

`confinement(id, c)` sets what the actor's walk is held inside ([`Confinement`](#confinement)), and
`confinement(id)` returns it. Set it once, for an actor that walks out through openings: it holds on every
walk until you set it again.

```cpp
const ActorKit::Id hound = state.actors.spawn(Hound(art), {Castle, WideHall}, {120, 80});
state.actors.confinement(hound, ActorKit::Confinement::Layout);   // roams the castle

state.actors.confinement(hound, ActorKit::Confinement::None);     // later: goes anywhere
```

`Hound(art)` is your function returning an `ActorKit::Actor`; `Castle` and `WideHall` are your layout and
area numbers.

| Call | The confinement |
|---|---|
| `spawn` | `Confinement::Area` |
| `confinement(id, c)` | `c`, from the next walk on |
| `moveTo(id, …)` | stays as it is |
| a copy of the set | the same in the copy |

- **The player walks out whatever its confinement;** the setting takes over when it stops being the
  player.
- **On a scene's actors,** set the reach and `atEdge` through `scene.actor(id)` in its place: the scene
  sets the confinement from them each time either changes.

### `freeze`, `wake`, and `frozen`

```cpp
void freeze(Id id);
void wake(Id id);
bool frozen(Id id) const;
```

`freeze` holds the actor exactly as it is until `wake`, and `frozen` reports which it is. A frozen actor is
still there: drawn if it is on screen, solid if it was solid. Every tick passes over it, and its scripts
hold where they are. Every actor starts awake.

Use it to hold part of your world still while the rest runs: the actors of an area the camera has left, or
an actor a cut scene puts on hold. A scene freezes and wakes its actors by their `awakeWhen` rule; on a
scene, use `scene.actor(id).freeze()` and `wake()`.

```cpp
state.actors.freeze(hen);        // from the next tick, the hen holds as it is
if (state.actors.frozen(hen)) {
    state.actors.wake(hen);      // from the next tick, it carries on from what it held
}
```

`hen` is an `ActorKit::Id` your game kept from `spawn`.

| Step of [`tick`](#tick) | An awake actor | A frozen actor |
|---|---|---|
| 1. Requests | What its scripts asked for on its last tick is written. | What its scripts asked for stays asked, and is written on its first tick awake. |
| 2. Solidity | Its `solid` and `solidToPlayer` are worked out. | It keeps the two it last had; one yet to have them has them worked out once, here. |
| 3. Walking | It walks by its drive, or is moved by its [push](#push). | It stands, and its push waits. While it is solid, its box stops the actors that walk. |
| 4. Actions | It performs its actions, and is acted on. | Its actions, and those asked for with `act`, wait for its first tick awake. An action aimed at it goes to the next awake actor whose box holds the point. |
| 5. Triggers | Touch, near, enter, and becomes are worked out for it, and the triggers [raised](#raise) on it are set off. | Its triggers hold as they are, and so do its `Touched`, what it remembers of each trigger, and the triggers raised on it. Its body still counts for others: an awake actor it overlaps is touched by it, and one it is near is neared by it, by the triggers its `setsOff` lists. |
| 6. Scripts | Its processor steps. | Its processor holds: every script where it is, every wait with the ticks it had left. |
| the place check | `tick` throws for an actor in a place outside the world. | Its place goes unchecked. |

On its first tick awake, the tick goes on from what the actor held:

| While it was frozen | On its first tick awake |
|---|---|
| a value one of its `Becomes` triggers reads went true | that `Becomes` script starts |
| a setter came onto it | its touch scripts for that setter start |
| it was frozen before its first tick | its `Enter` scripts start if it is in the camera's area |
| the camera's area became its area on an earlier tick | its `Enter` scripts stay off |

Watch for:

- **When it holds.** Called between ticks, `freeze` and `wake` hold from the next tick. Called from one
  of your handlers, during step 1, they hold from step 2 of the same tick.
- **One `wake` undoes it.** Freezing a frozen actor, or waking an awake one, leaves it as it is.
- **Every other member works on a frozen actor:** `remove`, `moveTo`, `get`, `set`, `place`, `box`, `key`,
  `fresh`, `confinement`, `act`, `push`, `raise`. `set` writes its own value at once, and its scripts see
  the value on its first tick awake; `act`, `push`, and `raise` wait for its first tick awake.
- **Its place goes unchecked,** so your game may move a frozen actor anywhere. Once it wakes there, `tick`
  throws for a place outside the world.
- **A copy of the set** carries which actors are frozen.
- **To hold a whole set still,** leave that set's `tick` call out.

### `has`, `size`, and `ids`

```cpp
bool has(Id id) const noexcept;
std::size_t size() const noexcept;
std::span<const Id> ids() const noexcept;
```

Whether an actor with that id is live, how many actors are live, and the live actors' ids in spawn order.

```cpp
for (const ActorKit::Id id : state.actors.ids()) {
    if (state.actors.place(id) == here) {
        // an actor in the camera's area
    }
}
```

`here` is the camera's `WorldKit::Place`.

- **The span holds until the next `spawn` or `remove`.** Copy it into a vector to keep it past one.

### `place`, `position`, `box`, and `facing`

```cpp
WorldKit::Place place(Id id) const;
retropp::Vec2i position(Id id) const;
retropp::IntRect box(Id id) const;
retropp::Dir facing(Id id) const;
```

Where the actor is and which way it faces.

```cpp
const WorldKit::Step step = state.camera.follow(world, state.actors.box(hero));
```

| Call | Returns |
|---|---|
| `place(id)` | the layout and area the actor is in |
| `position(id)` | the top-left of its art, in its area's pixels |
| `box(id)` | its box in its area's pixels: the mover's collision bounds for an actor with a mover, the actor's own `box` moved to its position for an actor whose `mover` is empty |
| `facing(id)` | the way its mover faces; `retropp::Dir::Down` for an actor whose `mover` is empty |

- **`box` is the rectangle `WorldKit::Camera::follow` takes.**
- **A hidden actor of a scene** is in layout −1, area −1: outside every area.

### `touching`

```cpp
bool touching(Id a, Id b) const;
```

Whether the two actors are in one area with their boxes overlapping. It compares any two actors of the
set, whatever their `setsOff` lists, and two boxes that meet edge to edge are apart.

```cpp
if (state.actors.touching(hero, coin)) {
    // the hero stands on the coin
}
```

### `moveTo`

```cpp
void moveTo(Id id, WorldKit::Place place, retropp::Vec2i at);
```

Puts the actor at `at` in `place`, at once.

```cpp
state.actors.moveTo(hero, {.layout = 1, .area = 0}, {40, 32});
```

| Use it to | See |
|---|---|
| carry the player where the camera says, through a scroll, a fade, or a seam | [how-to.md](how-to.md#follow-the-player-with-the-camera) |
| warp an actor | [how-to.md](how-to.md#warp-an-actor) |
| send any actor into another area, or carry one its confinement let walk out through an opening | [how-to.md](how-to.md#send-an-actor-to-another-area) |
| put a hidden actor of a scene back in the world | [scene.md](scene.md#the-edge-of-a-reach) |

- **It is exact,** walls included.
- **The actor keeps** its facing, its values, its scripts, its confinement, and whether it is frozen.
- **The engine eases a sprite** from where it was last drawn. To show the actor at its new position at
  once, call [`fresh`](drawing.md#fresh-keys) on the same tick.
- **`ActorKit::Enter` follows the camera:** it happens when the camera's area changes. Moving an actor
  into the camera's area keeps its `Enter` scripts off ([triggers.md](triggers.md#entered)).

### `key` and `fresh`

```cpp
std::string key(Id id) const;
void fresh(Id id);
```

`key` is the key the actor's sprite has now, `actor:<set>:<id>`. `fresh` reports that the actor's sprite
is shown where it is at once on this tick, under a throwaway key while it has moved.

```cpp
state.actors.moveTo(hero, {.layout = 0, .area = 2}, {40, 96});
state.actors.fresh(hero);
```

Both are covered in [drawing.md](drawing.md#keys), with the tick-by-tick table in
[Fresh keys](drawing.md#fresh-keys).

### `get` and `set`

```cpp
template <ScriptKit::ValueType T> T get(Id id, ScriptKit::Value<T> value) const;
template <ScriptKit::ValueType T> void set(Id id, ScriptKit::Value<T> value, T worth);
```

Read and write one of the actor's own values from your code.

```cpp
if (state.actors.get(dog, Awake)) {
    state.actors.set(dog, Awake, false);
}
```

`dog` is an `ActorKit::Id` and `Awake` a `ScriptKit::Value<bool>` in the dog's `ownValues`.

- **`set` writes at once.** A script's `set` of the same value is written at the start of the next tick.
- **`worth` has exactly the value's type.**
- **Your game's values are in your state:** read them there.

Both throw `std::out_of_range`, `ActorKit::Actors: actor N owns no value with id V`, for a value outside
the actor's `ownValues`.

### `part`

```cpp
template <class T> const T* part(Id id) const;
```

The first of the actor's [parts](#anypart-parts) that holds a `T`, or `nullptr`. Call it from
code that rides on actors: a module of its own, or a system of your game's that reads data per kind of
actor.

```cpp
if (const Loot* loot = state.actors.part<Loot>(slime)) {
    state.coins += loot->coins;
}
```

`Loot` is the type from [`AnyPart`](#anypart-parts), `slime` an `ActorKit::Id`, and `state.coins` an
`int` of your state.

| The actor's `parts` | `part<Loot>(slime)` |
|---|---|
| `{Loot{.coins = 5}}` | the `Loot` with 5 coins |
| `{Loot{.coins = 5}, Banner{}, Loot{.coins = 9}}` | the first, with 5 coins |
| `{Banner{}}`, or empty | `nullptr` |

- **The pointer is valid while the actor is live.**
- **Every actor spawned from one value** returns the same address, and so does a copy of the set.

### `act`

```cpp
template <retropp::ActionLike A> void act(Id id, A action);
```

Has the actor perform `action` on the actor it faces, on the next tick, exactly as one of its
[action rows](#actionrow-actions) does. Use it for an actor your code controls: an enemy that presses a
switch, a scripted scene.

```cpp
state.actors.act(guard, Action::Interact);
```

`guard` is an `ActorKit::Id`. A frozen actor's `act` waits for its first tick awake.

### `push`

```cpp
void push(Id id, retropp::Vec2i by);
```

Moves the actor by `by`, in its area's pixels, in its next walk, in place of its drive. Its mover is
pushed against what is solid to it, and keeps its facing. Use it for a knockback, for a conveyor belt, or
for a nudge in a cut scene, and push `{0, 0}` to hold an actor standing while its scripts run on.

```cpp
state.actors.push(hen, {-2, 0});   // in the next walk, 2 px left, still facing the way it faced
```

`hen` is an `ActorKit::Id`.

| The actor | In step 3 of the next [`tick`](#tick) |
|---|---|
| with a mover that has a `push` — TopDownMovement's walkers have one | the mover moves by `by` against the solids its walk would meet ([movers.md](movers.md#what-a-mover-collides-with)), and keeps its facing; a walker shows frame 0 |
| with an empty `mover` | it moves by `by` outright, walls included |
| pushed by `{0, 0}` | it stands where it is |
| pushed twice before the walk | the second push replaces the first |
| frozen | the push waits for its first walk awake |
| while a scroll or a fade runs | the push waits for the next walk |
| pushed from one of your handlers | it is moved in step 3 of that same tick |

On the walk after, the actor walks by its drive again.

Watch for:

- **One push a walk.** For a knockback spread over several ticks, push a step on each tick
  ([how-to.md](how-to.md#knock-an-actor-back)).
- **A push holds for one walk.** To hold an actor still for longer, push `{0, 0}` on each tick
  ([how-to.md](how-to.md#hold-an-actor-still-while-its-scripts-run)).
- **The solids are the walk's.** A pushed actor stops at a wall, at a solid actor, and at the edge its
  confinement holds it inside.
- **A mover of your own needs a `push`** of its own ([movers.md](movers.md#a-mover-of-your-own)).

Throws `std::logic_error`, `ActorKit::Actors::push: actor N has a mover whose type has no push`, for an
actor whose mover's type lacks a `push`.

### `raise`

```cpp
void raise(Id id, ScriptKit::Trigger trigger, int side = Any);
```

Sets `trigger` off on the actor, from `side`: in the next tick's triggers step, its scripts on that trigger
start as a touch starts them. Use it to start an actor's scripts from your game or from another module: a
hit landing, a switch thrown in another area, the end of a cut scene.

```cpp
state.actors.raise(hen, Startled, ActorKit::Left);   // the hen's Startled scripts start on the next tick
```

`hen` is an `ActorKit::Id` and `Startled` a `ScriptKit::Trigger` of your own, `{Game::Startled}`, from your
enum of triggers ([triggers.md](triggers.md#triggers-of-your-own)).

| The actor's script | What the raise does |
|---|---|
| `on` the trigger's kind, `from` `Any` or `side`, `when` true, and off | starts it |
| `from` another side | leaves it off |
| `when` false | leaves it off; the raise is used up |
| running already | leaves it running as it is |
| on another trigger, or with an empty `on` | leaves it off |

| Raised | What happens |
|---|---|
| `ActorKit::Touch`, or another of ActorKit's own | the actor's scripts on it start; the raise stands for the touch |
| the default `ScriptKit::Trigger{}` | the raise is dropped |
| twice before the tick | each in the order raised |
| on a frozen actor | the raises wait for its first tick awake |
| from one of your handlers | the scripts start in step 5 of that same tick |
| on an actor spawned since the last tick | the scripts start on its first tick |

Watch for:

- **A raised trigger is complete as it is.** A [`TriggerMap`](triggers.md#triggermap) row and a
  `setsOff` entry are for the triggers ActorKit detects.
- **One raise, one start.** A raise sets its trigger off once. Raise it again for each time.
- **The kind is matched.** `raise(hen, ActorKit::Near(24))` starts every one of the hen's scripts on
  `Near`, whatever its distance.
- **A script started by a raise** asks for its first things in step 6, and they are written in step 1 of
  the next tick, as for every trigger ([scripts.md](scripts.md#when-a-request-is-written)).

### `processor`

```cpp
const ScriptKit::ScriptProcessor& processor(Id id) const;
```

The actor's script processor, for a readout or a test: `running(script)`, `waiting(script)`,
`position(script)`, `idle()` (ScriptKit's `docs/script-processor.md`, "Where a script is").

```cpp
const bool ringing = state.actors.processor(bell).running(ring);
```

`bell` is an `ActorKit::Id` and `ring` one of its scripts, listed by address.

### Copying

```cpp
const State saved = state;   // save
state = saved;               // load
```

An `Actors` value is plain data. A copy holds every actor with its position, own values, confinement,
freeze, scripts' progress, and any push or raise waiting, and its movers walk the copy's own positions. The copy runs on by itself
from where the original was, and keeps the original's set number, so its actors keep their sprite keys.

## `Config`

```cpp
struct Config {
    const WorldKit::World* world = nullptr;
    std::optional<ActionName> interactAction;
    TriggerMap triggers;
    AnyBindings bindings;
    AnyHandlers handlers;
};
```

What your game hands ActorKit. Build it once, at startup, and pass it to every `tick` and `Sprites` call;
a scene keeps a copy and fills in its `world`.

```cpp
const ActorKit::Config config{
    .world = &world,
    .interactAction = Action::Interact,
    .triggers = triggers,
    .bindings = &bindings,
    .handlers = &handlers,
};
```

`triggers` is your `ActorKit::TriggerMap`, `bindings` your `ScriptKit::Bindings<State>`, and `handlers` your
`ActorKit::Handlers<State>`, where `State` is your game state's type.

| Field | Meaning | Default |
|---|---|---|
| `world` | your `WorldKit::World`; a scene sets it | `nullptr`, which `tick` rejects |
| `interactAction` | which of your input actions [`ActorKit::Interact`](triggers.md#actorkits-own-triggers) is; `Interact` starts scripts once it is set | unset |
| `triggers` | your own triggers, each bound to a detection ([`TriggerMap`](triggers.md#triggermap)); ActorKit's own are in every map | ActorKit's own alone |
| `bindings` | how your game's values are read and written: the address of your `ScriptKit::Bindings<State>` | empty |
| `handlers` | what your game does for each of its commands: the address of your `ActorKit::Handlers<State>` ([scripts.md](scripts.md#handler-handlers)) | empty |

The smallest config, for actors whose scripts use ActorKit's own triggers and each actor's own values:

```cpp
const ActorKit::Config smallest{.world = &world, .interactAction = Action::Interact};
```

Watch for:

- **Lifetimes.** `world`, `bindings`, and `handlers` are pointers: all three outlive the config. `triggers`
  is copied in.
- **The state type.** `bindings` and `handlers` remember the `State` they were written for. `tick` and
  `Sprites` throw `std::logic_error` when they are handed a state of another type. A config with both
  left empty takes a state of any type.
- **Initializer order:** `world`, `interactAction`, `triggers`, `bindings`, `handlers`.
- **One config or several.** A config is an argument: any number of `Actors` values can be ticked with
  one config, and one `Actors` value can be handed a different config on each call.

## `AnyBindings`, `AnyHandlers`

```cpp
class AnyBindings {
public:
    AnyBindings() = default;
    template <class State> AnyBindings(const ScriptKit::Bindings<State>* bindings);

    explicit operator bool() const noexcept;
    template <class State> void gather(ScriptKit::Values& values, const State& state,
                                       std::span<const ScriptKit::ValueId> ids) const;
    template <class State> void apply(State& state, const ScriptKit::Request& request) const;
};

class AnyHandlers {
public:
    AnyHandlers() = default;
    template <class State> AnyHandlers(const Handlers<State>* handlers);

    explicit operator bool() const noexcept;
    template <class State> void apply(State& state, Id asker, const ScriptKit::Request& request) const;
};
```

The types of `Config::bindings` and `Config::handlers`. Each converts from the address of your bindings
or handlers, whatever your state type is, so `Config` itself is a plain struct. You write `&bindings`
and `&handlers`.

```cpp
const ActorKit::AnyBindings held = &bindings;
const bool bound = static_cast<bool>(held);   // true: a config with these reads and writes your values
```

| Member | What it does |
|---|---|
| the default constructor | an empty one: a game whose scripts name only actors' own values and ActorKit's six, or ask only for `spawn` and `remove` |
| the converting constructor | holds the address and remembers `State` |
| `operator bool` | whether it holds an address |
| `AnyBindings::gather`, `apply` | `ScriptKit::Bindings::gather` and `apply` with `state`: the calls `tick` and `Sprites` make |
| `AnyHandlers::apply` | `Handlers::apply` with `state` and the asker's id: the call `tick` makes |

Each call throws `std::logic_error`, `ActorKit: the config's bindings are written for another state type
than the one handed to this call` (or `handlers`), for a `state` of another type than the one the address
was taken for.

## `tick`

```cpp
template <class State, class Input>
void tick(Actors& actors, const Config& config, const WorldKit::Camera& camera, const Input& input, State& state);
```

One tick of the actors in `actors`. Every awake actor takes part, and a frozen one holds as it is
([`freeze`](#freeze-wake-and-frozen)). Call it once per tick for each set; a scene calls it in its own
`tick`.

```cpp
loop.simTick([&](const retropp::InputState& in) {
    ActorKit::tick(state.actors, config, state.camera, readInput(in), state);
});
```

`loop` is your `retropp::RunLoop` and `readInput` your function from the engine's input to your `Input`.
`Input` is any type of yours: movers and action rows read the members you named in `movedBy` and in
`actions`. `state` is read and written through your bindings and handlers. `camera` is read: which area it
is in, and whether a scroll or a fade runs.

The tick runs six steps in order.

**1. Requests.** For each actor awake as the tick begins, in spawn order, everything its scripts asked
for on its last tick awake is done, in the order asked. A frozen actor's requests wait for its first tick
awake.

| The script asked for | What happens |
|---|---|
| a `set` of one of the actor's own values | the actor's instance is written |
| a `set` of one of ActorKit's six values | the request is dropped |
| a `set` of any other value | it goes to `config.bindings`; a value bound read-only stays as it is |
| `ActorKit::spawn(actor, offset)` | a copy of `actor` is spawned in the asker's area, at the asker's position plus `offset` |
| `ActorKit::remove()` | the asker is removed once every request of this step is written |
| any other command | it goes to `config.handlers`, with the asker's id |

**2. Solidity.** Each awake actor's `solid` and `solidToPlayer` are worked out against its values. A
frozen actor keeps the two it last had; one yet to have them has them worked out here, once.

**3. Walking.** While `camera.transitioning()` is false, each awake actor with a mover walks by its drive,
in spawn order, held inside what its [confinement](#confinement) names. An actor that walks later meets
the earlier ones where they now stand, and a frozen solid actor stops it like any other. An actor whose
`solidToPlayer` is false walks through the player.
[movers.md](movers.md#what-a-mover-collides-with) lists what stops it. An actor with a
[push](#push) waiting is moved by it in place of its drive, against the same solids; one with an empty
`mover` is moved by its push outright. Each push is used up here.

**4. Actions.** For each awake actor in spawn order: each action row whose member is true, then each
action queued with `act`. The action is performed on the awake actor faced
([triggers.md](triggers.md#acted-on)).

**5. Triggers.** Touch, near, enter, and becomes are detected for every awake actor, and the scripts they
set off start; then each trigger [raised](#raise) on the actor is set off, in the order raised. Every
actor of the set is a setter, frozen ones included. The camera's area is the one `camera` is in when
`tick` is called.

**6. Scripts.** Each awake actor with a running script is handed its values, and its script processor
advances once. A script started in step 4 or 5 runs its first entries here, on the same tick.

| Rule | What it means |
|---|---|
| an actor spawned during a tick, or by your code since the last one, takes part from the next | its scripts start and its mover walks from then on; `Sprites` reports it at once |
| a freeze or a wake from a handler holds from step 2 of the same tick | a handler that freezes a walker stops it before it walks |
| a push from a handler is used in step 3 of the same tick, a raise in step 5 | a handler that knocks an actor back moves it before the frame is drawn |
| steps 3 to 5 compare each actor with the other actors of its set | two sets ignore each other's bodies ([concepts.md](concepts.md#several-sets)) |
| while a scroll or a fade runs, step 3 waits and the rest run | a script's wait goes on counting; a scene holds the whole tick in its place ([scene.md](scene.md#what-the-scene-does-in-a-tick)) |
| moving the camera, and the player with it, is your code after the call | [how-to.md](how-to.md#follow-the-player-with-the-camera) |

| Throws | When |
|---|---|
| `std::invalid_argument`, `ActorKit::tick: the config names no world` | `config.world` is null |
| `std::out_of_range`, `ActorKit: actor N is in layout L area A, which the world lacks` | an awake actor is in a place outside the world; a frozen actor's place goes unchecked |
| `std::out_of_range`, `ActorKit: actor N reads the value with id V, which is neither its own, ActorKit's, nor bound` | an actor reads a value outside its own, ActorKit's six, and your bindings |
| `std::out_of_range`, `ActorKit: actor N sets a value that is neither its own nor bound` | a script sets a value of your game's and `config.bindings` is empty |
| `std::out_of_range`, `ScriptKit::Bindings: no binding for the value with id V` | a script sets a value of your game's that your bindings lack |
| `std::out_of_range`, `ActorKit: no handler for command '…'` | a script asks for one of your commands and `config.handlers` is empty |
| `std::out_of_range`, `ActorKit::Handlers: no handler for command '…'` | a script asks for a command your handlers lack |
| `std::logic_error` | a mover or an action row is driven by a member of another type than `Input` |
| `std::logic_error` | `config.bindings` or `config.handlers` is written for another type than `State` |

An exception thrown by one of your bindings, handlers, or movers passes through `tick`.
