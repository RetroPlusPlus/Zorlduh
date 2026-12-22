# Concepts

How the module works: the things you write to put a world of areas on screen with actors in it, what each
one is for, how the camera takes the thing it follows through the openings, how the areas on screen are
drawn, what a tick does to the actors, how the scene runs all of it for you, and how actors fight.

## Contents

- [Overview](#overview)
- [Areas and layouts](#areas-and-layouts)
- [Openings](#openings)
- [What is solid](#what-is-solid)
- [A tick of following](#a-tick-of-following)
- [A scroll, a fade, a seamless join](#a-scroll-a-fade-a-seamless-join)
- [The camera and its law](#the-camera-and-its-law)
- [Drawing and depth](#drawing-and-depth)
- [An actor is a value](#an-actor-is-a-value)
- [A set of actors](#a-set-of-actors)
- [A tick of actors](#a-tick-of-actors)
- [Values](#values)
- [Triggers](#triggers)
- [Movers](#movers)
- [The scene](#the-scene)
- [Several sets](#several-sets)
- [Combat](#combat)
- [Where each part lives in a game](#where-each-part-lives-in-a-game)
- [Lifetimes](#lifetimes)

## Overview

A castle of two rooms joined by a door, with a guard in the first room, a hound that roams the castle,
and a marker that goes anywhere and the camera follows. The world is written once; the scene runs it.

```cpp
#include "WorldKit/area.h"       // World, Layout, Area, Opening, validate
#include "WorldKit/camera.h"     // Camera
#include "WorldKit/scene.h"      // Scene

enum Layout : std::uint8_t { Castle };
enum CastleArea : std::uint8_t { Hall, WideHall };

// 1. The world: its areas, their openings, and who starts where. Where an actor is written is how far
//    it may roam.
const WorldKit::World world{
    .layouts = {WorldKit::Layout{
        .name = "castle",
        .areas = {
            WorldKit::Area{.name = "hall",
                           .layers = {{.name = "ground", .tiles = &maps.hall, .art = stone, .z = kGroundZ}},
                           .actorSlots = {{.name = "actors", .z = kActorsZ}},
                           .collision = &maps.hall,
                           .openings = {{.name = "east door", .side = WorldKit::Side::East, .span = {6, 9},
                                         .leadsTo = {.area = WideHall, .opening = "west door"}}},
                           .actors = {{.actor = Guard(art), .at = {40, 64}}}},          // stays in the hall
            WorldKit::Area{.name = "wide hall",
                           .layers = {{.name = "ground", .tiles = &maps.wideHall, .art = stone, .z = kGroundZ}},
                           .actorSlots = {{.name = "actors", .z = kActorsZ}},
                           .collision = &maps.wideHall,
                           .openings = {{.name = "west door", .side = WorldKit::Side::West, .span = {6, 9},
                                         .leadsTo = {.area = Hall, .opening = "east door"}}}},
        },
        .actors = {{.actor = Hound(art), .in = WideHall, .at = {120, 80}}},        // roams the castle
        .cellSize = 8,
        .open = Cell::Open,
        .view = kView}},
    .actors = {{.name = "marker", .actor = Marker(art), .in = {Castle, Hall}, .at = {76, 68}}},   // goes anywhere
};
WorldKit::validate(world);

// 2. The scene: the camera you create, handed over, and the actor it follows.
struct State {
    WorldKit::Scene scene;
};
State state{.scene = WorldKit::Scene{world, WorldKit::Camera{Castle, Hall}, config}};
state.scene.follow("marker");

// 3. Each tick, and each frame.
loop.simTick([&](const retropp::InputState& in) { state.scene.tick(readInput(in), state); });
loop.renderLoop([&] {
    frame.layers = state.scene.layers(state);
    frame.regions = state.scene.fade();
    renderer.renderFrame(frame);
});
```

| Name | What it is in your program |
|---|---|
| `maps.hall`, `maps.wideHall` | your loaded maps, `retropp::IndexGrid`s that outlive the world |
| `stone` | a `retropp::TileCatalog` for the ground |
| `kGroundZ`, `kActorsZ` | two depths from your depth table, the ground below the actors |
| `Cell::Open` | the open value of your collision maps |
| `kView` | your `CameraKit::View` |
| `Guard`, `Hound`, `Marker`, `art` | your functions returning an `ActorKit::Actor`, and what they make the actor from |
| `config` | your `ActorKit::Config` with its `world` left out: the interact action, your triggers, values, and commands |
| `readInput` | your function from the engine's input to your game's input value |
| `loop`, `renderer`, `frame` | your `retropp::RunLoop`, `retropp::Renderer`, and `retropp::FrameDrawState` |

The result: the marker walks under the pad, the camera follows it, and walking out through the east door
scrolls the wide hall in with the marker carried through. The guard paces the hall and is held at its
door. The hound roams both rooms. [getting-started.md](getting-started.md) builds this out into a program
you can run; the sections below explain each piece.

A game with a system of its own for what lives in its world uses the world, the camera, and the drawing
calls alone, and includes WorldKit's headers alone. [Where each part lives](#where-each-part-lives-in-a-game)
lists both shapes.

## Areas and layouts

An area is one place: a dungeon room, an overworld screen, a cave, a shop. It has a collision map, which
is also its size; one or more map layers, each a tile map the collision map's size drawn through its own
art at its own depth; actor slots, named depths where the things moving in it are drawn among those
layers; openings; and the actors that start in it.

```cpp
WorldKit::Area glade{.name = "glade",
                     .layers = {{.name = "ground", .tiles = &maps.glade, .art = forestArt, .z = kGroundZ},
                                {.name = "canopy", .tiles = &maps.gladeCanopy, .art = overlayArt, .z = kOverheadZ}},
                     .actorSlots = {{.name = "actors", .z = kActorsZ}},   // kGroundZ < kActorsZ < kOverheadZ
                     .collision = &maps.glade};
```

| Rule | What it means |
|---|---|
| every position in an area is in that area's own pixels, from its map's top-left | an actor at (40, 64) is 40 px from the left of its area's map, wherever that area is on screen |
| an area's only position is in its own map | two areas sit side by side only while a scroll between them runs, or for good where a seam joins them, and then only as far as the opening says |
| an area is its own map | where the view reaches past an edge of an area that stands alone there, the layers below show through |

Areas are grouped in layouts, and a world is a list of layouts. A layout is a list of areas that share a
cell size, an open collision value, a view, a camera law, and the settings of their transitions: an
overworld is a layout, a dungeon is another. Every layout and area has a `name`, unique among its
layout's areas or among the world's layouts, and an index, its position in the list.

```cpp
enum Layout : std::uint8_t { Overworld, DungeonOne };
enum Room : std::uint8_t { Entrance, Hall, Treasury };

const WorldKit::Place start{.layout = Layout::Overworld, .area = Area::Meadow};
const WorldKit::Place treasury = WorldKit::placeOf(world, "dungeon-one", "treasury");   // the same place, by name
```

Write an enum for each layout and for each layout's areas, whose values are the indices: your openings
read `.leadsTo = {.layout = Layout::DungeonOne, .area = Room::Entrance, .opening = "door"}`, and whatever
the module hands back about a place is a pair of those values. `placeOf` finds a place by name, and every
message the module throws names both ([areas.md](areas.md)).

## Openings

An opening is a way out of an area and, through its `leadsTo`, a way into another. It is one of two kinds.

| Kind | Written as | Where |
|---|---|---|
| an edge opening | `.side = Side::East, .span = {6, 9}` | a gap in a wall: `side` says which wall, `span` which cells along it |
| a spot opening | `.at = {.x = 12, .y = 4, .width = 2, .height = 1}` | a rectangle of cells inside the area: stairs, a cave mouth, a hole |

```cpp
.openings = {{.name = "east door", .side = WorldKit::Side::East, .span = {6, 9}, .transition = WorldKit::Transition::Scroll,
              .leadsTo = {.area = Area::Lake, .opening = "west door"}},
             {.name = "cave mouth", .at = {.x = 12, .y = 4, .width = 2, .height = 1}, .transition = WorldKit::Transition::Fade,
              .leadsTo = {.area = Area::Cave, .opening = "cave exit"}},
             {.name = "pit bottom", .at = {.x = 3, .y = 3, .width = 1, .height = 1}}},   // an entrance only
```

Each opening carries its `transition`, how it is gone through, and its destination: a layout (its own
unless it names another), an area, and the name of an opening in it, and for a scroll or a seam an
`offset` that shifts the next area, in cells, from where the pair of openings lines it up.

| Transition | What happens going through | Constraints `validate` checks |
|---|---|---|
| `Scroll` | the next area slides in beside this one, lined up with the opening, and the thing followed is carried through | wall to facing wall, spans of one length |
| `Fade` | the screen darkens, the thing followed lands on the entrance, the screen lightens | any opening to any opening; the offset stays `{0, 0}` |
| `Seamless` | the two areas are joined for good: the next area is drawn beyond the wall whenever it is in view, and crossing the wall changes which area is current with the picture holding still | wall to facing wall, spans of one length, the far end a seam leading back with the opposite offset, one cell size |

The destination is an entrance; whether it is also an exit is its own business. A door that works both
ways is two openings that lead to each other. An opening whose `leadsTo` is left at its default is an
entrance only, so a one-way drop is an opening whose other end is an entrance only.

The cells themselves are the map's: a doorway cell holds the open value, a wall cell another. The opening
says where the way out is and where it goes; the collision map says what is walkable
([areas.md](areas.md#opening)).

## What is solid

Walking is your game's, or a movement module's. What is solid in an area is a query, `camera.solids(world)`,
that answers whether a rectangle of pixels touches anything solid. Anything that moves asks it: a walker
from a movement module, or a mover you write in a few lines.

```cpp
if (!camera.transitioning()) {
    walker.walk(config, directions, camera.solids(world));
}
```

`walker` is a `TopDownMovement::InputWalker`, `config` its `WalkerConfig`, and `directions` the tick's
`TopDownMovement::DirectionalInput`.

| Pixel or cell | Solid |
|---|---|
| a cell whose collision value is the layout's `open` | open |
| any other cell of the map | solid |
| off the map, straight out through an edge opening that scrolls or fades | open as far out as anything goes, so the thing followed crosses the edge |
| off the map, straight out through a seam | the next area's own cells, read from its collision map where it is attached; solid beyond its edge |
| off the map anywhere else, past an opening that leads nowhere included | solid |

The query has the `solidBox(retropp::IntRect)` member a movement module's solid query is, so a module's
walker takes it as it is ([camera.md](camera.md#areasolids)). ActorKit hands each actor's mover a query
built on it that adds the other solid actors and the edge of the actor's reach ([Movers](#movers)).

## A tick of following

The camera sees one thing: the box of the thing the screen follows, handed to `follow` each tick. It hands
back a `Step`: how far to move that thing, and the place it has entered this tick.

```cpp
const WorldKit::Step step = camera.follow(world, hero.box());
hero.moveBy(step.move);
if (step.entered) {
    /* the hero is now in area step.entered->area of layout step.entered->layout */
}
```

`hero` is the thing followed, with `box()` its collision box in its area's pixels and `moveBy` adding to
its position.

| While | The camera | `step.move` |
|---|---|---|
| between transitions | follows the box ([below](#the-camera-and-its-law)); the box's center going out through an opening starts that opening's transition | zero |
| the center crosses a seam | makes the next area current at once, and moves itself by the same change | the change into the next area's pixels |
| a scroll runs | slides; the camera alone moves the thing followed (`transitioning()` says so) | this tick's share of the carry; on the last tick also the change into the next area's pixels |
| a fade runs | darkens, switches, lightens | zero, except the jump onto the entrance at the switch |

`entered` is the place entered, on the tick the camera's area changes: where your game changes the music,
spawns an area's things, or records where the player is. The [scene](#the-scene) makes these calls for the
actor it follows.

## A scroll, a fade, a seamless join

**A scroll.** The next area is set against the wall the thing went out through, lined up so its entrance
span is level with the exit span, then shifted by the destination's offset. Over the layout's
`scrollTicks` the camera slides along the exit's axis until the next area's wall is at the edge of the
view, and the thing is carried the layout's `carry` pixels straight in, a share each tick. Both areas are
on screen, each on its own layer, and anything placed in the old area's pixels stays placed by the camera's
scroll. On the last tick the move also takes the thing into the next area's pixels, the camera makes the
same change, and `entered` is the next area. Where the next area then sits on screen is where following
goes on from: an area smaller than the view lands where the opening lines it up and stays there; a bigger
one comes into its own place as the thing walks that way.

**A fade.** Over the layout's `fadeTicks` the screen darkens to the layout's `fadeColor`. At the switch the
thing jumps to the entrance — centered on a spot, or one cell inside a wall's gap and centered along it —
the next area becomes current, the camera is placed by the law, and `entered` says so. Over the next
layout's `fadeTicks` the screen lightens. A thing that lands on a spot stays: a spot starts a fade when a
center comes into it from outside.

**A seamless join.** Two areas joined at a gap by a seam behave as one map there. The next area is drawn
attached beyond the wall whenever its rectangle is in view; the solid query continues into it past the wall
within the span; the camera's law reaches straight across the seam, so the camera follows the thing up to
and over the wall. When the thing's center crosses the wall, the next area becomes current on that tick:
the move is the change into its pixels, the camera makes the same change so the picture holds still, and
`entered` is the place. Walking back crosses the same way.

| Transition | `transitioning()` | Ticks | The thing followed |
|---|---|---|---|
| a scroll | true while it runs | the layout's `scrollTicks` | carried `carry` pixels in, then into the next area's pixels |
| a fade | true while it runs | `fadeTicks` of the layout left, then `fadeTicks` of the layout entered | jumps onto the entrance at the switch |
| a seam | false | 0 | into the next area's pixels on the crossing tick |

What is drawn reaches through seams: the areas joined to the current one, the areas joined to those, and
so on, each drawn where the chain of seams attaches it whenever it is in view, so a room hanging off a
small room's side is there in the view from the big room beside them. The layout's `seamDepth` limits how
many seams away that reaches (0, the default, for any number). What the camera's law reaches across and
what is solid stay one seam deep: the thing followed touches the next area alone, and crossing into it
makes that area current. [camera.md](camera.md#a-scroll-in-numbers) has each one in numbers.

## The camera and its law

The camera within an area is CameraKit's: a `CameraKit::Camera` the module places by the layout's camera
law, `CameraKit::follow` unless the layout names another. A law is any function of the shape
`(bounds, view, focus) → position`, so a side-scroller hands in its own and the rest of the module is
unchanged. The rectangle handed to the law is the current area's, reaching across each seam into the area
beyond.

```cpp
WorldKit::Layout layout{.name = "overworld", .camera = sideScroll};
```

`sideScroll` is your function of that shape.

How the camera gets to the law's place is the module's. On each axis along which that rectangle is at
least as big as the view, the camera moves only when the followed thing moves, with the thing's own step,
toward where the law puts it, stopping there, and only with a step in that direction.

| Situation | The camera |
|---|---|
| an area on its own | the law exactly: the thing stays centered until an edge stops the camera, and walking back from the edge the camera waits until the thing is centered again |
| after a seam or a scroll has left the camera away from the law's place | stays where it is, and comes to the law's place only as the thing walks toward it |
| an axis along which the rectangle is smaller than the view | holds still from one transition to the next |

[camera.md](camera.md#how-it-follows) has the rule in full.

## Drawing and depth

The areas on screen are tile layers: one per map layer of the current area, of each area reached through
seams that is in view, and of the next area during a scroll, each assembled from its map through its art,
keyed `"area:<layout>:<area>:<layer>"`, placed by the camera's scroll for that area, and confined to the
layout's view — the part of the screen the world is given; the rest is your game's.

```cpp
frame.layers = WorldKit::WorldLayers(camera, world);
frame.layers.push_back(WorldKit::Actors(camera, world, "actors", {Player(state)}));
frame.regions = WorldKit::Fade(camera, world);
```

`Player` is your component returning the player's sprites, in the current area's pixels.

Depth is the engine's z axis, and an area's map layers, reserved layers, and actor slots share it. So the
player walks over a path, under a canopy, into the shade of a cave mouth, by depth alone. A see-through
cell of a layer is one drawn through a slot of its sheet whose pixels are all transparent indices, and the
layers below show through it. Whatever is drawn over the whole world — effects, a HUD — takes a depth above
`TopZ(world)`.

An area alone on screen is drawn at the depths you declared. With more areas on screen — across a seam,
during a scroll — the depths are spread: with S areas on screen, a layer declared at `d` in the area at
position k of `camera.shown(world)` is drawn at `d × S + k`.

| On screen | A layer declared at `d` is drawn at | So |
|---|---|---|
| its area alone | `d` | the declared depth |
| the current area, with one more area on screen | `2d` | every lower declared depth under every higher one across both areas; at one declared depth the current area's layer is under the other's |
| the second area of two | `2d + 1` | |

Every layer of a frame has a depth of its own, and the declared depths can be consecutive numbers.
[drawing.md](drawing.md) has the layers, the three ways to draw actors, and the depth table worked out.

## An actor is a value

`ActorKit::Actor` is a struct you fill in with designated initializers. Every field is optional. A sign,
a gate, a hen, and the hero are all `Actor`s, and differ in which fields are set.

```cpp
const ActorKit::Actor gate{.slot = "actors", .box = {.x = 0, .y = 0, .width = 8, .height = 16},
                           .solid = !GateOpen,
                           .look = {{GateOpen, gateOpenLook}, {gateShutLook}},
                           .scripts = {&open}};
```

`GateOpen` is a `ScriptKit::Value<bool>`, the two looks are `ActorKit::Look`s, and `open` a
`ScriptKit::Script` that sets `GateOpen`.

| Field | What it says | Default |
|---|---|---|
| `slot` | the actor slot of its area its sprite is reported under | `""` |
| `box` | the rectangle that collides and is touched, relative to the actor's position | empty; an actor with a mover takes the mover's collision box |
| `solid` | whether walking actors stop against it: `true`, `false`, or an expression over values | `false` |
| `solidToPlayer` | whether its own walk stops against the player: `true`, `false`, or an expression over values | `true` |
| `ownValues` | the values each actor spawned from this one holds its own instance of, with their starting worths | empty |
| `look` | what it shows: one look, or a list of looks with conditions | the mover's frame |
| `scripts` | its scripts; each actor spawned runs its own copy of each | empty |
| `mover` | what moves it | the actor stays where it is put |
| `actions` | the actions it performs on the actor it faces, each with the member of your input that drives it | empty |
| `setsOff` | the touch and near triggers its body sets off in other actors | empty |

An actor's position is the top-left of its art, in its area's pixels. `solid` and each look's condition
are expressions over values, read every tick and every frame, so an actor changes when a value does: while
`GateOpen` is false the gate is solid and shows `gateShutLook`; when the script sets it, the gate lets
walkers through and shows `gateOpenLook`.

- **The scene spawns an actor from the value** written in the world; `Actors::spawn` by hand copies it
  too, as many times as you want actors. A change you make to the value afterward applies to the actors
  spawned from then on.
- **A function that returns an `Actor` describes a family of them:** `Hen(brown)`, `Hen(white)`.

[actors.md](actors.md) has every field in full.

## A set of actors

`ActorKit::Actors` holds every live actor of one set, from its spawn to its removal. A scene keeps one,
reached through `scene.actors()`; a game wiring ActorKit by hand keeps one in its state.

```cpp
const ActorKit::Id hen = state.scene.actors().spawn(Hen(brown), {.layout = 0, .area = 1}, {80, 56});
state.scene.actors().set(hen, Heading, retropp::Dir::Left);
```

`Hen` is your function returning an `ActorKit::Actor`, `brown` a `retropp::PaletteId`, and `Heading` a
`ScriptKit::Value<retropp::Dir>` the hen owns.

| Call | What it does |
|---|---|
| `spawn(actor, place, at)` | adds a copy of `actor` in `place`, with its top-left at `at`; returns its `Id` |
| `remove(id)` | removes the actor; its id is retired |
| `place(id)`, `position(id)`, `box(id)`, `facing(id)` | report where the actor is and which way it faces |
| `get(id, value)`, `set(id, value, worth)` | read and write one of the actor's own values |
| `moveTo(id, place, at)` | puts the actor somewhere at once |
| `player(id)` | records which actor is the player; the scene's `follow` sets it |
| `confinement(id, c)` | sets what the actor's walk is held inside; the scene sets it from the actor's reach |
| `freeze(id)`, `wake(id)`, `frozen(id)` | hold the actor exactly as it is, let it carry on, report which it is; the scene applies its rule through them |

- **Ids count from 1 in spawn order.** Each id is handed out once, so an id you kept names the same actor
  for as long as that actor lives. `ActorKit::kNoId` is 0.
- **An `Actors` value is plain data.** Copying it copies every actor with its position, its values, and its
  scripts' progress, and the copy runs on by itself.

[actors.md](actors.md#actors) has every member.

## A tick of actors

One call, `ActorKit::tick`, does six things to every awake actor of a set, in this order. The scene makes
it in its own tick ([The scene](#the-scene)); a game wiring ActorKit by hand makes it itself.

```cpp
ActorKit::tick(state.actors, config, state.camera, input, state);
```

`state.actors` is the set, `state.camera` your `WorldKit::Camera`, which `tick` reads, and `input` your
input value for the tick.

| Step | What happens |
|---|---|
| 1. Requests | everything the scripts asked for on the tick before is written: values are set, actors are spawned and removed, your commands are handled |
| 2. Solidity | each actor's `solid` is evaluated |
| 3. Walking | each actor with a mover walks by its drive; this step waits while the camera runs a scroll or a fade |
| 4. Actions | each action an actor performs this tick starts the matching scripts of the actor it faces |
| 5. Triggers | touch, near, enter, and becomes are detected, and the scripts they set off start |
| 6. Scripts | every running script advances and records what it asks for |

A script asks, and the next tick writes. With the gate above and a hero walking right into it:

| Tick | What happens |
|---|---|
| N | the hero faces the shut gate and presses Interact; the gate's script starts in step 4 and asks for `GateOpen` to become true in step 6; the gate is still shut |
| N + 1 | step 1 writes `GateOpen`; step 2 makes the gate passable; step 3 walks the hero one pixel into it; the gate shows its open look |

The two ways of running actors hold the world differently while a scroll or a fade runs:

| Way | While a scroll or a fade runs |
|---|---|
| `ActorKit::tick` by hand | the actors stand still and their scripts keep running: a wait that began before a 32-tick scroll is 32 ticks further on when the scroll ends |
| the scene | the whole world holds still: every actor's scripts, waits, triggers, and walking wait for the transition to end, and the followed actor alone is carried |

- **An actor spawned by a script takes part from the tick after its spawn;** `Sprites` reports it from the
  frame it is spawned on.
- **A frozen actor holds as it is:** its position, values, scripts, and waits, while it is still drawn,
  still solid if it was, and still touched by the awake actors it meets.

[actors.md](actors.md#tick) has the exact rule of each step.

## Values

Scripts, `solid`, `solidToPlayer`, looks, and movers all read values. A value is a `ScriptKit::Value<T>`
constant, where `T` is `bool`, `int`, or an enum. There are three kinds, by where the worth is kept.

```cpp
const ScriptKit::Value<bool> Awake;      // each dog's own
const ScriptKit::Value<bool> GateOpen;   // the game's: there is one gate state

const ScriptKit::Script wake{.name = "wake", .on = ActorKit::Near(24), .body = {set(Awake, true)}};
const ActorKit::Actor dog{.slot = "actors", .ownValues = {{Awake, false}}, .scripts = {&wake}};

const ScriptKit::Bindings<State> bindings{{GateOpen, &State::gateOpen}};
const ActorKit::Config config{.bindings = &bindings};
```

`State` is your game state with a `bool gateOpen` member. Three dogs spawned from `dog` have three
`Awake`s, and a hero that comes near one dog wakes that dog alone.

| Kind | How you declare it | Instances | Written by |
|---|---|---|---|
| an actor's own | list it in the actor's `ownValues` | one per actor | that actor's scripts, and `Actors::set` |
| ActorKit's six: `Touched`, `X`, `Y`, `PlayerHere`, `PlayerX`, `PlayerY` | declared in `values.h` | one per actor | ActorKit, every tick |
| your game's | bind it in your `ScriptKit::Bindings` | one | every actor's scripts through the binding, and your own code |

- **Own or the game's is decided per actor.** A value listed in an actor's `ownValues` is that actor's
  own. Every other value its scripts name, apart from the six, is read and written through your bindings.
- **Every value an actor reads is one of the three.** For any other value, `tick` throws
  `std::out_of_range` naming the actor and the value.
- **Actors affect each other through values.** One actor's script sets a value of your game's, and
  another actor's `solid`, look, or `Becomes` trigger reads it.

[scripts.md](scripts.md) covers values, scripts, and commands in full.

## Triggers

A trigger starts scripts. A script names its trigger in `on`. ActorKit has five ready to use:

| Trigger | Starts the script when |
|---|---|
| `ActorKit::Interact` | an actor facing this one performs your Interact action |
| `ActorKit::Touch` | an actor that sets off `Touch` starts overlapping this actor's box |
| `ActorKit::Near(distance)` | an actor that sets off `Near` comes within `distance` pixels of this actor's box |
| `ActorKit::Enter` | the camera comes into this actor's area, or this actor is spawned into the camera's area |
| `ActorKit::Becomes(value)` | `value` goes from false to true for this actor |

```cpp
const ScriptKit::Script release{.name = "release", .on = ActorKit::Interact, .body = {set(Pulled, false)}};
const ActorKit::Actor hero{.slot = "actors", .solid = true,
                           .mover = ActorKit::movedBy<TopDownMovement::InputWalker>(heroWalk, &Input::move),
                           .actions = {{Action::Interact, &Input::interact}},
                           .setsOff = {ActorKit::On::Touch}};
```

`Pulled` is a `ScriptKit::Value<bool>`, `heroWalk` a `TopDownMovement::WalkerConfig`, `Input` your input
struct with a `move` and an `interact` member, and `Action::Interact` your input action.

| Trigger | What it needs |
|---|---|
| `Interact` | `.interactAction` in your config, and an `.actions` row on the actor that presses |
| `Touch`, `Near` | `ActorKit::On::Touch` or `ActorKit::On::Near` in the `.setsOff` of the actor that moves |
| `Enter`, `Becomes` | ready as they are |

`setsOff` lets the hero press a plate that a wandering hen leaves alone: the plate's script starts for the
actors that list its trigger. When a trigger happens to an actor, every script of that actor whose `on` is
the trigger starts, if the script is off; a script that is already running carries on where it is. A
script with a `when` starts only while the condition holds, and one with a `from` only for that side.

[triggers.md](triggers.md) has the exact rule of each detection and covers triggers of your own.

## Movers

An actor moves when its `mover` is set. `movedBy<M>(config, drive)` takes a mover type, that type's
config, and what drives it. The mover type is yours: `TopDownMovement::Walker` and
`TopDownMovement::InputWalker` both fit, and so does a type of your own with the same members. ActorKit
makes one mover for each actor spawned and walks it every tick.

```cpp
.mover = ActorKit::movedBy<TopDownMovement::InputWalker>(heroWalk, &Input::move),
```

| Drive | Written as | Use it for |
|---|---|---|
| a member of your `Input` | `&Input::move` | the player |
| a `ScriptKit::Value<retropp::Dir>` | `Heading` | an actor its own scripts steer |
| a function of the actor's values | `towardHero` | a heading your code works out |

A walking actor stops at three things:

| What stops it | Which actors |
|---|---|
| the solid cells of its area's collision map | all |
| the box of every other solid actor in its area and its set, frozen ones included, once the two boxes are apart | all; the player's box, all whose `solidToPlayer` is true, the default |
| the edge of its confinement: by default the edge of its area | all but the set's player, which walks out through the area's openings |

An actor's confinement is `Area`, `Layout`, or `None`; the scene sets it from the actor's reach and what
it does at the edge. An actor with a mover takes its box and its facing from the mover, and shows the
mover's frame while every one of its looks' conditions is false.

[movers.md](movers.md) covers movers, confinement, and a mover of your own.

## The scene

The world is built once: its layouts, areas, layers, slots, openings, and the actors that start in it. A
`WorldKit::Scene` is the world running: the camera you hand it, and every actor, live wherever it is.

```cpp
State state{.scene = WorldKit::Scene{world, WorldKit::Camera{Castle, Hall}, config}};
state.scene.follow("marker");
```

| The scene | What it does |
|---|---|
| actors are written in the world, in an area's, a layout's, or the world's `actors` | the level is how far each may roam, its reach: its area, its layout, or anywhere; the scene spawns them all into one ActorKit set, so every actor meets every other whatever its reach |
| `follow` names the actor the camera follows | each tick the scene runs the actors, follows that actor's box with the camera, and moves the actor where the camera says, as the by-hand calls above do |
| every other actor goes through an opening inside its reach | by the opening's transition, the screen holding still for it; at an opening outside its reach it stops, despawns, or hides, as its `atEdge` says |
| each actor is awake or frozen by its rule | always, while its layout is on screen, or while its area is; a frozen actor holds exactly as it is and carries on when it wakes |
| the frame is the world's layers and one sprite layer per slot | holding the actors of every area on screen in the current area's pixels, so they sort by their feet together and keep their sprites across a seam or a scroll |

The camera, the actors, and every call beneath them stay yours: `scene.camera()` and `scene.actors()`.
[scene.md](scene.md) has the whole of it.

## Several sets

A game wiring ActorKit by hand can keep more than one `Actors` value. Each one is a set: it is ticked by
its own `tick` call and reports its own sprites.

```cpp
ActorKit::tick(state.actors, config, state.camera, input, state);
ActorKit::tick(state.lights, config, state.camera, input, state);
```

`state.lights` is a second `ActorKit::Actors` in your state.

| | Within one set | Between sets |
|---|---|---|
| touch, near, Interact | actors detect each other | scripts exchange through your game's values, when the sets are ticked with the same bindings |
| walking | actors stop at each other's solid boxes | actors pass through each other |
| ids | count from 1 | each set counts from 1; sprite keys carry the set's own number, so every key in a frame is distinct |

Put actors that touch, block, or act on each other in one set. Use separate sets for groups that share only
values, or that you draw on different layers. A scene keeps one set. [how-to.md](how-to.md) has a worked
example.

## Combat

CombatKit, the third header set, `"CombatKit/…"`, reports which actors' strikes meet which actors' bodies,
and applies the reactions a strike declares. What a hit means — health, death, a drop, a sound — is your
game's, in the actors' scripts and your own code.

An actor fights through a part it carries, a `CombatKit::Fighter`:

| Piece | What it is | Example |
|---|---|---|
| a body | a box that strikes hit, of one team | the hero's 16 × 16 frame, of `Team::Hero` |
| a strike | a box that hits the bodies of the teams it lists | a sword's 16 × 8 reach ahead of the hero |
| a hazard | a strike of the fighter's own, out on every tick | spikes; a slime that hurts to touch |
| a move | startup, active, and recovery ticks, with strikes out through the active ones or through ticks of their own, hitting each body once each time it plays | a slash of 2, 6, and 4 ticks; a sweep of three strikes one after another |
| a start | a member of your input that starts a move | `{&Input::attack, "slash"}` |
| a contact | one strike meeting one body, reported once a meeting | the slash meeting the slime |

A body or a strike is a box for each way the actor faces (`Faced`), relative to the actor's top-left, so
a sword's reach turns with the hero. Each is in play while its `on`, an expression over the actor's
values, holds: a shield, a jump, a boss's weak point opening.

The reactions are the strike's to declare and the body's to withstand. Each is off at its default:

| Reaction | Declared by | Does |
|---|---|---|
| hitstop | the strike | both actors stop for a few ticks |
| knockback | the strike | the struck is pushed away from the striker, against walls, its facing kept |
| stun | the strike | the struck stands, its moves waiting |
| invincibility | the body | the body is out of play for a while after a hit |

These four land on an exact tick and move an actor against walls; a script reacting to a hit runs a tick
later. Everything slower is a script: a hit sets off `CombatKit::Hurt` on the struck and
`CombatKit::Hit` on the striker, and writes the strike's payload, a number, to a value the struck fighter
names.

```cpp
const ScriptKit::Script hurt{.name = "hurt", .on = CombatKit::Hurt,
                             .body = {set(Health, Health - Damage), when(Health <= 0, {ActorKit::remove()})}};
```

`Health` and `Damage` are `ScriptKit::Value<int>`s the slime owns; `Damage` is its fighter's `payload`
value. One tick of combat comes right after ActorKit's. The scene runs it in its own `tick`, and its
fighters are `scene.fighters()`; a game on ActorKit alone makes the two calls itself:

```cpp
ActorKit::tick(state.actors, config, state.camera, input, state);
CombatKit::tick(state.fighters, state.actors, config, input, state);
```

`state.fighters` is a `CombatKit::Fighters` beside the set: a row for each fighter, with its move, its
stop, its stun, and its bodies' invincibility, and the tick's contacts.

| Within one tick | When |
|---|---|
| a press starts a move | that tick |
| a move whose startup is 0 strikes | that tick |
| a strike meets a body | that tick, as a contact |
| hitstop, knockback, stun, invincibility | from the next tick |
| a script on `Hurt` or `Hit` starts | in the next tick's triggers step |
| what that script asks for is written | the tick after that |

CombatKit reads ActorKit and writes through three calls ActorKit gives it: `push` for knockback and for
standing still, `raise` for `Hurt` and `Hit`, and `set` of the payload value. Freezing is the scene's: a
hit's hitstop is reported by `fighters.stopped(id)`, and the scene freezes the actor for the stop's
length. On ActorKit alone, your game freezes it.

Beneath the actors, `faced.h`, `move.h`, and `latches.h` stand alone on the engine and ScriptKit: a game
with a stage of its own places its own boxes each tick and reads the contacts.
[combat-kit.md](combat-kit.md) has the whole of it.

## Where each part lives in a game

| Part | Built or called | Lives in |
|---|---|---|
| `World` | once, after the maps load, then `validate`d | wherever the game keeps loaded data |
| the depths of the map layers and the actor slots, `TopZ(world)` | once, with the world | the game's one depth table |
| values, triggers of your own, commands | once, as constants at namespace scope | a header your script files include |
| scripts | once, as constants at namespace scope, or functions that return one | your script files |
| `Actor` values, `Look`s | once, after loading the art | with your loaded data |
| `Bindings`, `Handlers`, `TriggerMap`, `Config` | once, at startup | with your loaded data |
| **By hand:** `Camera` | at the start, then `place`d at the first thing it follows | the game state |
| `Actors` | at startup, empty; `spawn` at startup, on entering an area, from a script | the game state |
| `camera.solids(world)` | every tick | the tick, handed to whatever moves |
| `ActorKit::tick`, then `camera.follow(world, box)`, and `moveTo` | every tick | the tick |
| `WorldLayers`, a layer per area over `Sprites`, `Fade` | every frame | the components that draw the world |
| **Combat:** `Fighter` values | once, as parts of `Actor` values | with your loaded data |
| **By hand:** `Fighters` | at startup, beside its `Actors` | the game state |
| `CombatKit::tick`, and the freeze of each stopped fighter | every tick, after `ActorKit::tick` | the tick |
| **The scene:** `Scene` | once, from the world, the camera, and the game's `ActorKit::Config` | the game state, in place of the `Camera`, the `Actors`, and the `Fighters` |
| `scene.tick(input, state)` | every tick | the tick, in place of `tick`, `follow`, the moving lines, `CombatKit::tick`, and the freeze of the stopped |
| `scene.layers(state)`, `scene.fade()` | every frame | the frame, in place of `WorldLayers`, the layers per area, and `Fade` |

`world_layers.h`, `scene.h`, and `ActorKit/sprites.h` are the headers that build draw types. Simulation
code includes the others and runs with the engine library alone.

## Lifetimes

What the module keeps a pointer to, and what it copies.

| Object | Rule |
|---|---|
| the maps | yours; the world keeps their addresses, so they outlive the world |
| the `World` | outlives the camera, the solid query, a scene, and the layers, all of which read it on each call; the camera and the layers take it as an argument, the scene keeps its address |
| a `Camera` | a plain value in your state; it copies |
| a `Scene` | a plain value in your state: its camera, config, actors, and fighters are its own, copied in; a copy runs on by itself from where the original was |
| a `SceneActor` | valid while its scene is; it names the scene it came from |
| an `Actor` value | copied by `spawn` and by the scene; a temporary works |
| a script listed by address (`&release`) | outlives every `Actors` value with an actor that lists it: declare it at namespace scope |
| a script listed by value (`pressWhile(…)`) | kept by the actor value and by every actor spawned from it |
| the actor named in a script's `ActorKit::spawn(egg)` | copied when the script is written, and kept for the life of the program |
| `Config::world` | a pointer the scene fills in; by hand, the world outlives the config |
| `Config::bindings`, `Config::handlers` | pointers; both outlive the config and the scene |
| `Config::triggers` | copied into the config |
| the mover's config in `movedBy` | copied, and shared by every actor spawned from the value |
| the `retropp::EngineConfig` an `Actors` is given | copied; a scene reads `EngineConfig::active` |
| a `Fighter` part | copied into the actor value, and shared by every actor spawned from it |
| a `Fighters` | the scene's own, or by hand a plain value in your state beside its `Actors`; it keeps the `EngineConfig`'s timing, and a copy fights on by itself |
| a copy of your state | carries the whole scene, or the camera and every actor: saving and loading is copying your state |
| the result of `WorldLayers`, `Sprites`, `layers` | vectors you own; the sprite and tile spans behind the layers are kept under each layer's key until the next frame |

The common mistake is a script declared inside a function and listed by address:

```cpp
void spawnBell(ActorKit::Actors& actors) {
    const ScriptKit::Script ring{.name = "ring", .on = ActorKit::Interact, .body = {set(BellRung, true)}};
    actors.spawn(ActorKit::Actor{.slot = "actors", .box = {.x = 0, .y = 8, .width = 16, .height = 8},
                                 .scripts = {&ring}},
                 {.layout = 0, .area = 0}, {72, 16});
}   // `ring` is destroyed here, and the bell still points at it
```

`BellRung` is a `ScriptKit::Value<bool>`. Declare the script at namespace scope, as a constant, or list it
by value, `.scripts = {ring}`, so the actor keeps its own copy. A script that other scripts name in `call`,
`stop`, `restart`, or `interrupts` is named by address, so declare that one at namespace scope
([scripts.md](scripts.md)).
