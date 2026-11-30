# Areas reference

Every type and function of `area.h`: what a world is made of, the actors written in it, the check that
it holds together, and the lookups by name and depth.

```cpp
#include "WorldKit/area.h"   // Side, Transition, Span, kNoArea, kSameLayout, Destination, Opening, CellValue,
                             // MapLayer, ReservedLayer, ActorSlot, Place, Reach, AtEdge, AwakeWhen, AnyActor,
                             // AreaActor, LayoutActor, WorldActor, Area, CameraLaw, Layout, World,
                             // validate, ActorZ, LayerZ, placeOf
```

## Contents

- [Overview](#overview)
- [`Side`](#side)
- [`Transition`](#transition)
- [`Span`](#span)
- [`kNoArea`, `kSameLayout`](#knoarea-ksamelayout)
- [`Destination`](#destination)
- [`Opening`](#opening)
- [`CellValue`](#cellvalue)
- [`MapLayer`](#maplayer)
- [`ReservedLayer`](#reservedlayer)
- [`ActorSlot`](#actorslot)
- [`Place`](#place)
- [`Reach`](#reach)
- [`AtEdge`](#atedge)
- [`AwakeWhen`](#awakewhen)
- [`AnyActor`](#anyactor)
- [`AreaActor`, `LayoutActor`, `WorldActor`](#areaactor-layoutactor-worldactor)
- [`Area`](#area)
- [`CameraLaw`](#cameralaw)
- [`Layout`](#layout)
- [`World`](#world)
- [`validate`](#validate)
- [`ActorZ`](#actorz)
- [`LayerZ`](#layerz)
- [`placeOf`](#placeof)

## Overview

A world of one layout with two areas joined by a door, written whole and checked once:

```cpp
enum Layout : std::uint8_t { Overworld };
enum Area : std::uint8_t { Meadow, Lake };

const WorldKit::World world{.layouts = {WorldKit::Layout{
    .name = "overworld",
    .areas = {
        WorldKit::Area{.name = "meadow",
                       .layers = {{.name = "ground", .tiles = &maps.meadow, .art = grassArt, .z = kGroundZ}},
                       .actorSlots = {{.name = "actors", .z = kActorsZ}},
                       .collision = &maps.meadow,
                       .openings = {{.name = "east door", .side = WorldKit::Side::East, .span = {6, 9},
                                     .transition = WorldKit::Transition::Scroll,
                                     .leadsTo = {.area = Area::Lake, .opening = "west door"}}}},
        WorldKit::Area{.name = "lake",
                       .layers = {{.name = "ground", .tiles = &maps.lake, .art = grassArt, .z = kGroundZ}},
                       .actorSlots = {{.name = "actors", .z = kActorsZ}},
                       .collision = &maps.lake,
                       .openings = {{.name = "west door", .side = WorldKit::Side::West, .span = {6, 9},
                                     .transition = WorldKit::Transition::Scroll,
                                     .leadsTo = {.area = Area::Meadow, .opening = "east door"}}}},
    },
    .cellSize = 8,
    .open = Cell::Open,
    .view = kView,
}}};
WorldKit::validate(world);
```

| Name | What it is in your program |
|---|---|
| `maps.meadow`, `maps.lake` | `retropp::IndexGrid`s you loaded, each a room's map, kept alive as long as the world |
| `grassArt` | a `retropp::TileCatalog`: which tile and palette each map value draws as |
| `kGroundZ`, `kActorsZ` | two `std::int32_t` depths from your depth table, the ground below the actors |
| `Cell::Open` | the one value of your collision maps that is walkable |
| `kView` | your `CameraKit::View`: the part of the screen the world is drawn in |

Each area is its own map, in its own pixels. The two openings lead to each other, so the door works both
ways. [concepts.md](concepts.md) explains the model; this page is the reference for each name.

## `Side`

```cpp
enum class Side : std::uint8_t { None, North, South, East, West };
```

The wall an edge opening is in. `None` is the `side` of a spot opening.

```cpp
const WorldKit::Opening door{.name = "east door", .side = WorldKit::Side::East, .span = {6, 9},
                             .leadsTo = {.area = Area::Lake, .opening = "west door"}};
```

| `Side` | The wall | A span counts |
|---|---|---|
| `North`, `South` | the top and bottom rows of the map | columns, from the left |
| `East`, `West` | the right and left columns of the map | rows, from the top |
| `None` | the opening is a spot inside the area | — |

## `Transition`

```cpp
enum class Transition : std::uint8_t { Scroll, Fade, Seamless };
```

How an opening is gone through. `Scroll` is the default.

```cpp
const WorldKit::Opening stairs{.name = "stairs", .at = {.x = 12, .y = 4, .width = 2, .height = 1},
                               .transition = WorldKit::Transition::Fade,
                               .leadsTo = {.area = Area::Cave, .opening = "stairs up"}};
```

| `Transition` | What happens | Where it may be |
|---|---|---|
| `Scroll` | The next area slides in beside this one, lined up with the opening, over the layout's `scrollTicks`; the thing followed is carried `carry` pixels in. | an edge opening, leading to an edge opening in the facing wall with a span of the same length |
| `Fade` | The screen darkens over `fadeTicks`, the thing followed lands on the entrance, the screen lightens over the next layout's `fadeTicks`. | an edge or a spot opening, leading to either kind |
| `Seamless` | The next area is attached beyond the wall for good: drawn there whenever it is in view, solid as its own map says, and crossing the wall makes it current with the picture holding still. | an edge opening whose far end is a seam leading back, in the facing wall, with a span of the same length, in a layout of the same cell size |

[camera.md](camera.md#how-it-follows) has each one tick by tick.

## `Span`

```cpp
struct Span {
    int first = 0;
    int last = 0;
};
```

The cells an edge opening covers along its wall, both ends included, counted from the map's top-left.

```cpp
const WorldKit::Opening eastDoor{.name = "east door", .side = WorldKit::Side::East, .span = {6, 9}};      // rows 6, 7, 8, and 9
const WorldKit::Opening northWall{.name = "north wall", .side = WorldKit::Side::North, .span = {1, 18}};  // columns 1 to 18
```

- **A span is cells of the collision map.** The map's own cells on the span are what is walked through,
  so write them with the open value; the span says where the way out is.
- **`first` is at most `last`,** and both lie on the wall: `validate` rejects a span that runs backward or
  off its wall.
- **Two openings on one wall** have spans that stay apart.

## `kNoArea`, `kSameLayout`

```cpp
inline constexpr int kNoArea = -1;
inline constexpr int kSameLayout = -1;
```

The defaults of a `Destination`'s `area` and `layout`: an opening that leads nowhere, and an opening that
leads within its own layout.

```cpp
const WorldKit::Opening landing{.name = "landing", .at = {.x = 7, .y = 3, .width = 1, .height = 1}};   // an entrance only
```

| Left at | The opening |
|---|---|
| `area = kNoArea` | is an entrance only: things arrive through it, and past its gap the map is solid |
| `layout = kSameLayout` | leads to an area of its own layout |

## `Destination`

```cpp
struct Destination {
    int layout = kSameLayout;
    int area = kNoArea;
    std::string opening;
    retropp::Vec2i offset{};
};
```

Where an opening leads: a layout, an area in it, and the name of an opening in that area. Name the layout
and the area with the enums your game writes for them, whose values are the indices.

```cpp
const WorldKit::Destination lake{.area = Area::Lake, .opening = "west door"};                                  // within the layout
const WorldKit::Destination dungeon{.layout = Layout::DungeonOne, .area = Room::Entrance, .opening = "door"};  // into another layout
const WorldKit::Destination lower{.area = Area::Next, .opening = "west edge", .offset = {.x = 0, .y = 2}};      // the next area two cells lower
```

| Field | Meaning | Default |
|---|---|---|
| `layout` | the layout's index in the world | `kSameLayout`: the opening's own |
| `area` | the area's index in that layout | `kNoArea`: nowhere |
| `opening` | the name of the entrance in that area | empty |
| `offset` | how far the next area is shifted, in this layout's cells, right and down, from where the two openings line it up | `{0, 0}` |

- **`offset` applies to a scroll and a seam,** the two transitions that attach the next area. A fade
  jumps, so its offset stays `{0, 0}`; `validate` rejects another value on one.
- **A seam's two ends carry opposite offsets:** `{0, 2}` on one, `{0, -2}` on the other.
- **The destination is an entrance.** Whether it is also an exit is its own `leadsTo`. A door that works
  both ways is two openings that lead to each other.

## `Opening`

```cpp
struct Opening {
    std::string name;
    Side side = Side::None;
    Span span{};
    retropp::IntRect at{};
    Transition transition = Transition::Scroll;
    Destination leadsTo{};
};
```

A way out of an area, and through `leadsTo` a way into another. Write exactly one of `side` with `span`
(an edge opening: a gap in a wall) and `at` (a spot opening: a rectangle of cells inside the area).

```cpp
const std::vector<WorldKit::Opening> openings{
    {.name = "east door", .side = WorldKit::Side::East, .span = {6, 9}, .transition = WorldKit::Transition::Scroll,
     .leadsTo = {.area = Area::Lake, .opening = "west door"}},
    {.name = "cave mouth", .at = {.x = 12, .y = 4, .width = 2, .height = 1}, .transition = WorldKit::Transition::Fade,
     .leadsTo = {.area = Area::Cave, .opening = "cave exit"}},
    {.name = "north wall", .side = WorldKit::Side::North, .span = {1, 18}, .transition = WorldKit::Transition::Seamless,
     .leadsTo = {.area = Area::Field, .opening = "south wall"}},
    {.name = "pit bottom", .at = {.x = 3, .y = 3, .width = 1, .height = 1}},   // an entrance only
};
```

| Field | Meaning | Default |
|---|---|---|
| `name` | how another area's `leadsTo` names this opening as its entrance, and how a message names it; unique within its area | empty |
| `side`, `span` | an edge opening: the wall, and the cells along it | `None`, `{0, 0}` |
| `at` | a spot opening: cells inside the area, `width` and `height` above 0 | empty |
| `transition` | how it is gone through ([`Transition`](#transition)) | `Scroll` |
| `leadsTo` | where it leads ([`Destination`](#destination)) | nowhere |

A thing goes out through an edge opening when its center passes the wall within the span, and through a
spot when its center comes into the spot's cells from outside them. A thing that lands on a spot stays
there until it steps off and back on ([camera.md](camera.md#follow)).

- **The cells are the map's.** An opening says where the way out is; the collision map says what is
  walkable. Write the doorway cells with the open value.
- **A scroll or a seam is wall to facing wall,** through spans of one length, so the two areas line up.
- **An opening whose `leadsTo` is left at its default** is an entrance only ([`kNoArea`](#knoarea-ksamelayout)).

## `CellValue`

```cpp
struct CellValue {
    std::uint16_t value = 0;

    constexpr CellValue() = default;
    constexpr CellValue(std::uint16_t number);
    template <class E> requires std::is_enum_v<E> constexpr CellValue(E cell);
};
```

A value a collision map's cell holds, written as the map's own enumerator or as a number. It is the type
of `Layout::open`.

```cpp
const WorldKit::CellValue open = Cell::Open;             // the enumerator
const WorldKit::CellValue floor = std::uint16_t{255};    // the number
WorldKit::Layout overworld{.name = "overworld", .open = Cell::Open};
```

| Written as | `value` |
|---|---|
| an enumerator of any enum, `Cell::Open` | the enumerator's number |
| a `std::uint16_t` | the number itself |
| left out | 0 |

## `MapLayer`

```cpp
struct MapLayer {
    std::string name;
    const retropp::IndexGrid* tiles = nullptr;
    retropp::TileCatalog art{};
    std::int32_t z = 0;
};
```

One tile map of an area, drawn on a layer of its own at the depth you declare. The ground is a map layer;
a path under the player's feet, a canopy over the player's head, and the roof of a cave mouth are more of
them.

```cpp
const std::vector<WorldKit::MapLayer> layers{
    {.name = "ground", .tiles = &maps.glade, .art = forestArt, .z = kGroundZ},
    {.name = "canopy", .tiles = &maps.gladeCanopy, .art = overlayArt, .z = kOverheadZ},
};
```

| Field | Meaning | Default |
|---|---|---|
| `name` | part of the layer's key, `"area:<layout>:<area>:<name>"`; unique among the area's layers and slots; what [`LayerZ`](#layerz) finds the layer by | empty |
| `tiles` | the map: one value per cell, the size of the area's collision map | null: a [reserved layer](#reservedlayer) |
| `art` | the `retropp::TileCatalog` each map value is drawn through | empty |
| `z` | the layer's depth on the engine's z axis, lower below | 0 |

- **`art` is an engine `TileCatalog`,** so two areas drawn from the same map values can look different,
  and one layer can draw from several sheets (the engine's `docs/guide/tilemaps.md`).
- **A layer that covers part of the area is see-through in its other cells** when their catalog entries
  name a slot whose every pixel is in the sheet's transparent-index set (`retropp::TransparentIndices`,
  given when the sheet is uploaded). What is below shows through, as it does through the gaps inside a
  tile, such as the space between a canopy's leaves ([how-to.md](how-to.md)).
- **Every layer's map is the size of the collision map.** `validate` rejects another size.
- **The map is yours and outlives the world.** The layer keeps its address.

## `ReservedLayer`

```cpp
struct ReservedLayer {
    std::string name;
    std::int32_t z = 0;

    operator MapLayer() const;   // this name and depth, `tiles` null
};
```

A depth an area holds, under a name, for a layer your game builds itself: rain over the actors, a shadow
under them, an effect between two map layers. Write it among the area's `layers`; it converts to a
`MapLayer` whose `tiles` is null, and `WorldLayers` skips it. Each frame, your game builds a layer of any
kind LayerKit builds, for each area on screen that reserves it, at the depth
[`LayerZ`](camera.md#actorz-layerz-by-shown) gives for that area.

```cpp
.layers = {{.name = "ground", .tiles = &maps.yard, .art = groundArt, .z = kGroundZ},
           WorldKit::ReservedLayer{.name = "rain", .z = kRainZ},              // over the actors, under the canopy
           {.name = "canopy", .tiles = &maps.yardCanopy, .art = canopyArt, .z = kCanopyZ}},
.actorSlots = {{.name = "actors", .z = kActorsZ}},                           // kActorsZ < kRainZ < kCanopyZ
```

[how-to.md](how-to.md#draw-a-layer-of-your-own-among-the-worlds) has the frame side whole.

| A reserved layer | Rule |
|---|---|
| its `name` | a layer name of its area: unique among the area's layers and slots, and what `LayerZ` finds it by |
| its `z` | orders it among the area's layers and slots, and is checked by `validate` as theirs are |
| in `WorldLayers` | skipped: your game builds the layer |
| in `TopZ` | counts like any layer |
| its `art` | stays empty: `validate` reads a layer with art and a null `tiles` as a map layer missing its map |

- **Build the layer for every area on screen that reserves it,** with that area's `Shown`, as you build an
  actor layer. A layer built for the current area alone is missing from a neighbor across a seam.
- **Give each area's layer a key of its own,** such as the area's numbers in it, so each keeps its scroll.

## `ActorSlot`

```cpp
struct ActorSlot {
    std::string name;
    std::int32_t z = 0;
};
```

A named depth in an area for the things that move in it: the player, the people and creatures in it. A
slot is a depth alone; your game draws its sprites there, through [`Actors`](drawing.md#actors), on a layer of
its own at the depth [`ActorZ`](camera.md#actorz-layerz-by-shown) gives for an area on screen, or through
a [`Scene`](scene.md#drawing), and they land among the area's map layers: over every map layer below the
slot's depth and under every one above it.

```cpp
.actorSlots = {{.name = "actors", .z = kActorsZ},     // over the ground, under the canopy
               {.name = "flyers", .z = kFlyersZ}},    // over the canopy: kCanopyZ < kFlyersZ
```

| Field | Meaning | Default |
|---|---|---|
| `name` | what a game asks for the slot by; unique among the area's layers and slots | empty |
| `z` | its depth, on the same axis as the map layers | 0 |

An area has as many slots as it needs, zero included: an `"actors"` slot over the ground and under a
canopy, a `"flyers"` slot above the canopy, a `"swimmers"` slot under a water surface.

## `Place`

```cpp
struct Place {
    int layout = 0;
    int area = 0;
};
```

A layout and an area in it: the pair the module hands back when a game needs both (the place entered, a
`WorldActor`'s `in`), and the pair the lookups take. Two places compare equal when both numbers do.

```cpp
const WorldKit::Place start{.layout = Layout::Overworld, .area = Area::Meadow};
const WorldKit::Place treasury = WorldKit::placeOf(world, "dungeon-one", "treasury");
```

## `Reach`

```cpp
enum class Reach : std::uint8_t { Area, Layout, World };
```

How far an actor of a [scene](scene.md) may roam. An actor written in an area's `actors` has
`Reach::Area`, in a layout's `Reach::Layout`, and in the world's `Reach::World`; `SceneActor::reach`
changes it while the game runs ([scene.md](scene.md#reach)).

```cpp
state.scene.actor("hound").reach(WorldKit::Reach::World);   // the hound goes anywhere from now
```

| `Reach` | Inside it | Its edge |
|---|---|---|
| `Area` | its own area | every opening out of it |
| `Layout` | every area of its layout | every opening into another layout |
| `World` | every area of the world | — |

An actor goes through an opening inside its reach by the opening's transition
([scene.md](scene.md#where-an-actor-goes-through-an-opening)). An opening outside it is the edge of its
reach, where its [`AtEdge`](#atedge) applies.

## `AtEdge`

```cpp
enum class AtEdge : std::uint8_t { Stop, Despawn, Hide };
```

What an actor does at an opening that leads outside its reach. Written on its entry, `.atEdge`, and
changed with `SceneActor::atEdge`.

```cpp
.actors = {{.actor = Bat(art), .at = {24, 24}, .atEdge = WorldKit::AtEdge::Despawn}},   // gone up the stairs
```

| `AtEdge` | At a gap in a wall | At a spot |
|---|---|---|
| `Stop` (the default) | It is held there, its box inside its area. | It walks across the spot and stays in its area. |
| `Despawn` | It goes out and is removed: its id is retired. | It is removed on the tick its center steps onto the spot. |
| `Hide` | It goes out and is put away. | It is put away on the tick its center steps onto the spot. |

A hidden actor is out of the world, outside every area: every layer leaves it out, every tick passes over
it, and walkers pass through where it stood. It keeps its id, its values, and where its scripts are, and
comes back when the game puts it in a place of the world with `actors().moveTo`
([scene.md](scene.md#the-edge-of-a-reach)).

## `AwakeWhen`

```cpp
enum class AwakeWhen : std::uint8_t { Always, InLayout, OnScreen };
```

When an actor of a scene is awake, taking part in each tick. The rest of the time it is frozen: it holds
exactly as it is, still drawn and still solid, and carries on from there when it wakes.

```cpp
.actors = {{.actor = Gardener(art), .in = GroundsArea::Garden, .at = {96, 40}, .awakeWhen = WorldKit::AwakeWhen::InLayout}},
```

| `AwakeWhen` | The actor is awake |
|---|---|
| `Always` (the default) | all the time |
| `InLayout` | while any area of the layout it is in is on screen |
| `OnScreen` | while the area it is in is on screen |

On screen is what the camera shows: its own area, the areas across seams in view, and the area scrolling
in ([scene.md](scene.md#awake-or-frozen)).

## `AnyActor`

```cpp
class AnyActor {
public:
    AnyActor() = default;
    template <class T> AnyActor(T actor);         // holds a copy of `actor`
    explicit operator bool() const noexcept;      // whether it holds a value
    template <class T> const T* as() const noexcept;
};
```

An actor value held for a scene. You write it as `.actor = Guard(art)`, with any function or value giving
an `ActorKit::Actor`; the scene reads it back as that `ActorKit::Actor`. It holds any type, so `area.h`
includes the engine's and WorldKit's headers alone.

```cpp
const WorldKit::AnyActor held = Guard(art);
const ActorKit::Actor* guard = held.as<ActorKit::Actor>();   // the value, or nullptr for another type
```

| Member | Returns |
|---|---|
| `AnyActor()` | an empty one |
| `AnyActor(actor)` | one that holds a copy of `actor` |
| `operator bool()` | whether it holds a value |
| `as<T>()` | the value when it is a `T`; `nullptr` when it holds another type or is empty |

- **Copies share the one value they hold.**
- **`validate` rejects an entry whose `actor` is empty.** The scene rejects one that holds another type
  than `ActorKit::Actor`, with `std::logic_error`.

## `AreaActor`, `LayoutActor`, `WorldActor`

```cpp
struct AreaActor {
    std::string name;
    AnyActor actor;
    retropp::Vec2i at{};
    AtEdge atEdge = AtEdge::Stop;
    AwakeWhen awakeWhen = AwakeWhen::Always;
};

struct LayoutActor {
    std::string name;
    AnyActor actor;
    int in = 0;
    retropp::Vec2i at{};
    AtEdge atEdge = AtEdge::Stop;
    AwakeWhen awakeWhen = AwakeWhen::Always;
};

struct WorldActor {
    std::string name;
    AnyActor actor;
    Place in{};
    retropp::Vec2i at{};
    AtEdge atEdge = AtEdge::Stop;
    AwakeWhen awakeWhen = AwakeWhen::Always;
};
```

An actor that starts in the world: an entry of an area's, a layout's, or the world's `actors`. Where you
write it is how far it may roam, its [`Reach`](#reach):

```cpp
const WorldKit::AreaActor guard{.actor = Guard(art), .at = {40, 64}};                              // in an area's actors: stays there
const WorldKit::LayoutActor hound{.actor = Hound(art), .in = CastleArea::WideHall, .at = {120, 80}};   // in a layout's: roams it
const WorldKit::WorldActor marker{.name = "marker", .actor = Marker(art), .in = {Castle, Hall}, .at = {76, 68}};   // in the world's: anywhere
```

`Guard`, `Hound`, `Marker`, and `art` are your functions returning an `ActorKit::Actor` and what they make
it from; `Castle`, `Hall`, and `CastleArea::WideHall` are your layout and area numbers.
[scene.md](scene.md#overview) shows the three written in a world.

| Field | Meaning | Default |
|---|---|---|
| `name` | what `Scene::actor` and `Scene::follow` find it by; unique across the whole world | empty: found by its id |
| `actor` | the `ActorKit::Actor` it is | empty, which `validate` rejects |
| `in` | `LayoutActor`: an area index of its layout; `WorldActor`: a place of the world | area 0; layout 0 area 0 |
| `at` | its top-left in that area's pixels, put exactly there, walls included | (0, 0) |
| `atEdge` | what it does at the edge of its reach ([`AtEdge`](#atedge)) | `Stop` |
| `awakeWhen` | when it is awake ([`AwakeWhen`](#awakewhen)) | `Always` |

- **The scene spawns every entry when it is built,** in the order the world is written: for each layout,
  each area's entries and then the layout's; then the world's ([scene.md](scene.md#constructors)).
- **`Scene::spawn` takes the same entries while the game runs.**
- **A world with a system of its own for what lives in it** leaves every `actors` empty.

## `Area`

```cpp
struct Area {
    std::string name;
    std::vector<MapLayer> layers;
    std::vector<ActorSlot> actorSlots;
    const retropp::IndexGrid* collision = nullptr;
    std::vector<Opening> openings;
    std::vector<AreaActor> actors;
};
```

One place of the world: a dungeon room, an overworld screen, a cave. Every position in an area is in that
area's own pixels, from its map's top-left; the area's size is its collision map's.

```cpp
WorldKit::Area meadow{.name = "meadow",
                      .layers = {{.name = "ground", .tiles = &maps.meadow, .art = grassArt, .z = kGroundZ},
                                 {.name = "overhang", .tiles = &maps.meadowRock, .art = overlayArt, .z = kOverheadZ}},
                      .actorSlots = {{.name = "actors", .z = kActorsZ}},
                      .collision = &maps.meadow,
                      .openings = {{.name = "east door", .side = WorldKit::Side::East, .span = {6, 9},
                                    .leadsTo = {.area = Area::Lake, .opening = "west door"}}},
                      .actors = {{.actor = Sheep(art), .at = {40, 64}}}};
```

`Sheep` is your function returning an `ActorKit::Actor`.

| Field | Meaning | Default |
|---|---|---|
| `name` | unique within its layout; how [`placeOf`](#placeof) finds the area and how every message names it | empty, which `validate` rejects |
| `layers` | at least one: map layers and reserved layers, in any order; each one's `z` places it | empty, which `validate` rejects |
| `actorSlots` | any number, in any order | empty |
| `collision` | the area's map of what is solid, and its size | null, which `validate` rejects |
| `openings` | its ways out and in | empty |
| `actors` | who starts here and stays here ([`AreaActor`](#areaactor-layoutactor-worldactor)) | empty |

- **Every depth is your game's,** from the one table it keeps its depths in. An area alone on screen is
  drawn at exactly those depths; with more areas on screen, the depths are spread so every lower one stays
  under every higher one ([drawing.md](drawing.md#how-the-layers-stack)).
- **Collision, the openings, and the camera read the collision map alone.** The layers are drawn.
- **The maps are yours and outlive the world.**

## `CameraLaw`

```cpp
using CameraLaw = std::function<retropp::Vec2i(retropp::IntRect bounds, retropp::PixelSize view, retropp::Vec2i focus)>;
```

Where the camera should be within an area, given the rectangle it may show, the view's size, and the point
it looks at. `CameraKit::follow` is one, and the default; any function of this shape fits, including a
lambda that reads your game's own state.

```cpp
WorldKit::Layout layout{.name = "overworld", .camera = sideScroll};
```

`sideScroll` is your function of the law's shape.

| Argument | What the module passes |
|---|---|
| `bounds` | the current area's rectangle, in its own pixels from (0, 0), reaching across each seam into the area beyond |
| `view` | the layout's `view.size` |
| `focus` | the center of the box the camera follows |

How the camera gets to the law's place is the module's: [camera.md](camera.md#how-it-follows).

## `Layout`

```cpp
struct Layout {
    std::string name;
    std::vector<Area> areas;
    std::vector<LayoutActor> actors;
    int cellSize = 8;
    CellValue open{};
    CameraKit::View view{};
    CameraLaw camera = CameraKit::follow;
    std::uint32_t scrollTicks = 32;
    int carry = 16;
    bool scrollAligns = false;
    std::uint32_t fadeTicks = 16;
    retropp::Rgba8 fadeColor{};
    std::uint32_t seamDepth = 0;
};
```

A named set of areas that share one cell size, one open value, one view, one camera law, and the settings
of their transitions: an overworld, a dungeon. Area indices are positions in `areas`.

```cpp
WorldKit::Layout dungeon{
    .name = "dungeon-one",
    .areas = {entrance, hall, treasury},
    .cellSize = 8,
    .open = Cell::Open,
    .view = kView,
    .scrollTicks = 48,                            // a slower scroll than the default 32
    .fadeColor = retropp::Rgba8{255, 255, 255},   // fades to white
};
```

`entrance`, `hall`, and `treasury` are `WorldKit::Area`s of yours.

| Field | Meaning | Default |
|---|---|---|
| `name` | unique within the world | empty, which `validate` rejects |
| `areas` | its areas; the indices are their ids | empty |
| `actors` | who starts in its areas and roams it ([`LayoutActor`](#areaactor-layoutactor-worldactor)) | empty |
| `cellSize` | the side of one map cell, in pixels | 8 |
| `open` | the one collision-map value that is walkable; every other value is solid | 0 |
| `view` | the part of the screen the world is drawn in, and where it sits | empty |
| `camera` | where the camera is within an area ([`CameraLaw`](#cameralaw)) | `CameraKit::follow` |
| `scrollTicks` | how many ticks a scroll out of one of these areas takes | 32 |
| `carry` | how far a scroll carries the thing followed into the next area, in pixels | 16 |
| `scrollAligns` | whether a scroll also moves the camera across the exit's axis | `false` |
| `fadeTicks` | how many ticks the screen takes to darken leaving one of these areas, and to lighten arriving in one | 16 |
| `fadeColor` | the color the screen fades to | black at alpha 0 |
| `seamDepth` | how many seams away an area in view is drawn; 0 for any number | 0 |

- **The scroll settings are the leaving layout's;** a fade darkens in the layout being left and lightens
  in the one entered.
- **`scrollAligns`:** a scroll slides the camera along the exit's axis. With `scrollAligns`, it also
  moves across that axis, as it slides, the least it must for the view to lie within the next area when
  that area is at least as big as the view there; a smaller area lands where the opening lines it up either
  way ([camera.md](camera.md#a-scroll-in-numbers)).
- **`seamDepth`** is how far through seams the camera looks for areas to show: 1 for the areas joined to
  the current one, 2 for those and the areas joined to them, and 0 for every area a chain of seams
  reaches. The camera's law and the solid query reach one seam whatever it is.
- **A layout is a plain value:** it copies, and the camera reads it on every call.

## `World`

```cpp
struct World {
    std::vector<Layout> layouts;
    std::vector<WorldActor> actors;
};
```

The whole world: its layouts, whose indices are their ids, and the actors that start in it and go
anywhere ([`WorldActor`](#areaactor-layoutactor-worldactor)). Every camera call takes it.

```cpp
const WorldKit::World world{
    .layouts = {overworld, dungeon},
    .actors = {{.name = "hero", .actor = Hero(art), .in = {Layout::Overworld, Area::Meadow}, .at = {72, 56}}},
};
WorldKit::validate(world);
```

`overworld` and `dungeon` are `WorldKit::Layout`s of yours, and `Hero` your function returning an
`ActorKit::Actor`.

- **Build it once,** after the maps load, and call [`validate`](#validate) on it.
- **It outlives everything that reads it:** the camera, a scene, the solid query, the layers.

## `validate`

```cpp
void validate(const World& world);
```

Checks the world and throws `std::invalid_argument` for the first problem it finds. Call it once after
building the world, so a wrong link is found at startup. Each message names the layout and the area by
index and by name, and the layer, slot, opening, or actor by name:
`WorldKit: layout 0 'overworld' area 1 'lake' opening 'east door' …`.

```cpp
const WorldKit::World world = buildWorld(maps, art);
WorldKit::validate(world);
```

The checks run layout by layout, and within a layout area by area — each area's names, maps, layers,
slots, openings, and actors in that order — then the layout's actors; then the world's actors.

| Rejected | Message ends |
|---|---|
| a layout whose name is empty | `layout N has no name` |
| two layouts with one name | `is named twice` |
| a cell size of zero or less | `'s cell size must be positive` |
| an area whose name is empty | `area N has no name` |
| two areas of one layout with one name | `is named twice` |
| an area with no collision map | `has no collision map` |
| an area with no layers | `has no layers` |
| a layer whose name is empty | `has a layer with no name` |
| a layer that sets `art` and leaves `tiles` null: a map layer missing its map | `layer '…' has art but no map` |
| a layer whose map is another size than the collision map | `layer '…''s map differs in size from the collision map` |
| two layers or slots in one area with one name | `layer '…' is named twice` |
| two layers or slots in one area at one depth | `layer '…' is at the same depth as layer '…'` |
| a layer or slot at a depth `z` for which `z × N` or `z × N + N − 1` leaves `std::int32_t`, N the number of areas in the world | `layer '…' is at a depth out of range for a world of N areas` |
| an actor slot with no name | `has an actor slot with no name` |
| an opening with no name | `has an opening with no name` |
| two openings in one area with one name | `opening '…' is named twice` |
| an opening with `side` at `None` and an empty `at`, or with both set | `must be in one wall or at one spot` |
| a span that runs backward or off its wall | `'s span is off its wall` |
| a spot off the map | `is off the map` |
| two openings on one wall whose spans overlap, or two spots that overlap | `overlaps opening '…'` |
| a destination naming a layout the world lacks | `leads to layout N, which does not exist` |
| a destination naming an area that layout lacks | `leads to area N of layout M, which does not exist` |
| a destination naming an opening that area lacks | `leads to '…' in area N of layout M, which has no such opening` |
| a fade with an offset | `fades, so it takes no offset` |
| a seam at a spot | `joins seamlessly, so it must be in a wall` |
| a scroll from a spot, or a scroll or seam into a wall other than the one facing the exit's | `scrolls, so it and '…' must be in facing walls` / `joins seamlessly, so it and '…' must be in facing walls` |
| a scroll or seam whose two spans differ in length | `scrolls into '…', whose span is a different length` / `joins seamlessly into '…', whose span is a different length` |
| a seam into a layout of another cell size | `joins seamlessly into layout N, whose cell size differs` |
| a seam whose far end is another transition | `joins seamlessly into '…', which is not seamless` |
| a seam whose far end leads elsewhere | `joins seamlessly into '…', which does not lead back to it` |
| a seam whose far end's offset differs from the negation of its own | `joins seamlessly into '…', whose offset is not the negation of its own` |
| an actor entry whose `actor` is empty | `actor N '…' has no actor` |
| an actor name used twice anywhere in the world, every level together | `actor N '…' is named twice` |
| a layout's actor whose `in` is an area the layout lacks | `actor N '…' is in area A, which the layout lacks` |
| a world's actor whose `in` is a place the world lacks | `actor N '…' is in layout L area A, which the world lacks` |

An actor entry is named by its level, its index among that level's `actors`, and its name:
`WorldKit: layout 0 'castle' area 0 'hall' actor 0 'guard' …` for an area's,
`WorldKit: layout 0 'castle' actor 0 '' …` for a layout's, and `WorldKit: actor 0 'marker' …` for the
world's. The entries are checked in the order the scene spawns them, so the second use of a name is the
one named. Unnamed entries are any number.

- **The depth rule keeps every depth in the engine's range whatever is on screen:** with N areas in the
  world, a layer declared at `z` is drawn between `z × N` and `z × N + N − 1`
  ([drawing.md](drawing.md#how-the-layers-stack)).
- **Left to your game's own tests:** that the map's cells agree with the openings (a doorway cell at each
  span, open in the collision map), and that a scroll or a fade leads back.

## `ActorZ`

```cpp
std::int32_t ActorZ(const World& world, Place place, std::string_view slot);
```

The depth the area at `place` declares for its actor slot named `slot`: the depth the slot is drawn at
while that area is alone on screen. Call it to read back what the world declares.

```cpp
const std::int32_t declared = WorldKit::ActorZ(world, {.layout = Layout::Overworld, .area = Area::Lake}, "actors");
```

| Called with | Returns or throws |
|---|---|
| a place and a slot the area has | the slot's declared `z` |
| a place and a slot the area lacks | `std::out_of_range`: `WorldKit: layout L '…' area A '…' has no actor slot '…'` |

For the depth to build a layer at, call the form that takes the area's `Shown`
([camera.md](camera.md#actorz-layerz-by-shown)): it equals this one while the area is alone on screen,
and is spread among the areas on screen otherwise.

## `LayerZ`

```cpp
std::int32_t LayerZ(const World& world, Place place, std::string_view name);
```

The depth the area at `place` declares for its layer named `name`, a [reserved layer](#reservedlayer) or
a map layer: the depth the layer is drawn at while that area is alone on screen.

```cpp
const std::int32_t rain = WorldKit::LayerZ(world, {.layout = Layout::Overworld, .area = Area::Meadow}, "rain");
```

| Called with | Returns or throws |
|---|---|
| a place and a layer the area has | the layer's declared `z` |
| a place and a layer the area lacks | `std::out_of_range`: `WorldKit: layout L '…' area A '…' has no layer '…'` |

As with `ActorZ`, the form that takes the area's `Shown` ([camera.md](camera.md#actorz-layerz-by-shown))
is the depth to build a layer at.

## `placeOf`

```cpp
Place placeOf(const World& world, std::string_view layout, std::string_view area);
```

The place of the area named `area` in the layout named `layout`. Call it where a game names its places in
text: a table of warps, a save file, a debug console.

```cpp
const WorldKit::Place treasury = WorldKit::placeOf(world, "dungeon-one", "treasury");
WorldKit::Camera camera{treasury.layout, treasury.area};
```

| Called with | Returns or throws |
|---|---|
| a layout and an area of it, by name | their place |
| a layout the world has, and an area it lacks | `std::out_of_range`: `WorldKit: layout N '…' has no area '…'` |
| a layout the world lacks | `std::out_of_range`: `WorldKit: the world has no layout '…'` |

It walks the world's layouts and areas in order. A game that looks the same place up every tick looks it
up once and keeps the `Place`.
