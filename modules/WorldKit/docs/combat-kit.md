# CombatKit reference

Every type and function of CombatKit's seven headers: what an actor fights with, the set of fighters and
the tick that runs them, the triggers a hit sets off, and the level beneath them — boxes for each
facing, moves on a timeline, and the latches that report which strikes meet which bodies. The model is in
[concepts.md](concepts.md#combat).

```cpp
#include "CombatKit/fighter.h"    // Body, Start, Fighter
#include "CombatKit/fighters.h"   // Fighters, Elapsed
#include "CombatKit/tick.h"       // tick
#include "CombatKit/triggers.h"   // On, Hit, Hurt
#include "CombatKit/faced.h"      // Faced, faced
#include "CombatKit/move.h"       // Ticks, Team, Teams, Knockback, Strike, Phase, Window, Move, Playing, Timeline
#include "CombatKit/latches.h"    // PlacedBody, PlacedStrike, Contact, Latches
```

`tick.h` includes the others. The first four are the actor level, on ActorKit; `faced.h`, `move.h`, and
`latches.h` are the pure level, on the engine and ScriptKit alone, for a game that places its own boxes
([The pure level](#the-pure-level)). Link `CombatKit::CombatKit`.

A game on WorldKit's [scene](scene.md) writes fighters and reads them: the scene runs `tick` after
ActorKit's and freezes each actor in hitstop, and its fighters are `scene.fighters()`
([On the scene](#on-the-scene)). A game on ActorKit alone calls `tick` itself, as the overview does.

## Contents

- [Overview](#overview)
- [On the scene](#on-the-scene)
- [`tick`](#tick)
- [`Fighter`](#fighter)
- [`Body`](#body)
- [`Strike`](#strike)
- [`Knockback`](#knockback)
- [`Team`, `Teams`](#team-teams)
- [`Move`](#move)
- [`Window`](#window)
- [`Start`](#start)
- [`Ticks`](#ticks)
- [`Faced`, `faced`](#faced-faced)
- [`Hit`, `Hurt`, `On`](#hit-hurt-on)
- [`Fighters`](#fighters)
  - [Constructor](#constructor)
  - [`has`](#has)
  - [`active`](#active)
  - [`begin`](#begin)
  - [`cancel`](#cancel)
  - [`stopped` and `stunned`](#stopped-and-stunned)
  - [`invincible`](#invincible)
  - [`contacts`](#contacts)
  - [Copying](#copying)
- [`Elapsed`](#elapsed)
- [The pure level](#the-pure-level)
  - [`Timeline`](#timeline)
  - [`Playing`, `Phase`](#playing-phase)
  - [`Latches`](#latches)
  - [`PlacedBody`, `PlacedStrike`](#placedbody-placedstrike)
  - [`Contact`](#contact)

## Overview

A hero with a sword and a slime that hurts to touch. The declarations, at namespace scope:

```cpp
enum class Team : std::uint8_t { Hero, Enemy };

struct Input {
    TopDownMovement::DirectionalInput move;
    bool attack = false;
};

struct State {
    ActorKit::Actors actors;
    WorldKit::Camera camera{0, 0};
    CombatKit::Fighters fighters;
};

const ScriptKit::Value<retropp::Dir> Heading;
const ScriptKit::Value<int> Health;
const ScriptKit::Value<int> Damage;

// The slime loses the damage of each hit, and is removed once its health is gone. The `when` reads
// Health on the tick after the `set` is written.
const ScriptKit::Script hurt{.name = "hurt", .on = CombatKit::Hurt,
                             .body = {set(Health, Health - Damage), when(Health <= 0, {ActorKit::remove()})}};

constexpr retropp::IntRect kFrame{.x = 0, .y = 0, .width = 16, .height = 16};

ActorKit::Actor Hero() {
    const CombatKit::Move slash{
        .name     = "slash",
        .startup  = 2,
        .active   = 6,
        .recovery = 4,
        .strikes  = {{.box       = CombatKit::Faced::turned({.x = 0, .y = 16, .width = 16, .height = 8}, kFrame),
                      .hits      = {Team::Enemy},
                      .payload   = 1,
                      .knockback = {.pixels = 8, .ticks = 8}}},
        .holds    = true,
    };
    return {.slot      = "actors",
            .ownValues = {{Damage, 0}},
            .mover     = ActorKit::movedBy<TopDownMovement::InputWalker>(heroWalk, &Input::move),
            .parts     = {CombatKit::Fighter{.bodies  = {{.box = kFrame, .team = Team::Hero, .invincible = 48}},
                                             .moves   = {slash},
                                             .starts  = {{&Input::attack, "slash"}},
                                             .payload = Damage}}};
}

ActorKit::Actor Slime() {
    return {.slot      = "actors",
            .ownValues = {{Heading, retropp::Dir::None}, {Health, 2}, {Damage, 0}},
            .scripts   = {&hurt},
            .mover     = ActorKit::movedBy<TopDownMovement::Walker>(slimeWalk, Heading),
            .parts     = {CombatKit::Fighter{
                .bodies  = {{.box = kFrame, .team = Team::Enemy}},
                .strikes = {{.box = kFrame, .hits = {Team::Hero}, .payload = 1, .knockback = {.pixels = 8, .ticks = 8}}},
                .payload = Damage}}};
}
```

At startup, and each tick:

```cpp
const ActorKit::Config config{.world = &world};

State state{.actors = ActorKit::Actors{engineConfig}, .fighters = CombatKit::Fighters{engineConfig}};
const ActorKit::Id hero = state.actors.spawn(Hero(), {.layout = 0, .area = 0}, {40, 40});
const ActorKit::Id slime = state.actors.spawn(Slime(), {.layout = 0, .area = 0}, {40, 60});

// Each tick: ActorKit's tick, then CombatKit's, with the same actors, config, input, and state.
const auto tick = [&](const Input& input) {
    ActorKit::tick(state.actors, config, state.camera, input, state);
    CombatKit::tick(state.fighters, state.actors, config, input, state);
};
```

| Name | What it is in your program |
|---|---|
| `world` | your validated `WorldKit::World`, whose area 0 of layout 0 is a walled room with an `"actors"` slot |
| `engineConfig` | your `retropp::EngineConfig`, whose `timing` sets how long a tick is |
| `heroWalk`, `slimeWalk` | `TopDownMovement::WalkerConfig`s, each with a 16 × 16 collision box at {0, 0} |
| `set`, `when` | `ScriptKit::set` and `ScriptKit::when`, brought in with `using` |

The hero stands above the slime, facing down. What happens:

| Tick | What happens |
|---|---|
| Attack is pressed | the slash starts: `state.fighters.active(hero)` is tick 0, in its startup |
| two ticks later | the slash's first active tick: its strike, the 16 × 8 box below the hero, meets the slime's body; one contact; the slime's `Damage` is 1 at once, and `Hurt` is raised on it from `ActorKit::Above` |
| the eight walks after the hit | the slime is pushed 8 px down, a pixel a walk |
| two ticks after the hit | the hurt script's `set` is written: `Health` is 1 |
| the walks after the press, through the slash's last tick | the hero stands: the slash `holds` |
| the second hit | three ticks after it, the slime is removed |
| the slime's touch strike meets the hero's body | the hero is pushed 8 px away from the slime over eight walks, and its body is out of play for 48 ticks |

## On the scene

On WorldKit's scene the same two actors fight from their entries in the world alone. The
scene runs `tick` right after ActorKit's, in its own `tick`, and freezes each actor its fighters report
[stopped](#stopped-and-stunned) for as long as the stop lasts. Read the fighters through
`scene.fighters()`:

```cpp
struct SceneState {
    WorldKit::Scene scene;
};

// In the area the two start in:  .actors = {{.name = "hero", .actor = Hero(), .at = {40, 40}},
//                                           {.name = "slime", .actor = Slime(), .at = {40, 60}}}
SceneState play{.scene = WorldKit::Scene{world, WorldKit::Camera{0, 0}, config}};
play.scene.follow("hero");

play.scene.tick(Input{}, play);                         // ActorKit's tick, then CombatKit's
const CombatKit::Fighters& fighters = play.scene.fighters();
const bool swinging = fighters.active(play.scene.actor("hero").id()).has_value();
```

`world` is your validated `WorldKit::World` with the two entries written in its area 0 of layout 0, and
`config` your `ActorKit::Config`. The scene's fighters are built on `retropp::EngineConfig::active`, as its
actors are.

| What | On the scene | On ActorKit alone |
|---|---|---|
| `CombatKit::tick` | the scene calls it in `Scene::tick`, skipped with ActorKit's while a scroll or a fade runs | you call it right after `ActorKit::tick` |
| the `Fighters` set | `scene.fighters()` | a value in your state |
| an actor in hitstop | frozen by the scene from the next tick for the stop's length ([scene.md](scene.md#awake-or-frozen)) | frozen by your own loop ([`stopped`](#stopped-and-stunned)) |

## `tick`

```cpp
template <class State, class Input>
void tick(Fighters& fighters, ActorKit::Actors& actors, const ActorKit::Config& config, const Input& input,
          State& state);
```

One tick of every fighter. WorldKit's scene calls it in its own `tick` ([On the scene](#on-the-scene)). A
game on ActorKit alone calls it each tick right after `ActorKit::tick`, with the same `actors`, `config`,
`input`, and `state`.

```cpp
ActorKit::tick(state.actors, config, state.camera, input, state);
CombatKit::tick(state.fighters, state.actors, config, input, state);
```

The fighters are the live actors that carry a [`Fighter`](#fighter) part, in spawn order. A fighter is
**held** while its actor is frozen or it is [stopped](#stopped-and-stunned), and **free** otherwise. A held
fighter's move, stun, knockback, and bodies' invincibility hold as they are, and its presses go unread.
Each tick, in this order:

| Step | What it does |
|---|---|
| 1. Stops | Each fighter's hitstop counts down a tick; a fighter that had one is held this tick. |
| 2. Moves | Each free fighter: its move advances a tick, ending after its last; its stun counts down a tick; then, once the stun has run out, the move [begun](#begin) for it starts, or else the first of its `starts` whose member of `input` is true and whose move may start. A strike of the move whose ticks begin on this tick has its earlier meetings ended, so each time the move plays it meets each body anew. |
| 3. Invincibility | Each body out of play counts a tick, and comes back into play after its length. |
| 4. Placing | Each fighter's bodies in play whose `on` holds, its hazards whose `on` holds, and the strikes of its move that are out on this tick of it and whose `on` holds, at the actor's position plus the box for the way it faces, in its area's pixels. Held fighters are placed too. |
| 5. Contact | Each area's strikes and bodies are read through that area's [`Latches`](#latches). A move hits each body once each time it plays: a contact of one of its strikes whose `again` is 0 with a body the move has already hit is passed over. |
| 6. Reactions | For each contact: hitstop on both actors; the strike's knockback and stun on the struck; the struck body out of play for its `invincible`; the strike's payload written to the struck fighter's `payload` value; [`Hurt`](#hit-hurt-on) raised on the struck and `Hit` on the striker. |
| 7. Pushes | For the next walk of each fighter out of hitstop: a knockback's next step, else a stand in place, a push of {0, 0}, while it is stunned or its move [`holds`](#move). |

When each thing lands, counted from the tick it happens on:

| Event | Lands |
|---|---|
| a press of a `Start`'s member | the move starts on that tick, at its tick 0 |
| a move with a startup of 0 | its strikes are out on the tick it starts |
| a strike's box meeting a body's | a contact on that tick |
| a hit with hitstop | both actors are reported stopped after the tick; the scene, or your own loop on ActorKit alone, freezes them from the next |
| a hit with knockback | the struck moves from the next tick's walk |
| a hit with stun | the struck stands from the next tick's walk |
| a hit on a body with `invincible` | the body is out of play from the next tick |
| a hit on a fighter with a `payload` value | the value holds the payload at once |
| `Hurt` and `Hit` | their scripts start in the next tick's triggers step; what they ask for is written the tick after |
| a move that `holds` | the actor stands from the walk after the move starts through the walk after its last tick |

Watch for:

- **ActorKit's tick first.** CombatKit places every box where ActorKit's walk left it, and its pushes and
  raises take effect in ActorKit's next tick.
- **A fighter spawned during ActorKit's tick** fights from the next tick.
- **Hitstop is reported; the scene freezes it.** `tick` holds a stopped fighter's own state, and the scene
  freezes its actor. On ActorKit alone the actor walks on until you freeze it
  ([`stopped`](#stopped-and-stunned)).
- **Pushes need a mover with `push`.** A move that `holds`, a stun, and a knockback push the actor;
  TopDownMovement's walkers have a `push`, and a mover of your own needs one
  ([movers.md](movers.md#a-mover-of-your-own)).

Throws `std::out_of_range` naming the actor for a start of a move its fighter lacks, a `payload` value
outside its `ownValues`, a cancel window or a strike's `during` past its move, or a value its bodies and
strikes read that is
neither its own, ActorKit's, nor bound; `std::logic_error` for a start driven by a member of another type
than `Input`, and for a push on an actor whose mover's type lacks one. Every exception is listed in
[troubleshooting.md](troubleshooting.md#exceptions).

## `Fighter`

```cpp
struct Fighter {
    std::vector<Body> bodies;
    std::vector<Strike> strikes;
    std::vector<Move> moves;
    std::vector<Start> starts;
    std::optional<ScriptKit::Value<int>> payload;
};
```

What an actor fights with. Put one in the actor's `parts`; every actor spawned from the value fights.

```cpp
const ActorKit::Actor spikes{.slot = "actors", .box = kFrame,
                             .parts = {CombatKit::Fighter{.strikes = {{.box = kFrame, .hits = {Team::Hero}}}}}};
```

| Field | Meaning | Default |
|---|---|---|
| `bodies` | the boxes other fighters' strikes hit ([`Body`](#body)) | empty |
| `strikes` | its hazards: strikes out on every tick their `on` holds, outside any move ([`Strike`](#strike)) | empty |
| `moves` | its moves, each with the strikes it puts out in its active ticks ([`Move`](#move)) | empty |
| `starts` | the moves its input starts, checked in order ([`Start`](#start)) | empty |
| `payload` | the actor's own value a hit on it writes the strike's payload to | empty |

| A fighter with | Is |
|---|---|
| a body | a thing that can be struck: a target, a bag |
| a strike | a hazard: spikes, a fire, an enemy that hurts to touch |
| moves | a fighter: a hero with a sword, a boxer |

Watch for:

- **The `payload` value is the actor's own.** List it in the actor's `ownValues`, or `tick` throws.
- **One `Fighter` part an actor.** CombatKit reads the first ([`Actors::part`](actors.md#part)).

## `Body`

```cpp
struct Body {
    Faced box{};
    Team team{};
    Ticks invincible = 0;
    ScriptKit::Expr<bool> on = true;
};
```

A box other fighters' strikes hit: a hurtbox.

```cpp
const CombatKit::Body heroBody{.box = kFrame, .team = Team::Hero, .invincible = 48};
```

| Field | Meaning | Default |
|---|---|---|
| `box` | where it is, for each way its owner faces, relative to the actor's top-left ([`Faced`](#faced-faced)) | an empty box |
| `team` | the team it belongs to; strikes whose `hits` list it hit it | `Team{}`, kind 0 |
| `invincible` | after a hit, it is out of play for this many ticks | 0 |
| `on` | it is in play while this holds: an expression over the actor's values, its own, ActorKit's six, or the game's | `true` |

A body out of play by `invincible` or by `on` is left out of contact, and its meetings end: a hazard it
still lies on hits it again when it comes back.

Watch for:

- **Give every body a team.** A strike hits the bodies of the teams it lists.
- **Solid actors stop against each other.** Two actors whose bodies are their collision boxes, both
  solid, stop side by side with their boxes apart, and a touch lands when two boxes share a pixel. An
  enemy that hurts to touch is passable — `solid = false`, `solidToPlayer = false` — or its body and strike
  reach past its collision box.

## `Strike`

```cpp
struct Strike {
    Faced box{};
    Teams hits;
    int payload = 0;
    Ticks again = 0;
    Ticks hitstop = 0;
    Knockback knockback{};
    Ticks stun = 0;
    ScriptKit::Expr<bool> on = true;
    Window during{};
};
```

A box that hits bodies: a hitbox. In a [`Move`](#move) it is out through its `during` ticks of the move,
the move's active ticks by default; in a fighter's own `strikes`, a hazard, it is out on every tick.

```cpp
CombatKit::Strike hook{.box = CombatKit::Faced::turned({.x = 0, .y = 16, .width = 16, .height = 8}, kFrame),
                       .hits = {Team::Enemy}, .payload = 3, .hitstop = 4,
                       .knockback = {.pixels = 12, .ticks = 8}, .stun = 10};
```

| Field | Meaning | Default |
|---|---|---|
| `box` | where it is, for each way its owner faces, relative to the actor's top-left | an empty box |
| `hits` | the teams whose bodies it hits | empty |
| `payload` | a number carried in each contact and written to the struck fighter's `payload` value: a damage, a score | 0 |
| `again` | while it stays on a body, it hits that body again every `again` ticks; 0 hits once | 0 |
| `hitstop` | both actors stop for this many ticks after a hit | 0 |
| `knockback` | the struck is pushed away from the striker ([`Knockback`](#knockback)) | {0, 0} |
| `stun` | the struck stands, its moves waiting, for this many ticks | 0 |
| `on` | it is out while this holds: an expression over the actor's values | `true` |
| `during` | in a move, the ticks of the move it is out in ([`Window`](#window)); a window ending at tick 0 is the move's active ticks. A hazard is out on every tick whatever its window. | the active ticks |

What a hit does when two land on one actor on one tick:

| Reaction | Rule |
|---|---|
| hitstop | each actor keeps the longer of what it has and the strike's |
| knockback, stun | the later contact's replaces what the struck has |
| the payload value | holds the payload of the later contact, by striker in spawn order |
| `Hurt` | raised once a contact; a script already running from the first is left running |

Watch for:

- **A strike meets the bodies of other actors.** Its own actor's bodies are passed over, whatever its
  teams.
- **One hit each time the move plays.** A move hits each body once each time it plays, with whichever of
  its strikes meets the body first; set `again` for a strike that hits repeatedly, a flame or a drill, and
  it hits a body it stays on again whatever the move's other strikes have hit.
- **The stun leaves the struck's move playing.** Call [`cancel`](#cancel) from a `Hurt` handler to end
  it.

## `Knockback`

```cpp
struct Knockback {
    int pixels = 0;
    Ticks ticks = 0;
};
```

How far a strike pushes what it hits and over how many ticks. The push runs away from the striker:
along the axis on which the two actors' boxes lie farther apart, as [`Contact::from`](#contact) reads.

```cpp
const CombatKit::Knockback shove{.pixels = 12, .ticks = 8};
```

Each walk of the knockback moves the struck by the whole pixels of the distance so far, less the pixels
already moved: 12 over 8 is 1, 2, 1, 2, 1, 2, 1, 2.

| `pixels` | `ticks` | Walks |
|---|---|---|
| 8 | 8 | 1 px on each of 8 walks |
| 12 | 8 | 1, 2, 1, 2, 1, 2, 1, 2 |
| 8 | 0 | 8 px on one walk |
| 0 | any | it stays where it is |

The struck is pushed against the solids its walk meets, so a wall stops it. A knockback lands after the
hitstop, and the struck keeps its facing.

## `Team`, `Teams`

```cpp
struct Team {
    std::uint32_t kind = 0;
    template <class E> requires std::is_enum_v<E>
    constexpr Team(E team) noexcept;
};
using Teams = std::vector<Team>;
```

One of your game's teams, written as your own enumerator, and a list of them.

```cpp
enum class Team : std::uint8_t { Hero, Enemy };
const CombatKit::Teams both{Team::Hero, Team::Enemy};
```

A body belongs to one team; a strike hits the teams it lists. Friendly fire is a strike listing its own
side's team.

## `Move`

```cpp
struct Move {
    std::string name;
    Ticks startup = 0;
    Ticks active = 0;
    Ticks recovery = 0;
    std::vector<Strike> strikes;
    bool holds = false;
    Window cancel{};
};
```

An attack: startup ticks, active ticks in which its strikes are out, and recovery ticks, in that order.
Each time it plays it hits each body once, with whichever of its strikes meets the body first.

```cpp
const CombatKit::Move jab{.name = "jab", .startup = 2, .active = 3, .recovery = 4,
                          .strikes = {{.box = kFrame, .hits = {Team::Enemy}}},
                          .cancel = {.from = 5, .to = 9}};
```

| Field | Meaning | Default |
|---|---|---|
| `name` | how a [`Start`](#start) and [`begin`](#begin) name it | empty |
| `startup`, `active`, `recovery` | the three parts' lengths | 0 |
| `strikes` | each out through its [`during`](#strike) ticks, the active ticks by default | empty |
| `holds` | the actor stands through the move, its walk held | `false` |
| `cancel` | the ticks in which another move may start over this one ([`Window`](#window)) | empty |

Tick 0 is the tick the move starts. A jab of 2, 3, and 4 ticks:

| Tick | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 |
|---|---|---|---|---|---|---|---|---|---|---|
| phase | startup | startup | active | active | active | recovery | recovery | recovery | recovery | ended |
| strikes out | | | yes | yes | yes | | | | | |
| another move may start | | | | | | yes | yes | yes | yes | yes |

A sweep is strikes one after another, each out through its own `during`: a blade passing from the side
to straight ahead.

```cpp
const CombatKit::Move sweep{
    .name = "sweep", .active = 6, .recovery = 4,
    .strikes = {{.box = CombatKit::Faced::turned({.x = -12, .y = 6, .width = 12, .height = 8}, kFrame),
                 .hits = {Team::Enemy}, .during = {.from = 0, .to = 2}},
                {.box = CombatKit::Faced::turned({.x = -10, .y = 12, .width = 12, .height = 12}, kFrame),
                 .hits = {Team::Enemy}, .during = {.from = 2, .to = 4}},
                {.box = CombatKit::Faced::turned({.x = 0, .y = 16, .width = 16, .height = 8}, kFrame),
                 .hits = {Team::Enemy}, .during = {.from = 4, .to = 6}}},
    .holds = true};
```

| Tick | 0 | 1 | 2 | 3 | 4 | 5 | 6–9 |
|---|---|---|---|---|---|---|---|
| out | beside | beside | between | between | ahead | ahead | |

An enemy both the second strike and the third reach is hit once, by the second.

Watch for:

- **Give a move at least one tick.** `start` and `begin` refuse a move of 0 ticks.
- **The facing turns the strike.** The strike's box is read for the way the actor faces on each tick;
  a move that `holds` keeps the facing, since the actor stands.

## `Window`

```cpp
struct Window {
    Ticks from = 0;
    Ticks to = 0;
};
```

Ticks of a move, from tick `from` to the tick before `to`: `{.from = 5, .to = 9}` is ticks 5, 6, 7, and 8.
A move's `cancel` is one: the ticks in which another move may start over it, a jab whose recovery starts
a hook. A strike's `during` is another: the ticks of its move it is out in. The default, ending at tick 0,
is empty for `cancel` and the active ticks for `during`.

```cpp
const CombatKit::Window lateRecovery{.from = 5, .to = 9};
```

`to` reaches at most the move's length; a window past it throws when the fighter is first seen.

## `Start`

```cpp
class Start {
public:
    template <class Input> Start(bool Input::* drive, std::string move);
    const std::string& move() const noexcept;
    bool pressed(const void* input, const std::type_info& type) const;
};
```

A move started by a member of your input: `{&Input::attack, "slash"}` starts the move named `"slash"` on a
tick `attack` is true.

```cpp
const CombatKit::Start swing{&Input::attack, "slash"};
```

A fighter's `starts` are checked in order each tick it is free: the first whose member is true and
whose move may start, starts. A press while a move plays outside its cancel window, while stunned, or
while held is passed over.

Watch for:

- **Set the member on the tick of the press.** A held button starts the move again on the first tick it
  may start; for one move a press, set the member from the press alone, as `justPressed` reads it.
- **The input type is checked.** A start written for another type than the input handed to `tick`
  throws `std::logic_error`.

Your input code decides what sets the member. To keep a press made during a move until the move may
start — a buffered press — hold a count of ticks in your state, set it on the press, count it down each
tick, and set the member while it is above 0. A motion, a quarter circle or a double tap, is read the same
way: your input code reads the presses over several ticks and sets one member.

## `Ticks`

```cpp
class Ticks {
public:
    constexpr Ticks() noexcept;
    template <std::integral Count> constexpr Ticks(Count count) noexcept;
    template <class Rep, class Period> constexpr Ticks(std::chrono::duration<Rep, Period> time) noexcept;
    constexpr int resolve(const retropp::TimingProfile& timing) const noexcept;
};
```

A length of time in ticks, written as a whole count or a time. Every duration in CombatKit is one.

```cpp
using namespace std::chrono_literals;
const CombatKit::Body flickering{.box = kFrame, .team = Team::Hero, .invincible = 800ms};   // 48 ticks at 60 Hz
```

| Written | At 60 Hz |
|---|---|
| `12` | 12 |
| `800ms` | 48 |
| `30ms` | 2 — 1.8 ticks, to the nearest |
| `-3` | 0 |

A time is turned into ticks by the timing of the `EngineConfig` the [`Fighters`](#constructor) are built
with, as ScriptKit's `wait` turns one.

## `Faced`, `faced`

```cpp
struct Faced {
    retropp::IntRect down{}, up{}, left{}, right{};
    constexpr Faced() noexcept;
    constexpr Faced(retropp::IntRect all) noexcept;
    constexpr Faced(retropp::IntRect down, retropp::IntRect up, retropp::IntRect left, retropp::IntRect right) noexcept;
    static constexpr Faced turned(retropp::IntRect down, retropp::IntRect frame) noexcept;
};
constexpr retropp::IntRect faced(const Faced& boxes, retropp::Dir facing) noexcept;
```

A box for each way an actor faces, relative to its top-left, in its own pixels. A body or a strike carries
one, so a sword's reach turns with the hero.

```cpp
const CombatKit::Faced frame = kFrame;   // the same box every way
const CombatKit::Faced sword = CombatKit::Faced::turned({.x = 0, .y = 16, .width = 16, .height = 8}, kFrame);
const retropp::IntRect reach = CombatKit::faced(sword, retropp::Dir::Left);   // {-8, 0, 8, 16}
```

| Made from | The four boxes |
|---|---|
| one `IntRect` | that box every way: a body, a hazard |
| four `IntRect`s, in the order down, up, left, right | each its own |
| `turned(down, frame)` | `down` facing down, and that box turned about the center of `frame`: a half turn for up, a quarter turn each way for left and right |

`turned` on a 16 × 16 frame:

| `down` | `up` | `left` | `right` |
|---|---|---|---|
| {0, 16, 16, 8} | {0, -8, 16, 8} | {-8, 0, 8, 16} | {16, 0, 8, 16} |
| {0, 16, 4, 8}, on the actor's right facing down | {12, -8, 4, 8} | {-8, 0, 8, 4} | {16, 12, 8, 4} |

`faced(boxes, facing)` returns the box for `facing`; `Dir::None` reads `down`.

Watch for:

- **The frame is yours.** `turned` turns about the center of the frame you hand it; hand it the box the
  actor's art fills.
- **A half pixel moves up or left.** A frame with one odd side and one even side turns the side boxes
  half a pixel off; they land on the whole pixel above and to the left.

## `Hit`, `Hurt`, `On`

```cpp
enum class On : std::uint32_t { Hit = 0x40000100, Hurt };
inline constexpr ScriptKit::Trigger Hit{On::Hit};
inline constexpr ScriptKit::Trigger Hurt{On::Hurt};
```

CombatKit's triggers, for a script's `on`. `Hurt` starts an actor's scripts when a strike meets its body;
`Hit` starts them when its strike meets a body. `tick` sets both off with
[`Actors::raise`](actors.md#raise), so they start scripts with the trigger map as it is.

```cpp
const ScriptKit::Script flinch{.name = "flinch", .on = CombatKit::Hurt, .from = ActorKit::Left,
                               .body = {set(Heading, retropp::Dir::Right), wait(8)}};
```

A script's `from` is the side the other actor lies on:

| The other actor lies | `from` of a `Hurt` or a `Hit` |
|---|---|
| to the left | `ActorKit::Left` |
| to the right | `ActorKit::Right` |
| above | `ActorKit::Above` |
| below | `ActorKit::Below` |
| at the same center | `ActorKit::Any` alone matches |

The side is read along the axis on which the two actors' boxes lie farther apart, horizontal when the two
distances are equal.

Watch for:

- **A hurt script reads the payload value.** It holds the payload when the script starts, on the next
  tick.
- **A script reads its own `set` on the tick after.** A script that sets a value and then tests it stops
  at the test until the `set` is written: test the new value, `when(Health <= 0, …)`, after
  `set(Health, Health - Damage)` ([scripts.md](scripts.md#when-a-request-is-written)).

## `Fighters`

```cpp
class Fighters {
public:
    explicit Fighters(const retropp::EngineConfig& config);
    bool has(ActorKit::Id id) const noexcept;
    std::optional<Playing> active(ActorKit::Id id) const;
    bool begin(ActorKit::Id id, std::string_view move);
    void cancel(ActorKit::Id id);
    bool stopped(ActorKit::Id id) const;
    bool stunned(ActorKit::Id id) const;
    std::optional<Elapsed> invincible(ActorKit::Id id, std::size_t body = 0) const;
    std::span<const Contact> contacts() const noexcept;
};
```

The fighters among one `ActorKit::Actors` set, and what each is doing. The scene keeps one beside its
actors, `scene.fighters()`; a game on ActorKit alone keeps one beside its set, in its state.
[`tick`](#tick) makes a row for each live actor that carries a `Fighter` and drops the rows of actors that
are gone. Your game reads the rows to draw a sword, flicker a hero, or count hits, and on ActorKit alone
to freeze the stopped.

Every member that takes an id but `has` throws `std::out_of_range`, `CombatKit::Fighters: actor N has no
fighter`, for an actor whose row is missing: `has(id)` is false.

### Constructor

```cpp
explicit Fighters(const retropp::EngineConfig& config);
```

The fighters of one set, every [`Ticks`](#ticks) turned into ticks through `config.timing`. Build it with
the config the set is built with.

```cpp
State state{.actors = ActorKit::Actors{engineConfig}, .fighters = CombatKit::Fighters{engineConfig}};
```

### `has`

```cpp
bool has(ActorKit::Id id) const noexcept;
```

Whether the actor has a row: it is live, carries a `Fighter`, and a `tick` has seen it. An actor spawned
since the last `tick` gets its row on the next.

```cpp
if (state.fighters.has(hero) && state.fighters.active(hero)) {
    // draw the sword
}
```

### `active`

```cpp
std::optional<Playing> active(ActorKit::Id id) const;
```

The move the actor plays, its tick, and its phase ([`Playing`](#playing-phase)); empty between moves. Read it to draw a weapon, to start a sound on a move's tick 0, or to pick a look.

```cpp
if (const std::optional<CombatKit::Playing> playing = state.fighters.active(hero);
    playing && playing->phase == CombatKit::Phase::Active) {
    // the blade is out
}
```

### `begin`

```cpp
bool begin(ActorKit::Id id, std::string_view move);
```

Starts the actor's move named `move` on the next tick, and returns true, when the actor is between moves
or the one it plays is in its cancel window, and it is free of stun and hitstop. Returns false otherwise.
Use it for a move started by a script, through a command whose handler calls it, or by your own code.

```cpp
const ScriptKit::Command Punch{"punch"};
const ActorKit::Handlers<State> handlers{
    {Punch, [](State& state, ActorKit::Id asker, const ScriptKit::Arguments&) { state.fighters.begin(asker, "jab"); }},
};
```

| The actor | `begin` |
|---|---|
| is between moves | true; the move starts on the next tick, at tick 0 |
| plays a move in its cancel window | true; the begun move replaces it on the next tick |
| plays a move outside its cancel window | false |
| is stunned or stopped | false |
| the move has 0 ticks | false |

A begun move comes before the `starts` on its tick, and is dropped if the actor is stunned by then.

Throws `std::out_of_range` naming the actor and the move for a move its fighter lacks.

### `cancel`

```cpp
void cancel(ActorKit::Id id);
```

Ends the actor's move at once, and a move begun for the next tick. Use it when a hit or a script ends
what the actor was doing.

```cpp
state.fighters.cancel(slime);
```

### `stopped` and `stunned`

```cpp
bool stopped(ActorKit::Id id) const;
bool stunned(ActorKit::Id id) const;
```

`stopped` is true while the actor is in hitstop: after a hit with a `hitstop`, for that many ticks.
`stunned` is true while a hit's `stun` runs.

`tick` holds a stopped fighter's move, stun, knockback, and invincibility; the actor's walk and scripts
are ActorKit's, and freezing the actor holds them. On the scene, the scene freezes it: an actor whose
fighter is stopped is frozen whatever its rule says, and is handed back to its rule once the stop runs
out ([scene.md](scene.md#awake-or-frozen)). On ActorKit alone, freeze it yourself, before each tick:

```cpp
// Freeze every fighter in hitstop, and wake each whose stop has run out.
for (const ActorKit::Id id : state.actors.ids()) {
    if (state.fighters.has(id)) {
        if (state.fighters.stopped(id)) {
            state.actors.freeze(id);
        } else {
            state.actors.wake(id);
        }
    }
}
```

A hit with a `hitstop` of 4 on tick 10, on the scene or with that loop:

| Tick | 10 | 11 | 12 | 13 | 14 | 15 |
|---|---|---|---|---|---|---|
| `stopped`, after the tick | true | true | true | true | false | false |
| the actor | moves | frozen | frozen | frozen | frozen | moves |

A frozen fighter's hitstop counts down, so the stop ends.

Watch for:

- **The loop wakes fighters you froze for other reasons.** A game that freezes fighters itself keeps
  its own record of which and leaves those frozen. The scene keeps that record for you: a freeze by
  `SceneActor::freeze` or by the actor's rule stands after the stop.

### `invincible`

```cpp
std::optional<Elapsed> invincible(ActorKit::Id id, std::size_t body = 0) const;
```

How far the actor's body at `body` is through the invincibility a hit began; empty while the body is in
play. Read it to flicker an actor.

```cpp
// Drop the hero's sprite on every other 4 ticks while it is invincible.
const std::optional<CombatKit::Elapsed> flicker = state.fighters.invincible(hero);
const bool shown = !flicker || (flicker->elapsed / 4) % 2 == 0;
```

A body with an `invincible` of 6 hit on tick 0:

| Tick | 0 | 1 | 2 | … | 6 | 7 |
|---|---|---|---|---|---|---|
| `invincible(id)` | {0, 6} | {1, 6} | {2, 6} | … | {6, 6} | empty |
| the body | struck | out of play | out of play | … | out of play | in play |

Throws `std::out_of_range` for a body past the fighter's bodies.

### `contacts`

```cpp
std::span<const Contact> contacts() const noexcept;
```

The last tick's contacts ([`Contact`](#contact)), by striker in spawn order, with actor ids as `striker`
and `struck`. Valid until the next `tick`. Read it for what your game does on a hit outside the actors'
scripts: a sound, a score, a hit count.

```cpp
for (const CombatKit::Contact& contact : state.fighters.contacts()) {
    if (contact.striker == hero) {
        ++hits;
    }
}
```

`hits` is an `int` of your program. A contact's `strike` indexes the fighter's hazards first, then each
move's strikes in order: a fighter with one hazard and a move of two strikes numbers them 0, 1, and 2.

### Copying

A `Fighters` value copies whole: rows, moves, stops, and the meetings in progress. Copy it with the
actors to save the fight, or to run one copy ahead in a test.

## `Elapsed`

```cpp
struct Elapsed {
    int elapsed = 0;
    int length = 0;
};
```

How far something is through a length of ticks: `elapsed` of `length`. [`invincible`](#invincible)
returns one.

## The pure level

`faced.h`, `move.h`, and `latches.h` include the engine and ScriptKit alone. A game with a stage of its
own — a fighting game, a shooter on one screen — places its own boxes each tick and reads the contacts.

```cpp
CombatKit::Latches latches;
const std::vector<CombatKit::PlacedStrike> strikes{
    {.owner = 1, .index = 0, .box = {.x = 24, .y = 0, .width = 8, .height = 16}, .hits = {Team::Enemy}, .payload = 1}};
const std::vector<CombatKit::PlacedBody> bodies{
    {.owner = 2, .index = 0, .box = {.x = 28, .y = 0, .width = 16, .height = 16}, .team = Team::Enemy}};
for (const CombatKit::Contact& contact : latches.read(strikes, bodies)) {
    // contact.striker is 1, contact.struck is 2, contact.from is Dir::Left
}
```

### `Timeline`

```cpp
class Timeline {
public:
    Timeline();
    Timeline(std::span<const Move> moves, const retropp::TimingProfile& timing);
    bool start(std::size_t index);
    void advance() noexcept;
    std::optional<Playing> playing() const noexcept;
    bool cancelable() const noexcept;
    void clear() noexcept;
    int activeFrom(std::size_t index) const;
    int length(std::size_t index) const;
};
```

One owner's moves, one at a time. A plain value: it keeps the moves' lengths, resolved through `timing`,
and copies whole.

```cpp
const std::vector<CombatKit::Move> moves{jab};
CombatKit::Timeline timeline(moves, timing);
timeline.start(0);     // tick 0 of the jab
timeline.advance();    // tick 1
```

`jab` is the [`Move`](#move) above and `timing` a `retropp::TimingProfile`.

| Member | Does |
|---|---|
| `start(index)` | starts the move at `index` on tick 0, in place of the one playing, when the timeline is between moves or the playing one is in its cancel window; returns whether it started |
| `advance()` | moves the playing move to its next tick, and ends it after its last |
| `playing()` | the move playing; empty between moves |
| `cancelable()` | whether a move plays and its tick is in its cancel window |
| `clear()` | ends the move playing |
| `activeFrom(index)` | the tick the move at `index` enters its active phase: its startup |
| `length(index)` | the move's ticks |

Call `advance` once a tick and then `start` for that tick's presses, as `tick` does.

Throws `std::out_of_range` from the constructor naming the move for a cancel window past the move's
length, and from `start`, `activeFrom`, and `length` for an index past the moves.

### `Playing`, `Phase`

```cpp
enum class Phase : std::uint8_t { Startup, Active, Recovery };
struct Playing {
    std::size_t move = 0;
    int tick = 0;
    Phase phase = Phase::Startup;
};
```

What a timeline plays: the move's index in the fighter's `moves`, its tick from 0, and that tick's phase.

```cpp
const CombatKit::Playing third{.move = 0, .tick = 2, .phase = CombatKit::Phase::Active};
```

### `Latches`

```cpp
class Latches {
public:
    std::span<const Contact> read(std::span<const PlacedStrike> strikes, std::span<const PlacedBody> bodies);
    void reset(std::uint32_t owner, std::uint32_t strike);
    void clear() noexcept;
};
```

Which strikes meet which bodies, tick by tick, each meeting reported once. Call `read` once a tick with
everything out that tick.

A strike meets a body when the boxes share a pixel, the body's team is among the strike's `hits`, and
the two have different owners. Then:

| A strike and a body | `read` reports |
|---|---|
| overlap on the first tick | a contact |
| stay overlapping, `again` 0 | the first contact alone |
| stay overlapping, `again` N | a contact every N ticks |
| part, or one is left out of a read, then overlap again | a contact |
| overlap after `reset(owner, strike)` | a contact |

`read` returns that tick's contacts, strikes in the order given and each strike's bodies in order, valid
until the next `read`. `reset` ends every meeting of one strike: call it on the tick a move's strike comes
out, so each time the move plays the strike meets each body anew. `clear` ends every meeting. A `Latches`
copies whole.

### `PlacedBody`, `PlacedStrike`

```cpp
struct PlacedBody {
    std::uint32_t owner = 0;
    std::uint32_t index = 0;
    retropp::IntRect box{};
    Team team{};
};
struct PlacedStrike {
    std::uint32_t owner = 0;
    std::uint32_t index = 0;
    retropp::IntRect box{};
    Teams hits;
    int payload = 0;
    int again = 0;
    retropp::IntRect origin{};
};
```

A body and a strike placed for one tick, in one space of pixels. `owner` and `index` name them across
ticks: an actor's id and the body's or strike's place in its lists at the actor level, any numbers of
yours at the pure level. `again` is in ticks.

`origin` is the box a contact's direction is measured from. The actor level hands the striker's own box,
so a sword's hit drives the struck away from the hero whatever part of the blade lands. Left empty, it is
the strike's box.

```cpp
const CombatKit::PlacedStrike sword{.owner = 1, .index = 0, .box = {.x = 16, .y = 0, .width = 8, .height = 16},
                                    .hits = {Team::Enemy}, .origin = {.x = 0, .y = 0, .width = 16, .height = 16}};
```

### `Contact`

```cpp
struct Contact {
    std::uint32_t striker = 0;
    std::uint32_t struck = 0;
    std::uint32_t strike = 0;
    std::uint32_t body = 0;
    retropp::Dir from = retropp::Dir::None;
    int payload = 0;
};
```

One strike meeting one body: whose strike, whose body, which of each, the way from the struck toward the
striker, and the strike's payload.

| The striker's `origin` lies, from the struck body | `from` |
|---|---|
| to the left, farther than above or below | `Dir::Left` |
| to the right, farther than above or below | `Dir::Right` |
| above, farther than to either side | `Dir::Up` |
| below, farther than to either side | `Dir::Down` |
| as far to one side as above or below | `Dir::Left` or `Dir::Right` |
| at the same center | `Dir::None` |

Distances are between the boxes' centers. The actor level raises `Hurt` on the struck from the side
`from` names, and pushes a knockback the other way; a contact `from` `Dir::None` pushes none.
