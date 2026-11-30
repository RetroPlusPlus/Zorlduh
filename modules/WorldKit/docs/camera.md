# Camera reference

Every type and member of `camera.h` and `solids.h`: the camera that keeps the screen in an area and
takes the thing it follows through the openings, what it hands back each tick, the areas it shows, and
the solid query.

```cpp
#include "WorldKit/camera.h"   // Step, Shown, ActorZ and LayerZ by Shown, and Camera
#include "WorldKit/solids.h"   // AreaSolids
```

## Contents

- [Overview](#overview)
- [`Camera`](#camera)
  - [`Camera(layout, area)`](#cameralayout-area)
  - [`layout`, `area`](#layout-area)
  - [`transitioning`](#transitioning)
  - [`solids`](#solids)
  - [`place`](#place)
  - [`follow`](#follow)
  - [`position`](#position)
  - [`scroll`](#scroll)
  - [`shown`](#shown)
  - [`fade`](#fade)
- [How it follows](#how-it-follows)
- [A scroll in numbers](#a-scroll-in-numbers)
- [A fade's landing](#a-fades-landing)
- [A seam in numbers](#a-seam-in-numbers)
- [`Step`](#step)
- [`Shown`](#shown-1)
- [`ActorZ`, `LayerZ` by `Shown`](#actorz-layerz-by-shown)
- [`AreaSolids`](#areasolids)

## Overview

A game that drives the camera by hand keeps one `Camera` in its state and, each tick, moves the thing the
screen follows against the camera's solids, hands the camera that thing's box, and applies the move the
camera hands back:

```cpp
WorldKit::Camera camera{Layout::Overworld, Area::Meadow};
camera.place(world, hero.box());                                   // at the start: look at the hero at once

// Each tick.
if (!camera.transitioning()) {
    hero.walk(input, camera.solids(world));                        // your movement, against what is solid here
}
const WorldKit::Step step = camera.follow(world, hero.box());
hero.moveBy(step.move);                                            // the carry through a door, the jump of a fade
if (step.entered) {
    areaName.reset(step.entered->layout, step.entered->area);      // your reaction to a new area
}

// Each frame.
frame.layers = WorldKit::WorldLayers(camera, world);
frame.layers.push_back(WorldKit::Actors(camera, world, "actors", {HeroSprite(hero)}));
frame.regions = WorldKit::Fade(camera, world);
```

| Name | What it is in your program |
|---|---|
| `world` | your validated `WorldKit::World` |
| `Layout::Overworld`, `Area::Meadow` | your layout and area numbers |
| `hero` | the thing the screen follows; `box()` is its collision box in its area's pixels, `walk` your movement, `moveBy` adds a `retropp::Vec2i` to its position |
| `input` | your input value for the tick |
| `areaName` | something of your game's that reacts to a new area |
| `frame` | the `retropp::FrameDrawState` you hand the renderer |
| `HeroSprite` | your component returning the hero's `LayerKit::Sprites` |

A game that hands its camera to a [`Scene`](scene.md) reaches it through `scene.camera()`, where every
member below works as written, and the scene makes the `follow` and `moveBy` calls for the actor it is
told to follow.

## `Camera`

```cpp
class Camera {
public:
    Camera(int layout, int area) noexcept;

    int layout() const noexcept;
    int area() const noexcept;
    bool transitioning() const noexcept;
    AreaSolids solids(const World& world) const noexcept;

    void place(const World& world, retropp::IntRect box);
    Step follow(const World& world, retropp::IntRect box);

    retropp::Vec2i position() const noexcept;
    retropp::LayerScroll scroll(const World& world) const noexcept;
    std::vector<Shown> shown(const World& world) const;
    float fade(const World& world) const noexcept;
};
```

Where in the world the screen is: which layout and area, where the camera looks in it, and the scroll or
fade running. It holds a `CameraKit::Camera` and places it by the layout's camera law. A `Camera` is a
plain value: it copies, and every call takes the world and reads it afresh.

### `Camera(layout, area)`

```cpp
Camera(int layout, int area) noexcept;
```

A camera in area `area` of layout `layout`, looking at the area's top-left. Build it with your enums.

```cpp
WorldKit::Camera camera{Layout::Overworld, Area::Meadow};
```

- **Call `place` next,** for a first frame that looks at the thing followed; otherwise the camera comes to
  it on the first `follow`.

### `layout`, `area`

```cpp
int layout() const noexcept;
int area() const noexcept;
```

The place the camera is in. Read them to know where the screen is at any moment: which music to play,
which area's things to draw.

```cpp
if (camera.layout() == Layout::DungeonOne) {
    music.play(dungeonTheme);
}
```

`music` and `dungeonTheme` are your game's.

| During | `area()` is |
|---|---|
| the time between transitions | the area the screen shows |
| a scroll | the area being left, until the scroll's last tick |
| a fade | the area being left until the switch at the layout's `fadeTicks`; the next area from then |
| a seamless crossing | the next area from the tick the followed box's center crosses the wall |

### `transitioning`

```cpp
bool transitioning() const noexcept;
```

Whether a scroll or a fade is running. Leave the thing followed to the camera while one is: the move it
hands back is the whole of that thing's motion.

```cpp
if (!camera.transitioning()) {
    hero.walk(input, camera.solids(world));
}
```

- **A seamless crossing is instant:** `transitioning()` stays false through it.

### `solids`

```cpp
AreaSolids solids(const World& world) const noexcept;
```

What is solid in the current area ([`AreaSolids`](#areasolids)). Hand it to whatever moves: a walker from a
movement module, or a mover of your own.

```cpp
walker.walk(config, directions, camera.solids(world));
```

- **It is a small value:** build one per call.
- **During a scroll it answers for the area being left.**

### `place`

```cpp
void place(const World& world, retropp::IntRect box);
```

Looks at `box` at once, by the layout's camera law: for the start, and after a jump of your own. A
transition in progress is dropped.

```cpp
camera.place(world, hero.box());
```

| After `place` | What holds |
|---|---|
| the camera's position | the law's place for the box's center |
| `transitioning()` | false |
| the box on a spot opening | stays: the spot starts a fade when a center comes into it from outside, afterward |

### `follow`

```cpp
Step follow(const World& world, retropp::IntRect box);
```

One tick. Call it once a tick with the box of the thing followed, where that thing is now, and apply the
[`Step`](#step) it returns to the thing's position.

```cpp
const WorldKit::Step step = camera.follow(world, hero.box());
hero.moveBy(step.move);
```

| While | `follow` |
|---|---|
| the time between transitions | follows the box ([How it follows](#how-it-follows)); `move` is zero. The box's center going out through an opening that leads somewhere starts that opening's transition: out past a wall within a gap's span, or into a spot from outside it. |
| the center crosses a seam | makes the next area current on this tick: `move` is the change into its pixels, the camera makes the same change so the picture holds still, `entered` is the next place |
| a scroll runs | slides the camera; `move` is this tick's share of the layout's `carry`, and on the last tick also the change into the next area's pixels, with `entered` set |
| a fade runs | darkens the screen over the layout's `fadeTicks`; at the switch `move` is the jump onto the entrance and `entered` is set; then lightens over the next layout's `fadeTicks` |

- **Hand in the box where it is now, every tick,** carried by the moves so far. The scroll's last tick and
  the fade's switch read it.
- **A spot starts a fade once per visit.** A box that lands on a spot, or is placed on one, goes through
  it after stepping off and back on.
- **The span alone starts a transition:** past the wall beside it, the solid query holds the box inside.

### `position`

```cpp
retropp::Vec2i position() const noexcept;
```

The world pixel at the view's top-left, in the current area's pixels (the area being left, during a
scroll).

```cpp
const retropp::Vec2i at = camera.position();
```

### `scroll`

```cpp
retropp::LayerScroll scroll(const World& world) const noexcept;
```

The scroll a layer takes to show the current area's pixels where the camera looks: the position less the
layout's `view.origin`. `Actors` puts it on the layer it builds; a layer of your own in the current area's
pixels takes it too.

```cpp
frame.layers.push_back(LayerKit::SpriteLayer("effects", effectsZ, {Sparks(state)}, {.scroll = camera.scroll(world)}));
```

`effectsZ` is a depth above `TopZ(world)` and `Sparks` your component.

### `shown`

```cpp
std::vector<Shown> shown(const World& world) const;
```

The areas on screen, with the scroll each one's layer takes ([`Shown`](#shown-1)). Walk it each frame to
build a layer of your own for every area in view.

```cpp
for (const WorldKit::Shown& shown : camera.shown(world)) {
    const std::string key = "things:" + std::to_string(shown.layout) + ":" + std::to_string(shown.area);
    frame.layers.push_back(LayerKit::SpriteLayer(key, WorldKit::ActorZ(world, shown, "actors"), {Things(shown)},
                                                 {.scroll = shown.scroll, .regions = WorldKit::ViewStencil(view)}));
}
```

`Things` is your component for one area's sprites, and `view` your `CameraKit::View`.

| Entry | When it is listed |
|---|---|
| the current area | always, first |
| an area reached through seams: joined to the current one, or to an area joined to it, and so on | when its attached rectangle meets the view, as many seams away as the layout's `seamDepth` allows (any number when it is 0); once each, nearer areas first |
| the next area of a scroll | while the scroll runs, last |

- **An area out of view is still passed through,** so an area beyond it that is in view is found.
- **Each area is placed by the shortest chain of seams** that reaches it.
- **It walks the seams on every call.** Call it once a frame and keep the vector.

### `fade`

```cpp
float fade(const World& world) const noexcept;
```

How dark the screen is, 0 to 1. `Fade` reads it to build the frame's fill; read it yourself to dim a HUD
with the world.

```cpp
hud.alpha = 1.0f - camera.fade(world);
```

| Tick of a fade with `fadeTicks` 16 | `fade()` |
|---|---|
| before it starts, and after it ends | 0 |
| tick 15 | 15/16 |
| tick 16, the switch | 1 |
| tick 17 | 15/16, lightening over the next layout's `fadeTicks` |
| tick 31 | 1/16 |
| tick 32 | 0, and `transitioning()` is false |

## How it follows

The layout's camera law says where the camera should be for the box, over the current area's rectangle
reaching across each seam into the area beyond ([`CameraLaw`](areas.md#cameralaw)). On each axis along
which that rectangle is at least as big as the view, the camera moves only when the box moves, with the
box's own step on that axis, toward the law's place, stopping there, and only with a step in that
direction.

| The box | The camera, on an axis with room to follow |
|---|---|
| stands still | stays |
| steps toward the law's place for it | comes that step closer, and stops at the place |
| steps away from the law's place | stays |
| is at the law's place and steps | moves with it: `CameraKit::follow` exactly |

| The rectangle, on an axis | The camera |
|---|---|
| at least as big as the view | follows as above |
| smaller than the view | holds still until the next transition |

In an area on its own this is `CameraKit::follow` exactly: the box stays centered until an edge stops the
camera, and walking back from the edge the camera waits until the box is centered again. After a seam or a
scroll has left the camera away from the law's place, the camera stays there and comes to the place only
as the box walks toward it. `place`, and the switch of a fade, go straight to the law's place.

## A scroll in numbers

With the defaults (32 ticks, a carry of 16), a 10 × 8 box, and a 160-pixel-wide area whose east door is
rows 6–9:

| Tick | What happens |
|---|---|
| the box's center reaches x = 160 within the door's rows | the scroll starts; the next area's left edge is 160 px right; `move` is zero |
| 1 to 31 | the camera slides right, 5 px a tick; `move` is this tick's share of the carry, 0 or 1 px |
| 16 | the camera is 80 px over, halfway; the box has been carried 8 px |
| 32 | `move` is the last share of the carry less (160, 0): the box is in the next area's pixels, 16 px in from its west wall; `entered` is the next place; the camera is at the next area's (0, 0) |

A south door whose entrance span starts 6 cells left of the exit span sets the next area 48 px right and
128 px down. The camera slides 128 px down and stays where it was across, so in the next area's pixels it
is at (−48, 0): the next area's left edge is 48 px in from the left of the screen, and following goes on
from there. With the layout's `scrollAligns`, and the next area at least a view wide, the camera also
moves the 48 px across, to (0, 0). An area narrower than the view lands where the opening lines it up
either way.

## A fade's landing

| The entrance | Where the box lands |
|---|---|
| a spot | centered on the spot's cells: a 10 × 8 box onto a 16 × 8 spot at (40, 32) lands at (43, 32) |
| a gap in a wall | one cell in from that wall, centered along the span: through a west door at rows 6–9 of an 8 px grid, a 10 × 8 box lands at (8, 60) |

The camera is placed by the law for the landing, and the next area is current from the switch.

## A seam in numbers

A 20-cell-wide hall whose whole north wall (cells 1–18) is open to a 30-cell-wide treasury (cells 6–23
of its south wall), 16 cells tall each, 8 px cells: the treasury's top-left is (−40, −128) in the hall's
pixels.

| The box | What happens |
|---|---|
| walks up the hall | the camera follows past the wall into the treasury: the law's rectangle reaches across the seam |
| its center passes y < 0 | `move` is (40, 128), the camera's position changes by the same, `entered` is the treasury, and every layer keeps its scroll |
| crossed 40 px left of the hall's middle | the camera stays where the hall had it: in the treasury's pixels it is at x = 40, and the treasury's own place for the box is x = 0; it comes there only as the box walks left, a step a tick |

## `Step`

```cpp
struct Step {
    retropp::Vec2i move{};
    std::optional<Place> entered{};
};
```

What one tick of following asks of the thing followed.

```cpp
const WorldKit::Step step = camera.follow(world, hero.box());
hero.moveBy(step.move);
if (step.entered) {
    spawnAreaThings(*step.entered);
}
```

`spawnAreaThings` is your function.

| Field | Meaning |
|---|---|
| `move` | how far to move the thing this tick: zero while it moves on its own; the carry of a scroll; the jump of a fade; the change into the next area's pixels at a seam or a scroll's end |
| `entered` | the place entered, on the tick the camera's area changes; empty otherwise |

## `Shown`

```cpp
struct Shown {
    int layout = 0;
    int area = 0;
    retropp::LayerScroll scroll{};
    int position = 0;
    int count = 1;
};
```

An area on screen, one entry of [`shown`](#shown).

| Field | Meaning |
|---|---|
| `layout`, `area` | which area |
| `scroll` | the scroll a layer of this area's pixels takes: the current area's is `camera.scroll(world)`; another area's is that less the offset the area sits at, through the chain of seams that reaches it |
| `position` | its place in the list: the current area's is 0 |
| `count` | how many areas the list holds |

`position` and `count` set the depths the area's layers are drawn at
([drawing.md](drawing.md#how-the-layers-stack)). `Camera::shown` fills in all five; a `Shown` written by
hand with the last two left at their defaults is an area alone on screen:

```cpp
const std::int32_t alone = WorldKit::ActorZ(world, WorldKit::Shown{.layout = 0, .area = 1}, "actors");   // the declared depth
```

## `ActorZ`, `LayerZ` by `Shown`

```cpp
template <std::same_as<Shown> AreaOnScreen>
std::int32_t ActorZ(const World& world, const AreaOnScreen& shown, std::string_view slot);

template <std::same_as<Shown> AreaOnScreen>
std::int32_t LayerZ(const World& world, const AreaOnScreen& shown, std::string_view name);
```

The depth an actor slot, or a layer of the area such as a [reserved layer](areas.md#reservedlayer), is
drawn at in the area `shown`. Call them when you build a layer of your own for an area on screen, with the
`Shown` you are building it for.

```cpp
for (const WorldKit::Shown& shown : camera.shown(world)) {
    frame.layers.push_back(LayerKit::SpriteLayer("rain:" + std::to_string(shown.layout) + ":" + std::to_string(shown.area),
                                                 WorldKit::LayerZ(world, shown, "rain"), {Rain(state)},
                                                 {.scroll = shown.scroll, .regions = WorldKit::ViewStencil(view)}));
}
```

`Rain` is your component, `state` your game state, and `view` your `CameraKit::View`.

| On screen | A layer declared at depth `d` is drawn at |
|---|---|
| its area alone | `d` |
| its area at `position` k of `count` S areas | `d × S + k` |

- **The template parameter is exactly `Shown`.** A braced place, `{.layout = 0, .area = 1}`, picks the
  forms in [areas.md](areas.md#actorz), which return the declared depth.
- **The depth changes as neighbors come into and leave view.** Build the layer each frame from the
  `Shown` of that frame.

Both throw `std::out_of_range`, naming the layout, the area, and the slot or layer, when the name is
missing from the area's slots or layers.

## `AreaSolids`

```cpp
struct AreaSolids {
    const World* world = nullptr;
    int layout = 0;
    int area = 0;

    bool solidAt(retropp::Vec2i pixel) const noexcept;
    bool solidBox(retropp::IntRect box) const noexcept;
};
```

The solid query for one area, in that area's pixels. `camera.solids(world)` builds one; hand it to
whatever moves.

```cpp
const WorldKit::AreaSolids solids = camera.solids(world);
if (!solids.solidBox(next)) {
    hero.moveTo(next);
}
```

`next` is the `retropp::IntRect` the hero's box would occupy after a step.

| Pixel or cell | Solid |
|---|---|
| a cell of the map whose value is the layout's `open` | open |
| any other cell of the map | solid |
| off the map, straight out through an edge opening's span that leads through a scroll or a fade | open, as far out as anything goes, so the thing followed crosses the edge |
| off the map, straight out through a seam's span | the next area's own cells, read from its collision map where it is attached; solid beyond that area's edge |
| off the map anywhere else: past a wall, past an opening that leads nowhere, past a corner | solid |

| Member | Returns |
|---|---|
| `solidAt(pixel)` | whether `pixel` is in a solid cell; pixels map to cells by `cellSize`, rounding toward negative infinity |
| `solidBox(box)` | whether any pixel of `box` is in a solid cell; an empty box is open |

- **It has the `solidBox(retropp::IntRect)` member a movement module's solid query is,** so it is handed
  to such a module as it is.
- **The world outlives it.** It is small; build one per call.
