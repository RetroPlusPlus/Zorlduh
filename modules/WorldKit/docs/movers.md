# Movers

What moves an actor: a mover of your own type, the three things that can drive it, what a walking actor
collides with, a mover of your own written whole, and the reference for `mover.h`.

```cpp
#include "ActorKit/mover.h"   // movedBy, Mover, Solids
```

`actor.h` includes this header.

## Contents

- [Overview](#overview)
- [The three drives](#the-three-drives)
  - [A member of your input](#a-member-of-your-input)
  - [A direction value](#a-direction-value)
  - [A function of the actor's values](#a-function-of-the-actors-values)
- [What a mover collides with](#what-a-mover-collides-with)
- [What an actor takes from its mover](#what-an-actor-takes-from-its-mover)
- [A mover of your own](#a-mover-of-your-own)
- [`movedBy`](#movedby)
- [`Mover`](#mover)
- [`Solids`](#solids)

## Overview

```cpp
// The player: an InputWalker steered by the pad.
const ActorKit::Actor hero{
    .slot = "actors",
    .solid = true,
    .mover = ActorKit::movedBy<TopDownMovement::InputWalker>(heroWalk, &Input::move),
};

// A hen: a Walker its own scripts steer, through a value it owns.
const ActorKit::Actor hen{
    .slot = "actors",
    .solid = true,
    .ownValues = {{Heading, retropp::Dir::None}},
    .scripts = {&wander},
    .mover = ActorKit::movedBy<TopDownMovement::Walker>(henWalk, Heading),
};
```

| Name | What it is in your program |
|---|---|
| `heroWalk`, `henWalk` | `TopDownMovement::WalkerConfig`s: speed, collision shape, and walk animations |
| `Input` | your input struct, with `move`, a `TopDownMovement::DirectionalInput` |
| `Heading` | a `ScriptKit::Value<retropp::Dir>` |
| `wander` | a `ScriptKit::Script` that sets `Heading` |

The walking is your mover's. `movedBy<M>(config, drive)` names a mover type, that type's config, and what
drives it. For each actor spawned, ActorKit makes one `M` bound to the actor's position. Every tick it
calls the mover's `walk` with the drive's heading and with what is solid, and reads back the mover's
facing, box, and frame.

`TopDownMovement::Walker` and `TopDownMovement::InputWalker` are two mover types that fit. Any type with
the same members fits too ([A mover of your own](#a-mover-of-your-own)).

## The three drives

The drive decides the heading a mover is walked with each tick. Choose it by what steers the actor.

| Drive | Written as | Use it for |
|---|---|---|
| a member of your input value | `&Input::move` | the player |
| a `ScriptKit::Value<retropp::Dir>` | `Heading` | an actor its own scripts steer |
| a function of the actor's values | `towardPlayer` | a heading your code works out |

### A member of your input

```cpp
.mover = ActorKit::movedBy<TopDownMovement::InputWalker>(heroWalk, &Input::move),
```

Each tick the mover is walked with `input.move`, where `input` is the value you handed `tick`.

- **The member's type is what the mover's `walk` takes:** a `TopDownMovement::DirectionalInput` for an
  `InputWalker`, a `TopDownMovement::Directions` for a `Walker`.
- **The input's type is checked.** `tick` throws `std::logic_error` when its input is of another type
  than the member belongs to.

### A direction value

```cpp
.ownValues = {{Heading, retropp::Dir::None}},
.mover = ActorKit::movedBy<TopDownMovement::Walker>(henWalk, Heading),
```

Each tick the mover is walked toward the direction the value holds. A script steers the actor by setting
the value:

```cpp
const ScriptKit::Script pace{
    .name = "pace",
    .on = ActorKit::Enter,
    .body = {loop({set(Heading, retropp::Dir::Left), wait(1s), set(Heading, retropp::Dir::Right), wait(1s)})},
};
```

| The value holds | The actor |
|---|---|
| `Dir::Up`, `Down`, `Left`, or `Right` | walks that way, a tick at a time, for as long as the value holds it |
| `Dir::None` | stands |

- **The value is the actor's own,** listed in `ownValues`, **or one of your game's.** With a value of your
  game's, every actor driven by it walks the same way.
- **The direction reaches the mover as its own heading type.** Any heading type with the `bool` members
  `up`, `down`, `left`, and `right` works.
- **A `retropp::Dir` is one of four directions.** For a diagonal heading, use a function.

### A function of the actor's values

```cpp
// A heading toward the player.
TopDownMovement::Directions towardPlayer(const ScriptKit::Values& values) {
    const int dx = values.get(ActorKit::PlayerX) - values.get(ActorKit::X);
    const int dy = values.get(ActorKit::PlayerY) - values.get(ActorKit::Y);
    return {.up = dy < 0, .down = dy > 0, .left = dx < 0, .right = dx > 0};
}
```

```cpp
.mover = ActorKit::movedBy<TopDownMovement::Walker>(slimeWalk, towardPlayer),
```

Each tick the function is called with the actor's values, and the mover is walked with the heading it
returns. `slimeWalk` is a `TopDownMovement::WalkerConfig`.

- **The function returns the heading type the mover's `walk` takes.**
- **It is handed the actor's own values and ActorKit's six.** A value of your game's is there too when
  one of the actor's scripts, its `solid`, its `solidToPlayer`, or one of its looks reads it. `ScriptKit::Values::get` throws
  `std::out_of_range` for a value left out.
- **With the player in another area,** `PlayerX` and `PlayerY` equal the actor's own position, so this
  slime stands until the hero comes into its area.

## What a mover collides with

Each tick, the mover's `walk` is handed a [`Solids`](#solids) to test its steps against, and so is its
`push` on a tick the actor is [pushed](actors.md#push):

| What is solid | For which actors |
|---|---|
| the solid cells of the area's collision map: every cell but the layout's `open` value | every actor |
| beyond the area's edge, everything but the way out through an edge opening that leads somewhere, as WorldKit's `AreaSolids` has it | every actor |
| the box of every other solid actor in the same area and the same set, frozen ones included, that lies apart from the walker's own box as its walk begins | every actor; the player's box, every actor whose [`solidToPlayer`](actors.md#actor) is true, the default |
| everything outside the area's own rectangle | every actor whose [confinement](actors.md#confinement) is `Area`, the default, the player excepted |
| the strip beyond each edge opening that leads to another layout, as wide as the opening | every actor whose confinement is `Layout`, the player excepted |

The player walks out through its area's openings, whatever its confinement, and the camera code carries
it into the next area ([how-to.md](how-to.md#follow-the-player-with-the-camera)). Every other actor's
walk is held inside what its confinement names:

| A walker other than the player reaches | `Area` (the default) | `Layout` | `None` |
|---|---|---|---|
| a doorway in the area's edge, into an area of its own layout | it stops at the edge | it walks out | it walks out |
| a doorway in the area's edge, into another layout | it stops at the edge | it stops at the edge | it walks out |
| a seam into an area of its own layout | it stops at the edge | it walks on over the next area's cells | it walks on over the next area's cells |
| an edge opening that leads nowhere | it stops at the edge | it stops at the edge | it stops at the edge |
| stairs, or any spot opening | it walks over them | it walks over them | it walks over them |

An actor that walks out stays in its area, in that area's pixels, until your game moves it with `moveTo`
([how-to.md](how-to.md#send-an-actor-to-another-area)), or a [scene](scene.md#where-an-actor-goes-through-an-opening)
moves it.

| Situation | Result |
|---|---|
| A walker heads into a wall. | It stops with its box against the wall. |
| A walker heads into a solid actor. | It stops with the two boxes meeting. |
| A walker heads into an actor whose `solid` is false. | It walks through. |
| A walker whose own `solid` is false heads into a solid actor. | It stops: `solid` says whether others stop at this actor. |
| The gate's `solid` turns false. | Walkers pass from that tick on. |
| A walker heads into a frozen actor that was solid when it was frozen. | It stops with the two boxes meeting. |
| A walker's box already overlaps a solid actor's as its walk begins. | It walks through that actor that tick, in any direction. Once the two boxes are apart, they stop at each other again. |
| A walker other than the player reaches a doorway in the area's edge. | It stops at the edge, or walks out, by its confinement (the table above). |
| The camera runs a scroll or a fade. | Every walker stands until it ends. |
| A walker is frozen. | It stands until it is woken ([actors.md](actors.md#freeze-wake-and-frozen)). |
| A walker is pushed with `Actors::push`. | Its mover's `push` moves it by the push against these same solids, in place of its walk, and it keeps its facing ([actors.md](actors.md#push)). |

- **Actors walk in spawn order.** An actor that walks later in the tick meets the earlier ones where they
  now stand. Of two walkers heading the same way in single file, a back one spawned after the front one
  keeps up with it, and a back one spawned first trails by a pixel.
- **Two solid actors whose boxes overlap walk apart.** Boxes come to overlap through `spawn` or `moveTo`,
  through a landing in the next area, or when an actor's `solid` turns true while a walker stands in its
  box. Each walks free of the other until they are apart. To keep a walker out of a gate that shuts on it,
  have the gate's script wait until its box is clear before `solid` turns true.
- **A solid actor stays put when walked into.** It stays where it is until its own mover, a script or
  your code moves it.

## What an actor takes from its mover

| The actor's | Comes from |
|---|---|
| position | the actor; the mover is bound to it and writes it when it walks |
| box | the bounds of the mover's collision shape; `Actor::box` stays empty |
| facing | the mover's `facing()`; Interact acts on the actor it faces |
| frame | the mover's `frame(config)`, shown while every look's condition is false ([drawing.md](drawing.md#what-an-actor-shows)) |

## A mover of your own

`movedBy` takes any type with these members:

| Member | Requirement |
|---|---|
| a constructor | takes a `retropp::Vec2i&`: the position the mover walks |
| copying, and `bind(retropp::Vec2i&)` | the type is copyable, and `bind` moves a copy onto another position |
| `walk(const Config&, D, const ActorKit::Solids&)` | one tick of walking; `D` is the heading the drive hands over |
| `facing()` | returns a `retropp::Dir` |
| `collision(const Config&)` | returns something with a `bounds()` member that returns a `retropp::IntRect` in the area's pixels |
| `frame(const Config&)` | returns a `const retropp::AnimationFrame&` |
| `push(const Config&, retropp::Vec2i, const ActorKit::Solids&)`, for an actor you [push](actors.md#push) | moves the mover by the vector against the solids, its facing kept |

`push` is optional. `movedBy` takes a mover with or without it, and `Actors::push` throws
`std::logic_error` for an actor whose mover lacks one. TopDownMovement's walkers have one.

`Config` is whatever config type you pass `movedBy`. A complete mover that floats a pixel at a time,
stops at anything solid, and can be pushed:

```cpp
// A heading: four flags.
struct Way {
    bool up = false;
    bool down = false;
    bool left = false;
    bool right = false;
};

struct FloaterConfig {
    int speed = 1;
    retropp::IntRect box{.x = 0, .y = 0, .width = 8, .height = 8};
    retropp::AnimationFrame frame{};
};

class Floater {
public:
    explicit Floater(retropp::Vec2i& at) : at_(&at) {}
    void bind(retropp::Vec2i& at) { at_ = &at; }

    // One tick toward `way`: up to `speed` pixels on each axis, stopping where the box meets a solid.
    void walk(const FloaterConfig& config, Way way, const ActorKit::Solids& solids) {
        const int dx = (way.right ? 1 : 0) - (way.left ? 1 : 0);
        const int dy = (way.down ? 1 : 0) - (way.up ? 1 : 0);
        if (dx != 0) {
            facing_ = dx > 0 ? retropp::Dir::Right : retropp::Dir::Left;
        }
        if (dy != 0) {
            facing_ = dy > 0 ? retropp::Dir::Down : retropp::Dir::Up;
        }
        step(config, {.x = dx, .y = 0}, config.speed, solids);
        step(config, {.x = 0, .y = dy}, config.speed, solids);
    }

    // Moved by `by`, a pixel at a time on each axis, stopping where the box meets a solid; the facing stays.
    void push(const FloaterConfig& config, retropp::Vec2i by, const ActorKit::Solids& solids) {
        step(config, {.x = by.x > 0 ? 1 : by.x < 0 ? -1 : 0, .y = 0}, std::abs(by.x), solids);
        step(config, {.x = 0, .y = by.y > 0 ? 1 : by.y < 0 ? -1 : 0}, std::abs(by.y), solids);
    }

    retropp::Dir facing() const { return facing_; }

    struct Shape {
        retropp::IntRect box;
        retropp::IntRect bounds() const { return box; }
    };
    Shape collision(const FloaterConfig& config) const { return {boxAt(config, *at_)}; }

    const retropp::AnimationFrame& frame(const FloaterConfig& config) const { return config.frame; }

private:
    static retropp::IntRect boxAt(const FloaterConfig& config, retropp::Vec2i at) {
        return {.x = at.x + config.box.x, .y = at.y + config.box.y, .width = config.box.width, .height = config.box.height};
    }

    void step(const FloaterConfig& config, retropp::Vec2i unit, int count, const ActorKit::Solids& solids) {
        for (int n = 0; n < count && (unit.x != 0 || unit.y != 0); ++n) {
            const retropp::Vec2i next{.x = at_->x + unit.x, .y = at_->y + unit.y};
            if (solids.solidBox(boxAt(config, next))) {
                return;
            }
            *at_ = next;
        }
    }

    retropp::Vec2i* at_;
    retropp::Dir facing_ = retropp::Dir::Down;
};
```

An actor uses it like any mover:

```cpp
const ActorKit::Actor ghost{
    .slot = "actors",
    .ownValues = {{Drift, retropp::Dir::Left}},
    .mover = ActorKit::movedBy<Floater>(FloaterConfig{.speed = 2, .frame = ghostFrame}, Drift),
};
```

`Drift` is a `ScriptKit::Value<retropp::Dir>` and `ghostFrame` a `retropp::AnimationFrame`.

- **The mover reads and writes the position it is bound to.** ActorKit owns the position and binds each
  actor's mover to it.
- **`walk` decides everything about the step:** speed, collision shape, sliding, facing. `Solids` answers
  one question, whether a rectangle touches something solid.
- **`push` keeps the facing.** The push is how something else moves the actor: a knockback, a conveyor
  belt. Leave the facing as it was, and show the standing frame if the mover has a walk animation.
- **`Way` works with all three drives.** A direction value sets the one flag it names, a member of your
  input is a `Way` field, and a function returns a `Way`.
- **`frame` is the art `Sprites` shows** for the actor. A frame with its `tileIndex` left unset is a
  palette-only frame: the actor is then shown by its looks alone, and left out of the sprites while every
  look's condition is false.

## `movedBy`

```cpp
template <class M, class Config, class Drive>
Mover movedBy(Config config, Drive drive);
```

Returns the `Mover` for `Actor::mover`: a mover of type `M`, walked under `config` by `drive`. You name
`M`, and the other two are deduced.

```cpp
.mover = ActorKit::movedBy<TopDownMovement::Walker>(henWalk, Heading),
```

| Argument | What it is |
|---|---|
| `M` | the mover type ([requirements](#a-mover-of-your-own)) |
| `config` | the config `M`'s `walk`, `collision`, and `frame` take; copied once, kept, and shared by every actor spawned from the value |
| `drive` | one of [the three drives](#the-three-drives) |

- **Call it where you build the actor value, after the art is loaded.** A `TopDownMovement::WalkerConfig`
  holds the walk animations, and takes its timing from the engine's active config when it is constructed.
- **A drive of any other kind fails to compile,** with a message that names the three.
- **An `M` that a `retropp::Vec2i&` fails to construct fails to compile,** with a message that says so.

## `Mover`

```cpp
class Mover {
public:
    Mover() = default;

    explicit operator bool() const noexcept;
    const detail::MoverKind* kind() const noexcept;
};
```

The type of `Actor::mover`. `movedBy` makes one, and a default `Mover` is empty: an actor that stays
where it is put.

```cpp
const bool moves = static_cast<bool>(hen.mover);   // true: movedBy made it
```

| Member | Returns |
|---|---|
| `operator bool` | `true` for a mover made by `movedBy`, `false` for an empty one |
| `kind()` | what `movedBy` captured, for `spawn` and `tick` |

Copies share what `movedBy` captured. Each actor spawned gets a mover of its own.

## `Solids`

```cpp
class Solids {
public:
    Solids(WorldKit::AreaSolids area, retropp::IntRect bounds, bool confined,
           std::span<const retropp::IntRect> others) noexcept;

    bool solidBox(retropp::IntRect box) const noexcept;
};
```

What is solid to one walking actor on one tick. `tick` builds it and hands it to the mover's `walk`;
`solidBox(box)` returns `true` when any pixel of `box`, a rectangle in the area's pixels, is solid:

| Part | Solid where |
|---|---|
| `area` | WorldKit reports the area's collision map solid ([camera.md](camera.md#areasolids)) |
| `bounds`, while `confined` is true | `box` reaches outside `bounds`. `tick` passes the area's rectangle, and sets `confined` for an actor whose confinement is `Area`, the player excepted. |
| `others` | `box` overlaps one of the rectangles. `tick` passes the boxes of the other solid actors in the area that lie apart from the walker's box as its walk begins, frozen ones included, and, for an actor whose confinement is `Layout`, the strip beyond each edge opening that leads to another layout, as wide as the opening's span. |

- **A box of zero width or height is open.**
- **A `Solids` is valid during the `walk` call it is handed to.** `others` is a span over a list `tick`
  owns.
- **It has the `solidBox(retropp::IntRect)` member TopDownMovement's walkers ask for,** so they take it as
  it is.
- **A mover's test builds one by hand:**

```cpp
const std::vector<retropp::IntRect> crates{{.x = 64, .y = 40, .width = 16, .height = 16}};
const ActorKit::Solids solids{WorldKit::AreaSolids{.world = &world, .layout = 0, .area = 0},
                              retropp::IntRect{.x = 0, .y = 0, .width = 160, .height = 128},
                              /*confined=*/true, crates};

const bool blocked = solids.solidBox({.x = 60, .y = 44, .width = 8, .height = 8});   // true: it overlaps the crate
```

`world` is a `WorldKit::World` whose area 0 of layout 0 is 160 by 128 pixels.
