# Scripts

How an actor's scripts are written and run: the scripts on an actor, the three kinds of value they read
and set, when what they ask for is written, one script shared among many actors, commands, and the
reference for `values.h` and `commands.h`.

A script is a `ScriptKit::Script`, and ScriptKit's `docs/scripts.md` covers what a body is written in.
This page covers what ActorKit adds.

```cpp
#include "ActorKit/values.h"     // OwnValue, OwnValues, Touched, X, Y, PlayerHere, PlayerX, PlayerY
#include "ActorKit/commands.h"   // spawn, remove, Handler, Handlers
```

`actor.h` includes `values.h`, and `config.h` includes `commands.h`.

## Contents

- [Overview](#overview)
- [Scripts on an actor](#scripts-on-an-actor)
- [Values](#values)
- [When a request is written](#when-a-request-is-written)
- [Start a script from your game: raise](#start-a-script-from-your-game-raise)
- [Share a script with a function](#share-a-script-with-a-function)
- [Commands](#commands)
- [Count with a command](#count-with-a-command)
- [`OwnValue`, `OwnValues`](#ownvalue-ownvalues)
- [The six values](#the-six-values)
- [`spawn` and `remove`](#spawn-and-remove)
- [`Handler`, `Handlers`](#handler-handlers)

## Overview

A slime that takes three hits and leaves a coin, and a coin the hero picks up:

```cpp
// A value each slime owns, and a command of the game's.
const ScriptKit::Value<int> Health;
const ScriptKit::Command Collect{"collect"};

// A coin: touched, it is counted and removed.
const ScriptKit::Script pickUp{.name = "pick up", .on = ActorKit::Touch, .body = {Collect(), ActorKit::remove()}};

ActorKit::Actor Coin() {
    return {.slot = "actors", .box = {.x = 4, .y = 4, .width = 8, .height = 8}, .look = coinLook, .scripts = {&pickUp}};
}

// A slime: each hit takes one of its three health. At zero it leaves a coin and is removed.
const ScriptKit::Script hurt{
    .name = "hurt",
    .on = Hit,
    .body = {set(Health, Health - 1), when(Health <= 0, {ActorKit::spawn(Coin()), ActorKit::remove()})},
};

ActorKit::Actor Slime() {
    return {.slot = "actors", .box = {.x = 0, .y = 8, .width = 16, .height = 8}, .solid = true,
            .ownValues = {{Health, 3}}, .look = slimeLook, .scripts = {&hurt}};
}

// What the game does for its command.
const ActorKit::Handlers<State> handlers{
    {Collect, [](State& state, ActorKit::Id, const ScriptKit::Arguments&) { ++state.coins; }},
};
```

```cpp
const ActorKit::Config config{.world = &world, .triggers = triggers, .handlers = &handlers};
```

| Name | What it is in your program |
|---|---|
| `Hit` | a trigger of your own, a `ScriptKit::Trigger`, bound in `triggers` to `ActorKit::actedOn(Action::Attack)` ([triggers.md](triggers.md#triggers-of-your-own)) |
| `triggers` | your `ActorKit::TriggerMap` |
| `coinLook`, `slimeLook` | `ActorKit::Look`s |
| `State` | your game state's type, with an `int coins` member |
| `world` | your `WorldKit::World` |

Every slime spawned from `Slime()` has its own `Health`. The third hit on one slime brings that slime's
`Health` to 0, and two ticks after the hit a coin stands where the slime was. A hero that walks onto the
coin adds one to `state.coins`, and the coin is removed.

## Scripts on an actor

An actor lists its scripts in `scripts`. Each actor spawned runs its own copy of each one: its own place
in the body and its own waits.

| A script's field | What ActorKit does with it |
|---|---|
| `on` | starts the script when that trigger happens to the actor ([triggers.md](triggers.md)), or is [raised](#start-a-script-from-your-game-raise) on it |
| `from` | for an acted-on trigger, starts the script from that side alone ([actors.md](actors.md#side)) |
| `when` | tests it at the moment the trigger happens; the script starts if it holds |
| `body` | runs it, one step per tick, in step 6 of the [tick](actors.md#tick) |
| `priority`, `interrupts` | ScriptKit's, among the scripts of the one actor (ScriptKit's `docs/scripts.md`, "Script") |

- **An actor is live wherever it is, while it is awake.** Its scripts start and run in every area,
  whichever area the camera is in. A frozen actor's scripts hold where they are, every wait with the
  ticks it had left, until it wakes ([actors.md](actors.md#freeze-wake-and-frozen)).
- **A script reaches its own actor's scripts by name.** `call`, `stop`, `restart`, and `interrupts` name
  scripts of the same actor's list, by address, so list those by address: `.scripts = {&patrol, &flee}`.
- **A script reaches other actors through values and commands.** It sets a value another actor reads, or
  asks for a command your handler carries out.
- **Name `wait` and `loop` where you write scripts.** They take a number or a braced list, so the
  compiler finds them once a `using` names them (ScriptKit's `docs/scripts.md`, "Finding the entry functions"):

```cpp
using ScriptKit::loop;
using ScriptKit::wait;
using namespace std::chrono_literals;
```

## Values

A script reads and sets `ScriptKit::Value`s. For each value an actor's scripts name, ActorKit decides
where its worth is kept:

| The value is | Kind | Worth kept |
|---|---|---|
| listed in the actor's `ownValues` | the actor's own | in the actor: one instance for each actor |
| one of `Touched`, `X`, `Y`, `PlayerHere`, `PlayerX`, `PlayerY` | ActorKit's | worked out for the actor, every tick |
| bound in your `ScriptKit::Bindings` | your game's | in your state: one instance |

Any other value makes `tick` throw `std::out_of_range`, naming the actor and the value's id.

### An actor's own values

```cpp
const ScriptKit::Value<bool> Awake;
const ScriptKit::Value<retropp::Dir> Heading;

const ActorKit::Actor dog{.slot = "actors",
                          .ownValues = {{Awake, false}, {Heading, retropp::Dir::None}},
                          .scripts = {&wake}};
```

`wake` is a `ScriptKit::Script` that sets `Awake`. Each element of `ownValues` is a value and the worth
every new actor starts it at. The actor's scripts, its `solid`, its `solidToPlayer`, its looks, and its mover's drive all read
the actor's own instance.

- **One `Value` constant serves any number of actors and kinds of actor.** A dog and a hen can both list
  `Heading`, and each actor has its own.
- **From your code,** read and write an actor's own value with [`Actors::get` and `set`](actors.md#get-and-set).
- **Use an own value for what differs from one actor to the next:** health, a timer, a heading, whether
  this door is open.

### Your game's values

```cpp
const ScriptKit::Value<bool> GateOpen;
const ScriptKit::Value<int> Keys;
const ScriptKit::Value<bool> Night;

const ScriptKit::Bindings<State> bindings{
    {GateOpen, &State::gateOpen},                                   // a member: read and written
    {Keys, &State::keys},
    {Night, [](const State& state) { return state.hour >= 20; }},   // a getter: read only
};

const ActorKit::Config config{.world = &world, .bindings = &bindings};
```

`State` has the members `bool gateOpen`, `int keys`, and `int hour`. `ScriptKit::Bindings` is ScriptKit's
(its `docs/commands.md`, "Bindings"): each row says how one value is read from your state and written to
it.

- **There is one instance of each.** Every actor's scripts read the same worth.
- **A value bound with a getter alone is read-only.** A script's `set` of it leaves it as it is.
- **Use a value of your game's for what actors share:** a switch that opens a gate elsewhere, the time of
  day, a quest flag.

## When a request is written

A `set`, a command, `ActorKit::spawn`, and `ActorKit::remove` are requests. A script records a request
when it reaches the entry, in step 6 of a tick, and the request is carried out in step 1 of the next.

The slime's `hurt` script, hit on tick N with its `Health` at 1:

| Tick | Step | What happens |
|---|---|---|
| N | 4 | The hero's attack starts `hurt`. |
| N | 6 | `hurt` asks for `Health` to become 0. Its next entry reads `Health`, so the script stops there for this tick. |
| N + 1 | 1 | `Health` is written: 0. |
| N + 1 | 6 | The `when` reads 0, and `hurt` asks for the coin and for its own removal. |
| N + 2 | 1 | The coin is spawned and the slime is removed. |

- **Requests are written in order:** actor by actor in spawn order, and each actor's in the order its
  scripts asked.
- **A frozen asker's requests wait.** What its scripts asked for on its last tick awake is written in
  step 1 of its first tick awake.
- **A script that has asked for something reads on the next tick.** After a `set` or a command, the
  script stops at the next entry that reads a value and runs it a tick later, once the request is written
  (ScriptKit's `docs/script-processor.md`, "Reading after asking").
- **A hit that lands while `hurt` is still running is missed:** here, a hit on tick N + 1
  ([triggers.md](triggers.md#how-a-trigger-starts-a-script)).
- **Two scripts that set one value on one tick both read the old worth,** and the later write replaces
  the earlier. To add things up, [count with a command](#count-with-a-command).

## Start a script from your game: raise

To start an actor's scripts from your own code, or from another module, raise a trigger on the actor with
[`Actors::raise`](actors.md#raise). Its scripts on that trigger start in step 5 of the next tick, as they
start for a touch: by their `from` and their `when`, and only when off.

A hen that runs right when a door slams on its left:

```cpp
enum class Game : std::uint8_t { Startled };
const ScriptKit::Trigger Startled{Game::Startled};

const ScriptKit::Script flee{.name = "flee", .on = Startled, .from = ActorKit::Left,
                             .body = {set(Heading, retropp::Dir::Right), wait(30), set(Heading, retropp::Dir::None)}};
```

```cpp
// Where your game slams the door:
state.actors.raise(hen, Startled, ActorKit::Left);
```

`Heading` is a `ScriptKit::Value<retropp::Dir>` in the hen's `ownValues` that drives its mover, and `hen`
an `ActorKit::Id`.

| Tick | Step | What happens |
|---|---|---|
| between N − 1 and N | — | Your code raises `Startled` on the hen, from the left. |
| N | 5 | `flee` starts. |
| N | 6 | `flee` asks for `Heading` to become `Right`. |
| N + 1 | 1 | `Heading` is written. |
| N + 1 | 3 | The hen walks right, and goes on for 30 ticks. |

- **A raised trigger is complete as it is.** A row in your `TriggerMap` and a `setsOff` entry are for
  the triggers ActorKit detects; the raise is how `Startled` happens.
- **Raised from one of your handlers,** during step 1, the scripts start in step 5 of that same tick.
- **Any trigger can be raised,** ActorKit's own among them: `raise(plate, ActorKit::Touch)` starts the
  plate's touch scripts with the plate empty.
- The rules for a raise on a frozen actor, a running script, and two raises at once are in
  [actors.md](actors.md#raise).

## Share a script with a function

To use one script on many actors, write a function that takes the values the script acts on and returns
the script:

```cpp
// Touched, it makes `pressed` true, holds while `held` does, and makes it false again.
ScriptKit::Script pressWhile(ScriptKit::Value<bool> pressed, ScriptKit::Value<bool> held) {
    return {.name = "press", .on = ActorKit::Touch,
            .body = {set(pressed, true), waitWhile(held), set(pressed, false)}};
}

const ActorKit::Actor plate{.slot = "underfoot", .box = {.x = 0, .y = 0, .width = 16, .height = 16},
                            .ownValues = {{Pressed, false}},
                            .look = {{Pressed, plateDown}, {plateUp}},
                            .scripts = {pressWhile(Pressed, ActorKit::Touched)}};
const ActorKit::Actor lever{.slot = "actors", .box = {.x = 0, .y = 0, .width = 8, .height = 16},
                            .ownValues = {{Pulled, false}},
                            .look = {{Pulled, leverDown}, {leverUp}},
                            .scripts = {pressWhile(Pulled, ActorKit::Touched)}};
```

`Pressed` and `Pulled` are `ScriptKit::Value<bool>` constants and the four looks are `ActorKit::Look`s.
The plate and the lever are two kinds of actor with one script between them, each handing the function
the value it wants set.

A script constant names fixed values. A function lets each actor say which values the script acts on, and
anything else that varies:

```cpp
// A hen's first move: it runs the way it is handed for half a second.
ScriptKit::Script scatter(retropp::Dir flees) {
    return {.name = "scatter", .on = ActorKit::Enter,
            .body = {set(Heading, flees), wait(500ms), set(Heading, retropp::Dir::None)}};
}
```

| A parameter can be | Used in the body as |
|---|---|
| a `ScriptKit::Value` | the value a `set`, a `waitWhile`, or a condition names |
| a number, a direction, any enumerator | what a `set` writes, or a command's argument |
| a duration or a count of ticks | a `wait` |
| an `ActorKit::Actor` | what `ActorKit::spawn` spawns |

Watch for:

- **A script made by a function is started by its trigger alone.** It is listed by value, with an address
  of its own, and `call`, `stop`, `restart`, and `interrupts` name a script by address. Scripts that name
  each other are constants, listed by address.
- **Two scripts from one function have one name.** An actor that lists `pressWhile(Pressed, …)` and
  `pressWhile(Pulled, …)` has two scripts named `"press"`, and `spawn` throws `std::logic_error`. Give the
  function a name parameter for an actor that lists it twice.
- **Build the actor value once.** Every actor spawned from one value shares the one script; calling the
  function again makes another script, which the `Actors` value compiles and keeps.

## Commands

A command is something a script asks your game to do. Declare it as a `ScriptKit::Command` constant and
call it in a body (ScriptKit's `docs/commands.md`, "Command"):

```cpp
const ScriptKit::Command Say{"say"};

const ScriptKit::Script greet{.name = "greet", .on = ActorKit::Interact, .body = {Say("Hello!")}};

const ActorKit::Handlers<State> handlers{
    {Say, [](State& state, ActorKit::Id asker, const ScriptKit::Arguments& arguments) {
         state.message = {.text = arguments.text(0), .at = state.actors.position(asker)};
     }},
};
```

`State` has `actors`, your `ActorKit::Actors`, and `message`, a struct of yours with a
`std::string_view text` and a `retropp::Vec2i at`.

| The script asks for | Who carries it out |
|---|---|
| `ActorKit::spawn(actor, offset)` | ActorKit ([`spawn` and `remove`](#spawn-and-remove)) |
| `ActorKit::remove()` | ActorKit |
| any command of yours | your handler for it, handed the asking actor's id ([`Handlers`](#handler-handlers)) |

- **A handler runs in step 1 of the tick after the script asked.**
- **The id says which actor asked.** Ask the set about it: `state.actors.position(asker)`, or
  `state.scene.actor(asker)` on a scene.
- **A command is how a script does anything beyond setting a value:** show a message, play a sound, give
  an item, start a battle, widen its own reach in a scene.

## Count with a command

To count things that can happen on one tick, use a command.

A `set` of a shared value loses counts. Three eggs touched on one tick:

```cpp
// Each of the three scripts reads the same Eggs, and each asks for that plus one.
const ScriptKit::Script gather{.name = "gather", .on = ActorKit::Touch,
                               .body = {set(Eggs, Eggs + 1), ActorKit::remove()}};
```

`Eggs` is a `ScriptKit::Value<int>` of your game's. All three eggs are removed and `Eggs` goes up by one.

A command is carried out once for every script that asks:

```cpp
const ScriptKit::Command Counted{"counted"};

const ScriptKit::Script collect{.name = "collect", .on = ActorKit::Touch,
                                .body = {Counted(), ActorKit::remove()}};

const ActorKit::Handlers<State> counting{
    {Counted, [](State& state, ActorKit::Id, const ScriptKit::Arguments&) { ++state.eggs; }},
};
```

All three eggs are removed and `state.eggs` goes up by three.

| Use | For |
|---|---|
| a command | pickups, hits, kills, score: anything several actors add to |
| a `set` | a value one script writes at a time: an actor's own value, a switch, a flag |

## `OwnValue`, `OwnValues`

```cpp
class OwnValue {
public:
    template <ScriptKit::ValueType T>
    OwnValue(ScriptKit::Value<T> value, T worth) noexcept;

    ScriptKit::ValueId id() const noexcept;
    std::int64_t start() const noexcept;
    bool apply(const ScriptKit::Request& request, ScriptKit::Values& own) const;
};

using OwnValues = std::vector<OwnValue>;
```

One value an actor owns, with its starting worth. `OwnValues` is the type of `Actor::ownValues`, and you
write braces:

```cpp
.ownValues = {{Health, 3}, {Awake, false}, {Heading, retropp::Dir::None}},
```

| Member | Returns |
|---|---|
| `id()` | the value's id |
| `start()` | the starting worth, as the integer a `ScriptKit::Values` stores it as |
| `apply(request, own)` | writes `request` into `own` and returns `true` when it is a `set` of this value; returns `false` for any other request, leaving `own` as it is |

- **The worth has exactly the value's type:** an `int` for a `Value<int>`, a `bool` for a `Value<bool>`,
  the enum's own enumerator for an enum. `{Health, true}` fails to compile.
- **`id`, `start`, and `apply` are what `spawn` and `tick` call.**

A value listed twice makes `spawn` throw `std::invalid_argument`.

## The six values

```cpp
inline constexpr ScriptKit::Value<bool> Touched = ScriptKit::detail::ValueAccess::named<bool>(0x40000000);
inline constexpr ScriptKit::Value<int> X = ScriptKit::detail::ValueAccess::named<int>(0x40000001);
inline constexpr ScriptKit::Value<int> Y = ScriptKit::detail::ValueAccess::named<int>(0x40000002);
inline constexpr ScriptKit::Value<bool> PlayerHere = ScriptKit::detail::ValueAccess::named<bool>(0x40000003);
inline constexpr ScriptKit::Value<int> PlayerX = ScriptKit::detail::ValueAccess::named<int>(0x40000004);
inline constexpr ScriptKit::Value<int> PlayerY = ScriptKit::detail::ValueAccess::named<int>(0x40000005);
```

Values ActorKit fills in for each actor. A script reads them like any value, and each actor's scripts read
that actor's own worths.

```cpp
// The dog trots right until it is beside the bell, then stops.
const ScriptKit::Script answer{
    .name = "answer",
    .on = ActorKit::Becomes(BellRung),
    .body = {
        loopWhile(ActorKit::X < kBellX - 16, {set(Heading, retropp::Dir::Right), wait(1)}),
        set(Heading, retropp::Dir::None),
    },
};
```

`BellRung` is a `ScriptKit::Value<bool>` of your game's, `Heading` a `ScriptKit::Value<retropp::Dir>`
the dog owns and its mover is driven by, and `kBellX` an `int`.

| Value | Worth, for the actor whose script reads it |
|---|---|
| `ActorKit::Touched` | true on a tick an actor that sets off a touch trigger overlaps this actor's box |
| `ActorKit::X`, `ActorKit::Y` | this actor's position: the top-left of its art, in its area's pixels |
| `ActorKit::PlayerHere` | true when the [player](actors.md#player) is in this actor's area |
| `ActorKit::PlayerX`, `ActorKit::PlayerY` | the player's position while it is in this actor's area; this actor's own position the rest of the time |

- **They are read-only.** A script's `set` of one is dropped.
- **They work wherever a value does:** in a body, a `when`, an actor's `solid`, a look's condition, a
  mover's drive, and `ActorKit::Becomes(ActorKit::Touched)`.
- **They are compile-time constants with fixed ids,** above every id ScriptKit hands out, so a script
  constant in any file of your game reads them, whatever order your constants are built in.
- **With the player in another area, or before a player is recorded,** `PlayerHere` is false and
  `PlayerX` and `PlayerY` equal `X` and `Y`: an actor that walks toward the player's position stands.
- **`X` and `Y` in a script are the position after this tick's walking.** Scripts run in step 6, after
  step 3 has walked the actor.
- **In a scene,** the player is the actor the camera follows.

## `spawn` and `remove`

```cpp
ScriptKit::Entry spawn(const Actor& actor, retropp::Vec2i offset = {});
ScriptKit::Entry remove();
```

The two commands ActorKit carries out itself. Each returns an entry for a script's body.

```cpp
// Every four seconds the hen lays an egg at its feet, three in all.
ScriptKit::Script lay(const ActorKit::Actor& egg) {
    return {.name = "lay", .on = ActorKit::Enter,
            .body = {loopWhile(Laid < 3, {wait(4s), ActorKit::spawn(egg, {0, 6}), set(Laid, Laid + 1)})}};
}
```

`Laid` is a `ScriptKit::Value<int>` the hen owns.

| Entry | What it asks for |
|---|---|
| `ActorKit::spawn(actor, offset)` | a copy of `actor` in the asking actor's area, at the asking actor's position plus `offset` |
| `ActorKit::remove()` | the removal of the asking actor |

A spawn asked for on tick N:

| Tick | What happens |
|---|---|
| N | The script reaches the entry and asks. |
| N + 1 | Step 1 spawns the actor. `Sprites` reports it from this tick's frame. |
| N + 2 | The new actor takes part in the tick. Its `Enter` scripts start here, if it is in the camera's area. |

- **`spawn` copies `actor` when the entry is written,** and keeps the copy for the life of the program. A
  value made on the spot works, `ActorKit::spawn(Egg(art))`, so write the scripts that spawn once, at
  startup.
- **`remove` takes effect once the tick's requests are all written.** What the same script asked for
  after its `remove`, on the same tick, is still carried out.
- **Write both qualified,** `ActorKit::spawn` and `ActorKit::remove`, beside ScriptKit's entry functions.
- **In a scene,** an actor a script spawns takes `Reach::Area`, `AtEdge::Stop`, and `AwakeWhen::Always`
  ([scene.md](scene.md#spawn)).
- **From your own code,** call [`Actors::spawn`](actors.md#spawn) and [`Actors::remove`](actors.md#remove).

## `Handler`, `Handlers`

```cpp
template <class State>
class Handler {
public:
    template <class Run> requires std::invocable<Run, State&, Id, const ScriptKit::Arguments&>
    Handler(const ScriptKit::Command& command, Run run);
};

template <class State>
class Handlers {
public:
    Handlers(std::initializer_list<Handler<State>> handlers);

    void apply(State& state, Id asker, const ScriptKit::Request& request) const;
};
```

What your game does for each of its commands: one function per command. Build it once, at startup, and
put its address in `Config::handlers`. `Handler` is one row, written in braces.

```cpp
const ActorKit::Handlers<State> both{
    {Collect, [](State& state, ActorKit::Id, const ScriptKit::Arguments&) { ++state.coins; }},
    {Say, [](State& state, ActorKit::Id asker, const ScriptKit::Arguments& arguments) {
         state.message = {.text = arguments.text(0), .at = state.actors.position(asker)};
     }},
};
```

| A handler's parameter | What it is |
|---|---|
| `State& state` | your game state, the one handed to `tick` |
| `ActorKit::Id asker` | the actor whose script asked |
| `const ScriptKit::Arguments& arguments` | the command's arguments, each read by kind: `text(n)`, `number(n)`, `truth(n)`, `word<E>(n)` (ScriptKit's `docs/commands.md`, "Arguments") |

- **`ActorKit::Handlers` is the type `Config` takes.** It is `ScriptKit::Handlers` with the asking
  actor's id added.
- **A handler can change the set.** `state.actors.spawn`, `moveTo`, `set`, `freeze`, and `wake` act at
  once; a `remove` takes effect once the tick's requests are all written. A scene's handler reaches
  `state.scene` the same way.
- **A command listed twice keeps its first function.**
- **The commands outlive the handlers.** Declare each `ScriptKit::Command` as a constant.
- **`apply` is the call `tick` makes.** A request that is a `set` is left for the bindings.

`apply` throws `std::out_of_range`, `ActorKit::Handlers: no handler for command '…'`, for a command
outside the list. `tick` throws `ActorKit: no handler for command '…'` when `Config::handlers` is empty
and a script asks for one of your commands.
