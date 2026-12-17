# Drawing

How the world and its actors reach the screen: the layers of the areas in view, the three ways to draw
actors, how the layers stack, what an actor shows, sprite keys, strikes and flicker, and the reference for
`world_layers.h`, `look.h`, and `sprites.h`.

```cpp
#include "WorldKit/world_layers.h"   // AreaLayerKey, ActorsKey, TopZ, ViewStencil, WorldLayers, Actors, Fade
#include "ActorKit/look.h"           // Look, lookOf, LookRule, Looks
#include "ActorKit/sprites.h"        // Sprites
```

`world_layers.h` and `scene.h` are the WorldKit headers that build draw types, and `sprites.h` the
ActorKit header; a game's simulation includes the rest.

## Contents

- [Overview](#overview)
- [Three ways to draw actors](#three-ways-to-draw-actors)
- [How the layers stack](#how-the-layers-stack)
- [What an actor shows](#what-an-actor-shows)
- [Slots](#slots)
- [Depth within a slot](#depth-within-a-slot)
- [Keys](#keys)
- [Fresh keys](#fresh-keys)
- [Strikes and flicker](#strikes-and-flicker)
- [`WorldLayers`](#worldlayers)
- [`Actors`](#actors)
- [`Fade`](#fade)
- [`TopZ`](#topz)
- [`AreaLayerKey`, `ActorsKey`](#arealayerkey-actorskey)
- [`ViewStencil`](#viewstencil)
- [`Look`, `lookOf`](#look-lookof)
- [`LookRule`, `Looks`](#lookrule-looks)
- [`Sprites`](#sprites)
- [Cost](#cost)

## Overview

A frame built by hand: the world's map layers, one layer for each area on screen and each slot over the
sprites ActorKit reports, the fade, and a HUD above the whole world.

```cpp
frame.layers = WorldKit::WorldLayers(state.camera, world);
for (const WorldKit::Shown& shown : state.camera.shown(world)) {
    const WorldKit::Place place{.layout = shown.layout, .area = shown.area};
    frame.layers.push_back(
        AreaSlot(world, shown, "underfoot", ActorKit::Sprites(state.actors, config, place, "underfoot", state)));
    frame.layers.push_back(
        AreaSlot(world, shown, "actors", ActorKit::Sprites(state.actors, config, place, "actors", state)));
}
frame.layers.push_back(LayerKit::SpriteLayer("hud", WorldKit::TopZ(world) + 1, {Hud(state)}));
frame.regions = WorldKit::Fade(state.camera, world);
renderer.renderFrame(frame);
```

| Name | What it is in your program |
|---|---|
| `world` | your validated `WorldKit::World`, whose areas have the actor slots `"underfoot"` and `"actors"` |
| `state` | your game state, with `camera`, a `WorldKit::Camera`, and `actors`, an `ActorKit::Actors` |
| `config` | your `ActorKit::Config` |
| `AreaSlot` | your component: one area's sprites at one slot on a layer of their own ([below](#three-ways-to-draw-actors), whole) |
| `Hud` | your component returning the HUD's `LayerKit::Sprites` |
| `frame`, `renderer` | your `retropp::FrameDrawState` and `retropp::Renderer` |

A game that runs its world as a [scene](scene.md) makes two calls in place of all of that:

```cpp
frame.layers = state.scene.layers(state);
frame.layers.push_back(LayerKit::SpriteLayer("hud", WorldKit::TopZ(world) + 1, {Hud(state)}));
frame.regions = state.scene.fade();
```

`state.scene` is your `WorldKit::Scene`. [getting-started.md](getting-started.md#9-drawing-it) has the
castle's frame, [farm.md](farm.md#11-drawing-it) the farm's, which changes a slot's sprites with `dress`,
and [gym.md](gym.md#10-drawing-it) the gym's, which adds gloves and drops flickering fighters with it.

## Three ways to draw actors

Each is a sprite layer in the current layout's view, scrolled so a sprite placed in an area's pixels lands
on that area's map. They differ in what one layer holds.

| Way | One layer holds | Its key | Use it for |
|---|---|---|---|
| [`WorldKit::Actors`](#actors) | sprites in the current area's pixels, at the current area's slot | `ActorsKey(slot)`, one key across every area | a thing carried with the camera and drawn by a component of your own: a game's player, whose position changes areas as the camera does |
| a layer per area on screen, at `ActorZ(world, shown, slot)` | one area's sprites, in that area's pixels, with that area's scroll | one per area, yours | an area's inhabitants, drawn by hand from `ActorKit::Sprites` or your own list: a neighbor across a seam is drawn on its map before the camera crosses, and the area scrolling in brings its sprites with it |
| the scene's [`layers`](scene.md#drawing) | the sprites of every area on screen at one slot name, moved into the current area's pixels | `SceneLayerKey(slot)`, one key across every area | actors run by a `Scene`: the actors on both sides of a seam sort by their feet together, and each keeps its key through a seam or a scroll |

The layer per area is a component of a few lines of your own:

```cpp
retropp::DrawLayer AreaSlot(const WorldKit::World& world, const WorldKit::Shown& shown, std::string_view slot,
                            LayerKit::Sprites sprites) {
    const std::string key =
        "inhabitants:" + std::to_string(shown.layout) + ":" + std::to_string(shown.area) + ":" + std::string(slot);
    const CameraKit::View& view = world.layouts[static_cast<std::size_t>(shown.layout)].view;
    return LayerKit::SpriteLayer(key, WorldKit::ActorZ(world, shown, slot), {std::move(sprites)},
                                 {.scroll = shown.scroll, .regions = WorldKit::ViewStencil(view)});
}
```

The key names the area and the slot after a prefix of your own, `"inhabitants:"` here. The frame calls
it for every area `camera.shown(world)` lists, as the overview does.

| Situation | A layer per area | `WorldKit::Actors` |
|---|---|---|
| the screen scrolls into the next area | that area's sprites scroll in with its map | the layer takes the next area's slot and scroll on the scroll's last tick |
| a neighbor across a seam is in view | its sprites are drawn on its map | the layer holds the current area's sprites alone |
| the current area changes | every layer keeps its own scroll, so every sprite stays where it is on screen | the layer's scroll changes by the offset between the areas, and the engine eases a layer's scroll, so a sprite drawn on it comes into place over the following ticks; a sprite that changes area with the camera is given a fresh key for that tick ([Fresh keys](#fresh-keys)) |

- **A sprite that changes area changes layer** when each area has its own. The engine matches a sprite by
  its key across every layer of the frame and eases it from where the key was on the tick before, so an
  actor that moves into another area is reported fresh on that tick. The scene does this for its actors.
- **A slot needs a call.** An actor whose slot your frame leaves out is live and undrawn.
- **Sprites of your own share the layer:** add them to the list you hand `AreaSlot`, in that area's pixels.
- **`ActorZ` throws `std::out_of_range`** for an area that lacks the slot, so give every area the slots you
  draw, or draw a slot only where the area has it.

## How the layers stack

Depth is the engine's z axis: a layer with a higher `z` is drawn over one with a lower `z`. An area's map
layers, its reserved layers, and its actor slots are all on that axis, so one area says:

| Depth | What | Kind |
|---|---|---|
| 0 | the ground | map layer |
| 5 | a path, under the player's feet | map layer |
| 10 | the player and the area's inhabitants | actor slot `"actors"` |
| 15 | a canopy or a roof, over their heads | map layer |

A see-through cell — everywhere but the path on the path's layer, the gaps between the canopy's leaves —
is one drawn through a slot of the sheet whose pixels are all transparent indices, so the layers below
show through it ([areas.md](areas.md#maplayer)).

An area alone on screen is drawn at the depths the game declared. With more areas on screen — across a
seam, during a scroll — every layer at a lower declared depth is drawn under every layer at a higher one,
across all of them, and two areas' layers at one declared depth take the order of
`camera.shown(world)`: with S areas on screen, a layer declared at `d` in the area at position k is drawn
at `d × S + k`. The current area is at position 0, so at one declared depth its layer is drawn under the
next-listed area's. Keys and scrolls stay as they are.

The depths above, with the area alone and then with a second area of a ground and an `"actors"` slot
scrolling in:

| Layer | Declared | The area alone | The area (0) and the second (1) |
|---|---|---|---|
| the area's ground | 0 | 0 | 0 |
| the second's ground | 0 | — | 1 |
| the area's path | 5 | 5 | 10 |
| the area's `"actors"` | 10 | 10 | 20 |
| the second's `"actors"` | 10 | — | 21 |
| the area's canopy | 15 | 15 | 30 |

Every layer of a frame has a depth of its own, and the declared depths can be consecutive numbers. The
depths change when a neighbor comes into or leaves view and when the current area changes; the order of
every lower declared depth under every higher one holds, and so do every layer's key and scroll.

- **Two actors at one slot in two areas on screen, each on its own area's layer,** are ordered by their
  areas: the current area's under the other's. The scene puts both on one layer, where they sort by their
  feet ([scene.md](scene.md#drawing)).
- **Whatever is drawn over the whole world** — effects, a HUD — takes a depth above [`TopZ`](#topz).

## What an actor shows

Each frame an actor shows one of three things:

| The actor has | It shows |
|---|---|
| a look whose condition holds | the first such look in its `look` list |
| a mover, and every look's condition false or an empty `look` | its mover's current frame |
| an empty `mover`, and every look's condition false or an empty `look` | The actor is live, and `Sprites` leaves it out. |

```cpp
// Asleep, the dog shows its sleeping look. Awake, it shows its walker's frame.
const ActorKit::Actor dog{.slot = "actors", .solid = true,
                          .ownValues = {{Awake, false}, {Heading, retropp::Dir::None}},
                          .look = {{!Awake, dogAsleep}},
                          .mover = ActorKit::movedBy<TopDownMovement::Walker>(dogWalk, Heading)};
```

`Awake` and `Heading` are values the dog owns, `dogAsleep` is an `ActorKit::Look`, and `dogWalk` a
`TopDownMovement::WalkerConfig`.

- **Conditions are read on the frame the actor is drawn.** A condition reads the actor's own values,
  ActorKit's six, and your game's, like any expression of the actor's.
- **Order matters.** The first look that holds is shown. Put an unconditional look last, as the default.
- **A look can be mirrored:** `Look::flipX` and `Look::flipY` flip the art.
- **An actor with a box, scripts, and an empty look is an area that reacts:** a tripwire, a zone that
  starts a script when the hero walks in.
- **One sprite per actor.** For a shadow or a carried item, add sprites of your own to the same layer,
  placed from `Actors::position` ([actors.md](actors.md#actors)).

## Slots

`Actor::slot` names the actor slot of its area the actor is reported under. In a WorldKit world each
area lists its actor slots, each with a name and a depth ([areas.md](areas.md#actorslot)):

```cpp
.actorSlots = {{.name = "underfoot", .z = 5}, {.name = "actors", .z = 10}},
```

| Slot | Typical actors |
|---|---|
| `"actors"` | everything that walks, and what stands among it: the hero, enemies, chests, gates |
| `"underfoot"` | what is drawn under their feet: plates, puddles, rugs |
| a slot above a canopy layer | what flies over it |

`Sprites` answers for any slot name; the depth is the world's, read through `ActorZ`.

## Depth within a slot

Depth has two levels.

| Level | Decided by |
|---|---|
| between slots, and against the map's layers | the slot's `z` in your world ([How the layers stack](#how-the-layers-stack)) |
| within one slot | each sprite's own `z`: the bottom of the actor's box |

Within a slot, an actor lower on the screen has a higher `z` and draws in front of one above it.

| Actor | Position | Sprite `z` |
|---|---|---|
| a box `{.x = 2, .y = 10, .width = 12, .height = 6}` | (40, 50) | 66: 50 plus the box's bottom edge, 16 |
| an empty box, showing a look 16 pixels tall | (60, 30) | 46: 30 plus the look's height |
| a mover with a collision box `{.x = 2, .y = 8, .width = 12, .height = 8}` | (40, 40) | 56: 40 plus 16 |

- **Set the box at the actor's feet.** A tall actor then sorts by where it stands, and a walker passing
  behind it is drawn behind it.
- **To keep one thing always under or over another,** give them different slots.

## Keys

Every sprite `Sprites` returns has a key:

```
actor:<set>:<id>
```

| Part | What it is |
|---|---|
| `<set>` | a number the `Actors` value took when it was constructed, 1 and up in construction order |
| `<id>` | the actor's `Id` |

The engine matches sprites between ticks by key and eases a sprite's position from one tick to the next
(the engine's `docs/guide/sprites.md`, "Identity — `key`").

```cpp
LayerKit::Sprites sprites = ActorKit::Sprites(state.actors, config, here, "actors", state);
for (retropp::Sprite& sprite : sprites) {
    if (sprite.key.value == state.actors.key(hero)) {
        sprite.alpha = 0.5f;   // the hero, half see-through
    }
}
```

`here` is a `WorldKit::Place` and `hero` the hero's `ActorKit::Id`.

- **A key belongs to one actor for its whole life.** Ids are handed out once.
- **Keys from different sets differ.** Two `Actors` values both have an actor 1, and their keys differ in
  `<set>`.
- **A copy of an `Actors` value keeps its number,** so a loaded state's actors have the keys they were
  saved with.
- **`Actors::key(id)`** returns the key an actor's sprite has now. Use it to find one actor's sprite in
  the list `Sprites` returned.
- **Keep the `actor:` prefix for ActorKit's sprites,** and key your own sprites differently.

## Fresh keys

When an actor jumps from one place to another, the engine eases its sprite across the screen, because the
key is the same on both ticks. Call `fresh` to show the actor at its new position at once:

```cpp
ActorKit::tick(state.actors, config, state.camera, input, state);

if (state.warping) {
    state.actors.moveTo(hero, {.layout = 0, .area = 2}, {40, 96});
    state.actors.fresh(hero);
}
```

`state.warping` is a `bool` of yours and `input` your input value. `fresh(id)` reports the actor fresh for
this tick. While it is reported and the actor has moved since the last frame showed it, the actor's sprite
goes out under a throwaway key, which the engine mounts as a new sprite, in place.

| Tick | Your code | The sprite's key |
|---|---|---|
| 1 | `tick` alone | `actor:3:1` |
| 2 | `tick`, then `moveTo`, and `fresh` | `actor:3:1:a` |
| 3 | `tick`, then `moveTo`, and `fresh` again | `actor:3:1:b` |
| 4 | `tick`, then `fresh`, the actor standing where it was | `actor:3:1:b` |
| 5 | `tick` alone | `actor:3:1` |

Here the set's number is 3 and the actor's id is 1.

- **Call `fresh` after `tick`,** on each tick you want it. The report lasts until the next `tick` begins.
- **Two throwaway keys alternate,** so two fresh moves in a row each mount a new sprite.
- **The actor's own key comes back** on the first tick you leave `fresh` out.
- **For an actor that should always appear at once,** call `fresh` for it on every tick.
- **The scene calls `fresh` for you** on the ticks an actor jumps: through a fade, back from hiding, and
  when the camera is put onto the followed actor ([scene.md](scene.md#drawing)).

## Strikes and flicker

A weapon out during a move and an actor flickering while it is invincible are your components, drawn
from what CombatKit's fighters report ([combat-kit.md](combat-kit.md#fighters)). On the scene, one `dress`
function does both, on the sprites of the slot the fighters stand at:

```cpp
LayerKit::Sprites Fought(const State& state, LayerKit::Sprites sprites) {
    const CombatKit::Fighters& fighters = state.scene.fighters();
    const ActorKit::Actors& actors = state.scene.actors();
    if (!fighters.has(hero)) {
        return sprites;   // a frame drawn before the hero's first tick
    }
    // The flicker: the hero's sprite dropped on ticks 4–7, 12–15, … of its invincibility.
    if (const std::optional<CombatKit::Elapsed> out = fighters.invincible(hero); out && (out->elapsed / 4) % 2 == 1) {
        const std::string key = actors.key(hero);
        std::erase_if(sprites, [&](const retropp::Sprite& sprite) { return sprite.key.value == key; });
    }
    // The blade: on its strike's box while the move is in its active ticks.
    if (const std::optional<CombatKit::Playing> move = fighters.active(hero);
        move && move->phase == CombatKit::Phase::Active) {
        const retropp::Vec2i at = actors.position(hero);
        const retropp::IntRect reach = CombatKit::faced(bladeReach, actors.facing(hero));
        sprites.push_back(retropp::Sprite{.key = "blade",
                                          .x = at.x + reach.x,
                                          .y = at.y + reach.y,
                                          .z = at.y + 16,
                                          .size = {.width = reach.width, .height = reach.height},
                                          .atlas = bladeSheet.atlasId,
                                          .tile = bladeSheet[0].tile,
                                          .palette = bladePalette});
    }
    return sprites;
}
```

```cpp
frame.layers = state.scene.layers(state, [&](WorldKit::Place, std::string_view slot, LayerKit::Sprites sprites) {
    return slot == "actors" ? Fought(state, std::move(sprites)) : sprites;
});
```

| Name | What it is in your program |
|---|---|
| `hero` | the hero's `ActorKit::Id` |
| `bladeReach` | the strike's `CombatKit::Faced` |
| `bladeSheet`, `bladePalette` | a `retropp::AtlasManifest` holding the blade, and its `retropp::PaletteId` |

| What you draw | Read | When |
|---|---|---|
| a weapon | `fighters.active(id)`, its `phase` | while it is `Phase::Active`, or through the whole move for a wind-up and a follow-through |
| a flicker | `fighters.invincible(id)`, its `elapsed` | while it holds; drop the sprite on every other few ticks |
| a hit effect | `fighters.contacts()` | on the tick of the contact, at the struck's box |
| a stunned look | `fighters.stunned(id)` | while it holds |

- **The sprite you add sorts by its `z`** among the slot's: the hero's sprite's `z` is the bottom of its
  collision box, so a `z` past it draws in front, and one before it behind.
- **Key each sprite you add by what it is,** `"blade"`, so it keeps its key from frame to frame
  ([Keys](#keys)).
- **`has` before the other calls.** An actor's row is made on its first tick, and `active` and
  `invincible` throw for an actor whose row is still to be made, as in a frame drawn before that tick.
- [gym.md](gym.md#10-drawing-it) draws two fighters' gloves and flicker this way.

## `WorldLayers`

```cpp
LayerKit::Layers WorldLayers(const Camera& camera, const World& world);
```

One tile layer for each map layer of each area the camera shows: the current area, each area reached
through seams that is in view (as many seams away as the layout's `seamDepth` allows), and during a scroll
the next area. Call it once a frame; it is the first thing in the frame's layers.

```cpp
frame.layers = WorldKit::WorldLayers(state.camera, world);
```

| Of each tile layer | It is |
|---|---|
| the key | `AreaLayerKey(layout, area, name)` |
| the depth | the map layer's declared `z`, spread among the areas on screen ([How the layers stack](#how-the-layers-stack)) |
| the cells | the layer's map assembled through its art (`retropp::assembleTilemap`), the map's size in tiles, `TileWrap::Blank`, so the map renders once and ends at its edge |
| the scroll | the camera's for that area, `Shown::scroll` |
| the regions | `ViewStencil(view)` for the current layout's view |

- **A [reserved layer](areas.md#reservedlayer) is yours to build;** `WorldLayers` skips it.
- **The layers come area by area** in the order the camera shows them, each area's in the order it lists
  them; the engine draws them by depth.
- **Each layer's cells are kept under its key until the next frame,** through `LayerKit::TileLayer`.

Throws `std::out_of_range` when a map holds a value missing from its layer's art.

## `Actors`

```cpp
retropp::DrawLayer Actors(const Camera& camera, const World& world, std::string_view slot,
                          std::initializer_list<LayerKit::Sprites> children,
                          LayerKit::LayerOptions options = {});
```

The sprites `children` on one sprite layer at the current area's actor slot named `slot`, through
`LayerKit::SpriteLayer`. Call it for sprites placed in the current area's pixels: the first of the
[three ways](#three-ways-to-draw-actors).

```cpp
frame.layers.push_back(WorldKit::Actors(state.camera, world, "actors", {Player(state), Enemies(state)}));
```

`Player` and `Enemies` are your components returning `LayerKit::Sprites`.

| Of the layer | It is |
|---|---|
| the key | `ActorsKey(slot)`: one key across every area |
| the depth | `ActorZ(world, camera.shown(world).front(), slot)`: the current area's slot, spread among the areas on screen |
| the scroll | `camera.scroll(world)`, whatever `options` holds |
| the regions | the regions in `options`, then `ViewStencil(view)` for the current layout's view |
| every other option | `options`'s, passed onto the layer |
| the children | drawn in list order; a sprite's own `z` orders it within the layer first |

- **During a scroll the layer keeps the old area's slot and scroll** until the scroll's last tick, when the
  thing carried and the camera change areas together. Across a seam both change on the crossing tick.
- **Its scroll changes with the current area,** so a sprite drawn on it eases into place over the ticks
  after an area change; a sprite that jumps with the camera is given a fresh key for that tick.

Throws `std::out_of_range` when `slot` is missing from the current area's slots.

## `Fade`

```cpp
LayerKit::Regions Fade(const Camera& camera, const World& world);
```

The fade over the whole screen while one runs: one `retropp::Region` keyed `"world:fade"`, a rectangle
over the active viewport, with a `ColorFill` of the current layout's `fadeColor` at the camera's
[`fade`](camera.md#fade) opacity. Put it on the frame, so it covers every layer:

```cpp
frame.regions = WorldKit::Fade(state.camera, world);
```

| While | It returns |
|---|---|
| a fade runs | one region, its `alpha` the camera's `fade(world)` |
| anything else | an empty list |

- **A game with frame regions of its own appends** the returned list to them.

## `TopZ`

```cpp
std::int32_t TopZ(const World& world);
```

The highest depth any layer of the world is drawn at, whatever is on screen. A layer drawn over the whole
world — an effect, the HUD — takes a depth above it:

```cpp
inline std::int32_t HudZ(const WorldKit::World& world) { return WorldKit::TopZ(world) + 1; }
```

It is worked out over every map layer, reserved layer, and actor slot of every area, with N the number of
areas in the world:

| A layer declared at `z` | Drawn at most at |
|---|---|
| `z` of 0 or more | `z × N + N − 1`: every area of the world on screen, and this one last |
| `z` below 0 | `z`: its area alone on screen |

So a world of 17 areas whose highest depth is 15 has a top of 271.

- **It is a property of the world:** the areas on screen change from frame to frame, and the top stays
  the same, so a depth above the world is chosen once.
- **For an empty world it is the lowest `std::int32_t`.**

## `AreaLayerKey`, `ActorsKey`

```cpp
std::string AreaLayerKey(int layout, int area, std::string_view layer);   // "area:<layout>:<area>:<layer>"
std::string ActorsKey(std::string_view slot);                             // "actors:<slot>"
```

The key of a map layer's tile layer, and of the sprite layer `Actors` draws at a slot. Read them to find a
layer in the frame, or to keep your own keys apart from them.

```cpp
const std::string ground = WorldKit::AreaLayerKey(Layout::Overworld, Area::Meadow, "ground");   // "area:0:0:ground"
const std::string actors = WorldKit::ActorsKey("actors");                                        // "actors:actors"
```

- **The same layer keeps the same key from frame to frame,** so the engine eases its scroll as the camera
  moves.
- **`ActorsKey` carries the slot's name alone,** so the layer keeps its key as the camera goes from area to
  area.
- **A layer of your own takes a key of its own.** A [`Scene`](scene.md#drawing) keys its layer for each
  slot with [`SceneLayerKey`](scene.md#scenelayerkey), `"scene:<slot>"`.

## `ViewStencil`

```cpp
LayerKit::Regions ViewStencil(const CameraKit::View& view);
```

The regions that keep a layer inside `view`: one `retropp::stencil` whose shape is the view's rectangle on
the screen, with everything outside it see-through. `WorldLayers` puts it on every map layer and `Actors`
on its sprite layer; put it on a layer of your own in the world's pixels, so that layer stops at the view's
edge as the world does.

```cpp
frame.layers.push_back(LayerKit::SpriteLayer("rain", rainZ, {Rain(state)},
                                             {.scroll = state.camera.scroll(world), .regions = WorldKit::ViewStencil(view)}));
```

`Rain` is your component, `rainZ` its depth, and `view` your `CameraKit::View`.

## `Look`, `lookOf`

```cpp
struct Look {
    retropp::AssetDimensions size{};
    retropp::AtlasId atlas{};
    std::uint16_t tile = 0;
    retropp::PaletteId palette{};
    bool flipX = false;
    bool flipY = false;

    constexpr bool operator==(const Look&) const noexcept = default;
};

Look lookOf(const retropp::AtlasManifest& sheet, std::size_t slot, retropp::PaletteId palette);
```

The art an actor shows. Its fields are the fields of the same names on a `retropp::Sprite`: which art,
through which palette, and how it is flipped. `lookOf` makes the look of one slot of a sheet; call it once
per look, after the sheet is loaded.

```cpp
const ActorKit::Look arrowRight = ActorKit::lookOf(sheet, kArrow, arrowPalette);

ActorKit::Look arrowLeft = arrowRight;
arrowLeft.flipX = true;
```

`sheet` is the `retropp::AtlasManifest` the renderer returned for your sheet, `kArrow` a slot number on
it, and `arrowPalette` a `retropp::PaletteId`.

| `lookOf` argument | What it is |
|---|---|
| `sheet` | the manifest the renderer returned when it loaded the sheet |
| `slot` | the slot's number on the sheet, in the order the sheet was read |
| `palette` | the palette the look is drawn through |

- **The look takes its `size` and `tile` from the slot,** so sheets with slots of any size work.
- **One sheet through two palettes gives two looks:** call `lookOf` once for each palette.
- **A test can fill in a `Look` by hand,** with any `atlas` and `tile` ([testing.md](testing.md)).

`lookOf` throws `std::out_of_range` for a slot past the sheet's last.

## `LookRule`, `Looks`

```cpp
struct LookRule {
    ScriptKit::Expr<bool> when = true;
    Look look{};

    LookRule(Look shown);
    LookRule(ScriptKit::Expr<bool> condition, Look shown);
};

class Looks {
public:
    Looks() = default;
    Looks(Look look);
    Looks(std::initializer_list<LookRule> rules);

    const std::vector<LookRule>& rules() const noexcept;
    bool empty() const noexcept;
};
```

`Looks` is the type of `Actor::look`: a list of rules, each a look and the condition it is shown under.
You write one look, or braces.

```cpp
const ActorKit::Actor gate{.slot = "actors", .box = {.x = 0, .y = 0, .width = 8, .height = 16},
                           .solid = !GateOpen,
                           .look = {{GateOpen, gateOpen}, {gateShut}}};
```

`GateOpen` is a `ScriptKit::Value<bool>` and `gateOpen` and `gateShut` are `ActorKit::Look`s.

| Written as | The actor shows |
|---|---|
| `.look = eggLook` | `eggLook`, always |
| `.look = {{GateOpen, gateOpen}, {gateShut}}` | `gateOpen` while `GateOpen` holds, and `gateShut` the rest of the time |
| `.look = {{!Awake, dogAsleep}}` | `dogAsleep` while `Awake` is false, and its mover's frame while it is true |
| `.look = {{Health <= 1, slimeHurt}, {Angry, slimeRed}, {slimePlain}}` | the first of the three whose condition holds |
| `look` left out | its mover's frame |

- **A rule written as a look alone,** `{gateShut}`, always holds.
- **A condition is any `ScriptKit::Expr<bool>`:** a `Value<bool>`, `!Awake`, `Health <= 1`,
  `Angry && !Asleep`.
- **`rules()` and `empty()`** are what `Sprites` reads.

## `Sprites`

```cpp
template <class State>
LayerKit::Sprites Sprites(const Actors& actors, const Config& config, WorldKit::Place place,
                          std::string_view slot, const State& state);
```

One sprite for each live actor in `place` whose `slot` is `slot` and that has something to show, in spawn
order. `LayerKit::Sprites` is a `std::vector<retropp::Sprite>`. Call it every frame, once for each area
on screen and each slot you draw.

```cpp
for (const WorldKit::Shown& shown : state.camera.shown(world)) {
    const WorldKit::Place place{.layout = shown.layout, .area = shown.area};
    frame.layers.push_back(
        AreaSlot(world, shown, "actors", ActorKit::Sprites(state.actors, config, place, "actors", state)));
}
```

| Sprite field | Value |
|---|---|
| `key` | `Actors::key(id)` ([Keys](#keys)) |
| `x`, `y` | the actor's position, in its area's pixels |
| `z` | `y` plus the bottom edge of the actor's box; with an empty box, `y` plus the height of what it shows |
| `size`, `atlas`, `tile`, `palette` | from the look shown, or from the mover's frame |
| `flipX`, `flipY` | from the look shown; `false` for a mover's frame |
| every other field | the engine's default |

- **`state` is read through your bindings,** for the looks' conditions. `Sprites` only reads.
- **An actor spawned this tick is reported at once.**
- **A frozen actor is reported like any other,** where it stands, with the first look whose condition
  holds on that frame.
- **A hidden actor is outside every area,** so every call leaves it out.
- **The position is in the area's pixels.** Draw the sprites on a layer with that area's scroll, one layer
  for each area, or hand them to the scene, which moves them into the current area's pixels.
- **A mover's frame resolves its art through the renderer** that loaded the sheet. A look carries its art
  already. So an actor shown by looks alone needs only the engine library, and one shown by its mover's
  frame needs a renderer ([testing.md](testing.md)).

| Throws | When |
|---|---|
| `std::out_of_range` | a look's condition reads a value outside the actor's own, ActorKit's six, and your bindings |
| `std::logic_error` | `config.bindings` is written for another type than `State` |
| what the mover's `frame` throws | a `TopDownMovement` walker throws `std::logic_error` when the walk animation for its direction is empty |

## Cost

Each of these is worked out on every call, so make each call once a frame and keep what it returns.

| Call | Each call |
|---|---|
| `WorldLayers` | assembles every map layer of every area on screen through its art (`retropp::assembleTilemap`), and walks the seams for the areas on screen |
| `camera.shown` | walks the chain of seams from the current area |
| `Actors` | builds the view's stencil and calls `camera.shown` |
| `ActorKit::Sprites` | visits every actor of the set, and evaluates the looks' conditions of those in the place at the slot |
| `scene.layers` | `WorldLayers`, `camera.shown`, and `ActorKit::Sprites` for each area on screen and each of its slots |
