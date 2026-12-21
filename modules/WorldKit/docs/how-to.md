# How-to

Recipes for the tasks a game meets once it has more than one area and things living in them: the world,
layers and depth, movement by hand, the scene, switches, values, and scripts, sets of actors, and combat.
Each recipe is independent.

The snippets use these names from your game:

| Name | What it is |
|---|---|
| `world` | your validated `WorldKit::World` |
| `camera` | your `WorldKit::Camera`, for a game that drives it by hand |
| `state` | your game state: with `actors`, an `ActorKit::Actors`, and `camera`, a `WorldKit::Camera`, by hand; with `scene`, a `WorldKit::Scene`, for the scene's recipes |
| `config` | your `ActorKit::Config` |
| `input` | the tick's `Input`, your own struct |
| `frame` | your `retropp::FrameDrawState` |
| `hero` | the hero's `ActorKit::Id` |
| `Action` | your enum of input actions |
| `Layout`, `Area`, `Room` | your enums of layout and area numbers |
| `Cell` | your enum of collision-map values, with `Open` |
| names ending in `Look` | `ActorKit::Look`s |
| names ending in `Walk` | `TopDownMovement::WalkerConfig`s |
| names ending in `Art` | `retropp::TileCatalog`s |

## Contents

The world

- [Scroll between the screens of a side-scroller](#scroll-between-the-screens-of-a-side-scroller)
- [Make a one-way drop](#make-a-one-way-drop)
- [Shut a door](#shut-a-door)
- [Draw areas with different art](#draw-areas-with-different-art)
- [Lead into another layout](#lead-into-another-layout)
- [Join two maps seamlessly](#join-two-maps-seamlessly)
- [Change the fade's look and the scroll's pace](#change-the-fades-look-and-the-scrolls-pace)
- [Use a camera law of your own](#use-a-camera-law-of-your-own)
- [Keep part of the screen for something else](#keep-part-of-the-screen-for-something-else)

Layers and depth

- [Draw a layer over the player](#draw-a-layer-over-the-player)
- [Draw things at more than one depth](#draw-things-at-more-than-one-depth)
- [Draw a layer of your own among the world's](#draw-a-layer-of-your-own-among-the-worlds)
- [Put things of your own in an area](#put-things-of-your-own-in-an-area)

Movement by hand

- [Plug in a movement module](#plug-in-a-movement-module)
- [Make the player an actor](#make-the-player-an-actor)
- [Follow the player with the camera](#follow-the-player-with-the-camera)
- [Warp an actor](#warp-an-actor)
- [Send an actor to another area](#send-an-actor-to-another-area)
- [Knock an actor back](#knock-an-actor-back)
- [Hold an actor still while its scripts run](#hold-an-actor-still-while-its-scripts-run)

The scene

- [Run the world with the scene](#run-the-world-with-the-scene)
- [Put an actor in the world](#put-an-actor-in-the-world)
- [Let an actor roam beyond its area](#let-an-actor-roam-beyond-its-area)
- [Despawn or hide an actor at the edge of its reach](#despawn-or-hide-an-actor-at-the-edge-of-its-reach)
- [Freeze actors that are off screen](#freeze-actors-that-are-off-screen)
- [Change a slot's sprites on their way to the screen](#change-a-slots-sprites-on-their-way-to-the-screen)
- [Drive the camera by hand beside the scene](#drive-the-camera-by-hand-beside-the-scene)
- [React to a new area](#react-to-a-new-area)
- [Save and load by copying the scene](#save-and-load-by-copying-the-scene)

Switches, values, and scripts

- [Open and shut something with Interact](#open-and-shut-something-with-interact)
- [Make an actor solid while a value holds](#make-an-actor-solid-while-a-value-holds)
- [Give each actor a value of its own](#give-each-actor-a-value-of-its-own)
- [Have one actor react to another](#have-one-actor-react-to-another)
- [Share one script among many actors](#share-one-script-among-many-actors)
- [Give a script something random](#give-a-script-something-random)
- [Walk toward the player](#walk-toward-the-player)
- [Start an actor's script from your game](#start-an-actors-script-from-your-game)
- [Ride a part on an actor](#ride-a-part-on-an-actor)

Sets

- [Keep several sets and choose their layers](#keep-several-sets-and-choose-their-layers)

Combat

- [Swing a sword](#swing-a-sword)
- [Make an enemy that hurts to touch](#make-an-enemy-that-hurts-to-touch)
- [Lay spikes](#lay-spikes)
- [Throw a projectile](#throw-a-projectile)
- [Give a hit knockback and invincibility](#give-a-hit-knockback-and-invincibility)
- [Freeze the stopped on ActorKit alone](#freeze-the-stopped-on-actorkit-alone)
- [Draw a weapon during a move](#draw-a-weapon-during-a-move)
- [Flicker an invincible actor](#flicker-an-invincible-actor)
- [Read the hits of a tick](#read-the-hits-of-a-tick)
- [Buffer a press by hand](#buffer-a-press-by-hand)

## Scroll between the screens of a side-scroller

Give each screen an edge opening along its whole wall. Two screens 20 cells tall whose entire east and
west edges join:

```cpp
const WorldKit::Opening screenOneEast{.name = "east", .side = WorldKit::Side::East, .span = {0, 19},
                                      .transition = WorldKit::Transition::Scroll,
                                      .leadsTo = {.area = Area::ScreenTwo, .opening = "west"}};
const WorldKit::Opening screenTwoWest{.name = "west", .side = WorldKit::Side::West, .span = {0, 19},
                                      .transition = WorldKit::Transition::Scroll,
                                      .leadsTo = {.area = Area::ScreenOne, .opening = "east"}};
```

Walking off the edge anywhere along it scrolls the next screen in, level with this one.

- **Gravity and jumping are your movement's.** The module answers what is solid; a side-scroller's
  walker asks it as a top-down one does.
- **For screens that run straight on into each other,** make the two openings seamless
  ([Join two maps seamlessly](#join-two-maps-seamlessly)).
- **For a camera that leads the runner,** give the layout a law of your own
  ([Use a camera law of your own](#use-a-camera-law-of-your-own)).

## Make a one-way drop

An opening leads one way. A hole whose landing below leads back nowhere:

```cpp
// The upper floor.
const WorldKit::Opening hole{.name = "hole", .at = {.x = 7, .y = 3, .width = 1, .height = 1},
                             .transition = WorldKit::Transition::Fade,
                             .leadsTo = {.area = Area::LowerFloor, .opening = "landing"}};
// The lower floor: an entrance only.
const WorldKit::Opening landing{.name = "landing", .at = {.x = 7, .y = 3, .width = 1, .height = 1}};
```

- **An edge opening whose `leadsTo` is left at its default is solid past its gap,** so a door that is
  entered from the far side alone is an edge opening with an empty `leadsTo`.
- **The thing followed lands on the spot and stays there:** a spot starts a fade when a center comes into
  it from outside ([camera.md](camera.md#follow)).

## Shut a door

An opening leads where its `leadsTo` says, for good. A door that is shut until a key is found is the game's
to stop, in one of three ways:

| Way | Fits |
|---|---|
| a solid actor in the doorway, solid while a value holds | a game with actors: [Make an actor solid while a value holds](#make-an-actor-solid-while-a-value-holds) |
| a solid query of your own over the module's | a game that walks its own things |
| two worlds, one with the opening leading somewhere and one with it leading nowhere | a door whose state changes rarely, such as between chapters |

The solid query of your own, handed to your movement in place of `camera.solids(world)`:

```cpp
const auto solids = [&](retropp::IntRect box) {
    return camera.solids(world).solidBox(box) || (doorShut && overlaps(box, doorCells));
};
walker.walk(walkConfig, directions, solids);
```

`doorShut` is a `bool` of your game's, `doorCells` the door's `retropp::IntRect` in the area's pixels,
`overlaps` your rectangle test, and `walker`, `walkConfig`, and `directions` a `TopDownMovement::InputWalker`,
its config, and the tick's `TopDownMovement::DirectionalInput`. TopDownMovement's walkers take any callable
`bool(retropp::IntRect)` as their solid query. Draw the shut door yourself, as a sprite in the doorway.

## Draw areas with different art

Each map layer carries its own `retropp::TileCatalog`, so the same map values can draw differently from
area to area, and one layer can draw from several sheets:

```cpp
const WorldKit::Area cave{.name = "cave",
                          .layers = {{.name = "ground", .tiles = &maps.cave, .art = caveArt, .z = kGroundZ}},
                          .collision = &maps.caveCollision};
```

`maps.cave` and `maps.caveCollision` are your `retropp::IndexGrid`s, and `kGroundZ` your ground's depth.

- **`caveArt` maps each value to a tile and palette of its own choosing.** Build an art table once, after
  the sheets are uploaded, as any `TileCatalog` is (the engine's `docs/guide/tilemaps.md`).
- **The collision map is the same either way:** what is solid is the collision map's, whatever the art.

## Lead into another layout

A destination names a layout when the opening leads out of its own. A dungeon's door in the overworld, and
the dungeon's way back:

```cpp
// The overworld's lake.
const WorldKit::Opening dungeonDoor{.name = "dungeon door", .at = {.x = 30, .y = 2, .width = 2, .height = 1},
                                    .transition = WorldKit::Transition::Fade,
                                    .leadsTo = {.layout = Layout::DungeonOne, .area = Room::Entrance, .opening = "door"}};
// The dungeon's entrance room.
const WorldKit::Opening door{.name = "door", .at = {.x = 9, .y = 13, .width = 2, .height = 1},
                             .transition = WorldKit::Transition::Fade,
                             .leadsTo = {.layout = Layout::Overworld, .area = Area::Lake, .opening = "dungeon door"}};
```

- **Any kind of transition crosses layouts.** A scroll or a seam attaches the other layout's area beside
  this one as it would an area of its own; a seam asks for one cell size in both layouts.
- **A fade darkens in the layout left and lightens in the one entered,** each over its own `fadeTicks`.
- **Your game learns which layout it is in** from `camera.layout()` and from `step.entered->layout`.

## Join two maps seamlessly

Two openings that are each other's far end, both seamless, in facing walls, with spans of one length:

```cpp
// The hall, 20 cells wide: its whole north wall but the corners.
const WorldKit::Opening northWall{.name = "north wall", .side = WorldKit::Side::North, .span = {1, 18},
                                  .transition = WorldKit::Transition::Seamless,
                                  .leadsTo = {.area = Room::Treasury, .opening = "south wall"}};
// The treasury, 30 cells wide: 18 cells of its south wall, centered.
const WorldKit::Opening southWall{.name = "south wall", .side = WorldKit::Side::South, .span = {6, 23},
                                  .transition = WorldKit::Transition::Seamless,
                                  .leadsTo = {.area = Room::Hall, .opening = "north wall"}};
```

The two maps meet along the spans: the treasury is drawn above the hall whenever it is in view, what is
solid runs on from one map into the other, and crossing the wall changes which area is current with the
picture holding still.

Where the openings line the maps up is where they meet. To shift one from there, give both destinations an
`offset`, each the opposite of the other:

```cpp
const WorldKit::Opening eastEdge{.name = "east edge", .side = WorldKit::Side::East, .span = {0, 15},
                                 .transition = WorldKit::Transition::Seamless,
                                 .leadsTo = {.area = Area::Next, .opening = "west edge", .offset = {.x = 0, .y = 2}}};
const WorldKit::Opening westEdge{.name = "west edge", .side = WorldKit::Side::West, .span = {0, 15},
                                 .transition = WorldKit::Transition::Seamless,
                                 .leadsTo = {.area = Area::This, .opening = "east edge", .offset = {.x = 0, .y = -2}}};
```

The next map sits two cells lower.

- **The doorway cells on each map are what the spans say,** so a seam along a whole edge is a whole edge
  of open cells.
- **Areas joined in a chain are drawn through it:** from a big room, a small room hanging off the side of
  the room beside it is in view where it hangs. To draw fewer, set the layout's `seamDepth`: 1 draws the
  areas joined to the current one, 2 those and the areas joined to them.

```cpp
const WorldKit::Layout gardens{.name = "gardens", .areas = {lawn, maze}, .seamDepth = 1};
```

`lawn` and `maze` are your `WorldKit::Area`s.

## Change the fade's look and the scroll's pace

They are fields of the layout:

```cpp
const WorldKit::Layout dungeon{
    .name = "dungeon-one",
    .areas = {entrance, hall},
    .scrollTicks = 48,                            // a slower scroll
    .carry = 24,                                  // carried further in
    .scrollAligns = true,                         // a scroll also lines the view up within a wide next area
    .fadeTicks = 30,                              // half a second each way at 60 ticks a second
    .fadeColor = retropp::Rgba8{255, 255, 255},   // to white
};
```

`entrance` and `hall` are your `WorldKit::Area`s.

- **Each layout has its own,** so a dungeon's doors can scroll faster than the overworld's, and its fades
  be another color.
- **The scroll's settings are the leaving layout's** ([areas.md](areas.md#layout)).

## Use a camera law of your own

A layout's `camera` takes any function of the shape `(bounds, view, focus) → position`:

```cpp
const WorldKit::CameraLaw sideScroll = [](retropp::IntRect bounds, retropp::PixelSize view, retropp::Vec2i focus) {
    const int x = std::clamp(focus.x - view.width / 3, bounds.x, bounds.x + bounds.width - view.width);
    return retropp::Vec2i{.x = x, .y = bounds.y + bounds.height - view.height};
};
const WorldKit::Layout overworld{.name = "overworld", .camera = sideScroll};
```

This law keeps the focus a third of the way across the view and the camera on the bottom of the area.

- **The module asks it** where the camera should be within every area of that layout, and takes the camera
  there as the followed thing moves ([camera.md](camera.md#how-it-follows)).
- **A law that reads your game's own state,** such as the direction of travel for look-ahead, is a lambda
  that captures what it needs.
- **CameraKit's `docs/how-to.md`** has more laws to start from.

## Keep part of the screen for something else

The layout's `view` is the part of the screen the world is drawn in, and where it sits. A 16-pixel strip
across the top for a HUD:

```cpp
constexpr CameraKit::View kView{.size = {.width = 160, .height = 128}, .origin = {.x = 0, .y = 16}};
const WorldKit::Layout overworld{.name = "overworld", .view = kView};
```

`WorldLayers` keeps every map layer inside the view, and `Actors` and a scene's layers every sprite layer
they build, so the strip shows the layers below the world and whatever your game draws there.

- **A border around the screen, or a panel down one side,** is the same: a smaller view, placed where the
  world goes.
- **A layer of your own in the world's pixels** takes the same edge with `WorldKit::ViewStencil(kView)` in
  its `regions` ([drawing.md](drawing.md#viewstencil)).

## Draw a layer over the player

A canopy the player walks under is a second map layer above the area's actor slot. Its map is a map PNG
of the area's size; the cells under leaves hold one value and every other cell another, drawn through a
slot whose pixels are all the sheet's transparent index:

```cpp
// The sheet: slot 0 is every pixel index 0, slot 1 is leaves with gaps of index 0.
// Index 0 is the sheet's transparent index, so slot 0 and the gaps show what is below.
const retropp::AtlasManifest overhead =
    renderer.loadAtlas("assets/gfx/overhead.png", retropp::AssetDimensions{.width = 8, .height = 8},
                       retropp::ContentKind::Tileset, retropp::ReadOrder::LeftRightThenDown, /*count=*/2,
                       retropp::TransparentIndices::of({0}));

const retropp::TileCatalog canopyArt{.entries = {
    {.id = 0, .sheet = overhead.atlasId, .slot = 0, .palette = leaves},     // see-through
    {.id = 255, .sheet = overhead.atlasId, .slot = 1, .palette = leaves},   // leaves
}};

const WorldKit::Area glade{
    .name = "glade",
    .layers = {{.name = "ground", .tiles = &maps.glade, .art = forestArt, .z = kGroundZ},
               {.name = "canopy", .tiles = &maps.gladeCanopy, .art = canopyArt, .z = kOverheadZ}},
    .actorSlots = {{.name = "actors", .z = kActorsZ}},   // kGroundZ < kActorsZ < kOverheadZ
    .collision = &maps.gladeCollision};
```

`renderer` is your `retropp::Renderer`, `leaves` a `retropp::PaletteId`, `maps.gladeCanopy` the canopy's
map loaded with `retropp::loadMapPng`, 0 for open sky and 255 under leaves, and `kGroundZ`, `kActorsZ`,
and `kOverheadZ` depths from your depth table.

The player, drawn at the `"actors"` slot, is over the ground and under the canopy; the ground shows
through the canopy's gaps and everywhere the canopy's map holds 0. The engine's
`docs/guide/tilemaps.md` covers map PNGs.

- **A path under the player's feet** is the same with its depth between the ground and the slot, and the
  inside of a cave mouth is a roof layer over it.
- **The canopy is drawn and that is all:** the collision map alone says what is solid.

## Draw things at more than one depth

Give an area as many actor slots as it needs. Flying things over a canopy that walking things go under:

```cpp
.actorSlots = {{.name = "actors", .z = kActorsZ},     // under the canopy
               {.name = "flyers", .z = kFlyersZ}},    // over it: kOverheadZ < kFlyersZ
```

Draw each slot:

```cpp
frame.layers.push_back(WorldKit::Actors(camera, world, "actors", {Player(state), Walkers(state)}));
frame.layers.push_back(WorldKit::Actors(camera, world, "flyers", {Birds(state)}));
```

`Player`, `Walkers`, and `Birds` are your components returning `LayerKit::Sprites`. An actor of ActorKit
names its slot in `slot`, and a [scene](scene.md#drawing) draws every slot its areas declare.

- **Each slot is a sprite layer of its own,** with its own key.
- **Give every area the slots you draw,** or draw a slot where the current area has it: `Actors` throws
  `std::out_of_range` for an area that lacks the slot.
- **A thing that moves between the two,** such as a bird landing, is drawn at one slot one frame and the
  other the next.

## Draw a layer of your own among the world's

Rain over the actors and under a canopy, a shadow between the ground and a path, an effect of any kind
LayerKit builds: reserve its depth in the world once, under a name, and build the layer at that name each
frame.

```cpp
// In the world, once: rain over the actors and under the canopy.
const WorldKit::Area yard{
    .name = "yard",
    .layers = {{.name = "ground", .tiles = &maps.yard, .art = groundArt, .z = kGroundZ},
               WorldKit::ReservedLayer{.name = "rain", .z = kRainZ},
               {.name = "canopy", .tiles = &maps.yardCanopy, .art = canopyArt, .z = kCanopyZ}},
    .actorSlots = {{.name = "actors", .z = kActorsZ}},   // kActorsZ < kRainZ < kCanopyZ
    .collision = &maps.yard};
```

```cpp
// Each frame, after the world's layers: the rain of every area on screen.
const CameraKit::View& view = world.layouts[static_cast<std::size_t>(camera.layout())].view;
for (const WorldKit::Shown& shown : camera.shown(world)) {
    const std::string key = "rain:" + std::to_string(shown.layout) + ":" + std::to_string(shown.area);
    frame.layers.push_back(LayerKit::SpriteLayer(key, WorldKit::LayerZ(world, shown, "rain"), {Rain(state)},
                                                 {.scroll = shown.scroll, .regions = WorldKit::ViewStencil(view)}));
}
```

`Rain` is your component for the drops, placed in the area's pixels. `LayerZ(world, shown, "rain")` is the
depth the reserved layer is drawn at for that area: the declared `kRainZ` while the area is alone on
screen, and spread among the areas on screen otherwise, so the rain stays over every area's actors and
under every area's canopy ([drawing.md](drawing.md#how-the-layers-stack)).

- **Every area you draw it for reserves it.** `LayerZ` throws `std::out_of_range` for an area that lacks
  the layer: reserve it in every area, or build the layer for the areas that have it.
- **The key names the area,** so each area's layer keeps its own scroll as the camera moves.
- **Any layer kind fits.** A `TileLayer`, `RasterLayer`, or `ImageLayer` takes the same depth, scroll and
  regions.
- **With a scene,** walk `state.scene.camera().shown(world)` in the same way, as the castle does for its
  leaves ([getting-started.md](getting-started.md#9-drawing-it)).

## Put things of your own in an area

A game whose things are its own, rather than ActorKit's actors, keeps them in its state, each with a
position in its own area's pixels, in a table keyed by place:

```cpp
std::map<std::pair<int, int>, std::vector<Thing>> things;   // by layout and area
```

`Thing` is your type. `step.entered` says when the camera's place changes, so that is where an area's
things come into being, wake, or are put away; `camera.layout()` and `camera.area()` say where the screen
is at any moment.

Across a seam the next area is on screen before the thing followed crosses, so its things are too. Draw
the things of every area `shown` lists, each area's on a layer of its own at the depth `ActorZ` gives for
that area's slot, with that area's scroll:

```cpp
const CameraKit::View& view = world.layouts[static_cast<std::size_t>(camera.layout())].view;
for (const WorldKit::Shown& area : camera.shown(world)) {
    const auto found = things.find({area.layout, area.area});
    if (found == things.end()) {
        continue;
    }
    const std::string key = "things:" + std::to_string(area.layout) + ":" + std::to_string(area.area);
    const std::int32_t z = WorldKit::ActorZ(world, area, "actors");   // the slot's depth for this area on screen
    frame.layers.push_back(LayerKit::SpriteLayer(key, z, {Things(found->second)},
                                                 {.scroll = area.scroll, .regions = WorldKit::ViewStencil(view)}));
}
```

`Things` is your component for a list of them.

- **Each layer's key names its area,** so a neighbor's layer keeps its key from the frame it comes into
  view to the frame it leaves, and the current area's from before a crossing to after it.
- **During a scroll `shown` lists the next area too,** so its things slide in with it.
- **What your things make solid** is your own solid query over `camera.solids(world)`
  ([Shut a door](#shut-a-door)).
- **For things that are ActorKit actors,** a [scene](scene.md) builds these layers itself
  ([Run the world with the scene](#run-the-world-with-the-scene)).

## Plug in a movement module

`camera.solids(world)` has the `solidBox(retropp::IntRect)` member a movement module's solid query is, and
`follow` takes a plain `retropp::IntRect`, so a module's walker and the camera meet through the engine's
types:

```cpp
if (!camera.transitioning()) {
    walker.walk(walkConfig, directions, camera.solids(world));
}
const WorldKit::Step step = camera.follow(world, walker.collision(walkConfig).bounds());
if (step.move != retropp::Vec2i{}) {
    const retropp::Vec2i at = walker.position();
    walker.place({.x = at.x + step.move.x, .y = at.y + step.move.y});
}
```

`walker` is a `TopDownMovement::InputWalker`, `walkConfig` its `WalkerConfig`, and `directions` the tick's
`TopDownMovement::DirectionalInput`.

- **The walker is placed only when the camera moves it,** so its stride and facing stay its own: a
  `place` every tick would start the stride over.
- **A walker of ActorKit's** is walked by `ActorKit::tick` against the same query, with the other actors
  added ([movers.md](movers.md#what-a-mover-collides-with)).

## Make the player an actor

Give the hero a mover driven by your input, an action row for Interact, and the triggers its body sets
off:

```cpp
struct Input {
    TopDownMovement::DirectionalInput move;
    bool interact = false;
};

ActorKit::Actor HeroActor() {
    return {.slot = "actors",
            .solid = true,
            .mover = ActorKit::movedBy<TopDownMovement::InputWalker>(heroWalk, &Input::move),
            .actions = {{Action::Interact, &Input::interact}},
            .setsOff = {ActorKit::On::Touch, ActorKit::On::Near}};
}
```

Spawn it once, keep its id, and record it as the player:

```cpp
const ActorKit::Id hero = state.actors.spawn(HeroActor(), {.layout = 0, .area = 0}, {72, 96});
state.actors.player(hero);
state.camera.place(world, state.actors.box(hero));
```

- **Keep `hero` in your game state.** Your camera code and your own logic ask the set about it:
  `state.actors.position(hero)`, `state.actors.facing(hero)`.
- **Fill `Input` once per tick** from the engine's input, with `InputState::justPressed` for `interact`,
  so one press is one Interact.
- **Name the same action in your config:** `.interactAction = Action::Interact`.
- **`setsOff` decides which touch and near scripts the hero starts** in other actors.
- **With a scene,** write the hero in the world's `actors` with a name, and `scene.follow` it
  ([Run the world with the scene](#run-the-world-with-the-scene)).

## Follow the player with the camera

After `ActorKit::tick`, follow the player's box with your `WorldKit::Camera`, and put the player where the
camera says:

```cpp
ActorKit::tick(state.actors, config, state.camera, input, state);

const WorldKit::Step step = state.camera.follow(world, state.actors.box(hero));
const retropp::Vec2i at = state.actors.position(hero);
state.actors.moveTo(hero, step.entered.value_or(state.actors.place(hero)),
                    {.x = at.x + step.move.x, .y = at.y + step.move.y});
if (step.entered) {
    state.actors.fresh(hero);
}
```

| Line | What it does |
|---|---|
| `camera.follow` | follows the box; when the box goes out through an opening, starts the scroll or the fade, or crosses the seam |
| `step.move` | how far to carry the actor this tick: zero while it walks by itself, the carry through an opening during a transition |
| `step.entered` | the place the camera came into, on the tick it changes area |
| `moveTo` | applies both: the actor is carried through the opening and lands in the next area's pixels |
| `fresh` | on the tick the player lands, shows it in place: its position has jumped to the next area's pixels and its sprite to that area's layer ([drawing.md](drawing.md#fresh-keys)) |

- **Call `state.actors.player(hero)` once,** when you spawn the hero: it lets the hero walk out through
  its area's openings.
- **`step.entered` is where your game reacts to a new area** ([React to a new area](#react-to-a-new-area)).
- **If the player can be removed,** test `state.actors.has(hero)` before these lines.
- **To make another actor the player,** call `state.actors.player(other)`, and put the camera on it as
  [Warp an actor](#warp-an-actor) does.
- **A scene makes these calls for you:** `scene.follow(hero)` is the whole of it
  ([Run the world with the scene](#run-the-world-with-the-scene)).

## Warp an actor

Put the actor in its new place, report it fresh so it appears there at once, and move the camera when it
is the player:

```cpp
void warp(State& state, const WorldKit::World& world, ActorKit::Id id, WorldKit::Place place, retropp::Vec2i at) {
    state.actors.moveTo(id, place, at);
    state.actors.fresh(id);
    if (id == state.actors.player()) {
        state.camera = WorldKit::Camera(place.layout, place.area);
        state.camera.place(world, state.actors.box(id));
    }
}
```

`State` is your game state's type. Call it after `ActorKit::tick`:

```cpp
ActorKit::tick(state.actors, config, state.camera, input, state);
if (state.warpRequested) {
    warp(state, world, hero, {.layout = 1, .area = 0}, {40, 32});
    state.warpRequested = false;
}
```

`warpRequested` is a `bool` of your state's.

- **`moveTo` is exact,** walls included: choose a position in open ground.
- **`fresh` gives the sprite a throwaway key for this tick,** so the engine shows it in place
  ([drawing.md](drawing.md#fresh-keys)).
- **`WorldKit::Camera(layout, area)` followed by `place`** puts the camera in the new area, on the actor's
  box, with any transition dropped.
- **On the next tick, `ActorKit::Enter` happens** to every actor in the new area, the warped one included.
- **On a scene,** `state.scene.actors().moveTo` alone does it: on the next tick the scene puts the camera
  on the followed actor's new place ([Drive the camera by hand beside the scene](#drive-the-camera-by-hand-beside-the-scene)).

## Send an actor to another area

The player leaves its area through an opening. Every other actor's walk is held inside its
[confinement](actors.md#confinement), by default its area. To take one of those into another area, move it
from your code when it reaches the edge:

```cpp
// A hen that reaches the yard's east gateway goes into the field, beside its west gateway.
const retropp::IntRect box = state.actors.box(hen);
if (state.actors.place(hen) == yard && box.x + box.width >= kYardWidth) {
    const retropp::Vec2i at = state.actors.position(hen);
    state.actors.moveTo(hen, field, {.x = 8, .y = at.y + kGatewayDrop});
    state.actors.fresh(hen);
}
```

| Name | What it is |
|---|---|
| `hen` | the actor's `ActorKit::Id` |
| `yard`, `field` | the two `WorldKit::Place`s |
| `kYardWidth` | the yard's width in pixels |
| `kGatewayDrop` | how many pixels lower the field's gateway is than the yard's |

- **The new position is in the destination area's pixels.** Work it out from where the two openings are
  on their maps.
- **Confined to its area,** a walker other than the player stops with its box against the area's edge, so
  the test is the box's far side reaching the area's width.
- **From a script,** do the same in a command's handler, which is handed the asking actor's id
  ([scripts.md](scripts.md#commands)).
- **The actor keeps its values and its scripts,** and its scripts keep running in the new area.

To let the walk itself go out through the opening, set the actor's confinement to `Layout` or `None`,
once. It then stands beyond the edge, in its area's pixels, until your code moves it:

```cpp
state.actors.confinement(hen, ActorKit::Confinement::Layout);   // once, when the hen is spawned

// Each tick, after ActorKit::tick: the hen has walked wholly out through the yard's east gateway.
if (state.actors.place(hen) == yard && state.actors.box(hen).x >= kYardWidth) {
    const retropp::Vec2i at = state.actors.position(hen);
    state.actors.moveTo(hen, field, {.x = at.x - kYardWidth, .y = at.y + kGatewayDrop});
    state.actors.fresh(hen);
}
```

| `Confinement` | The hen at the east gateway |
|---|---|
| `Area` | it stops with its box against the edge |
| `Layout` | it walks out when the gateway leads to an area of its own layout, and stops at one into another layout |
| `None` | it walks out through any gateway that leads somewhere |

- **Beyond a scroll or a fade the ground is open** within the opening's span, so the hen keeps walking
  until your code moves it. Beyond a seam it walks over the next area's own cells.
- **`at.x - kYardWidth` keeps how far past the edge it has walked,** and puts the hen that far inside the
  field's west gateway.
- **A scene does all of this for you:** an actor whose reach takes in the next area goes through by
  itself ([Let an actor roam beyond its area](#let-an-actor-roam-beyond-its-area)).

## Knock an actor back

Push the actor a step on each tick of the knockback, before the actors' tick. The push takes the place of
its walk, stops at walls and solid actors, and keeps its facing:

```cpp
// One knockback running: whose, the step each tick, and the ticks left.
struct Knockback {
    ActorKit::Id actor = ActorKit::kNoId;
    retropp::Vec2i step{};
    int ticksLeft = 0;
};
```

```cpp
// When a slime touches the hero from the right: 8 px left over 8 ticks.
state.knockbacks.push_back({.actor = hero, .step = {-1, 0}, .ticksLeft = 8});
```

```cpp
// Each tick, before ActorKit::tick:
std::erase_if(state.knockbacks, [&](const Knockback& knockback) {
    return knockback.ticksLeft == 0 || !state.actors.has(knockback.actor);
});
for (Knockback& knockback : state.knockbacks) {
    state.actors.push(knockback.actor, knockback.step);
    --knockback.ticksLeft;
}
ActorKit::tick(state.actors, config, state.camera, input, state);
```

`state.knockbacks` is a `std::vector<Knockback>` in your state.

| On the ticks of the knockback | The hero |
|---|---|
| the pad held toward the slime | moves a pixel away from it each tick, and walks again on the ninth |
| a wall 3 px behind it | moves 3 px and stands against the wall for the rest |
| facing the slime as the knockback begins | goes on facing the slime |

- **On a scene,** push through `state.scene.actors()` before `scene.tick`.
- **The whole distance at once** is one push: `push(hero, {-8, 0})`.
- **Start one from a script** with a command whose handler adds the knockback; the handler is handed the
  asking actor's id ([scripts.md](scripts.md#commands)).
- **A frozen actor's push waits** for its first tick awake, so a knockback on an actor frozen part of the
  way through finishes once it wakes.

## Hold an actor still while its scripts run

Push it `{0, 0}` on each tick it is held. The push takes the place of its walk, and everything else about
the actor runs:

```cpp
// A guard stands still while it talks; its scripts go on running.
if (state.actors.get(guard, Talking)) {
    state.actors.push(guard, {0, 0});
}
ActorKit::tick(state.actors, config, state.camera, input, state);
```

`guard` is an `ActorKit::Id` and `Talking` a `ScriptKit::Value<bool>` in the guard's `ownValues`.

| To hold | Use |
|---|---|
| its walk alone, with its scripts, waits, triggers, and actions running | `push(id, {0, 0})` on each tick |
| the whole actor: its walk, its scripts, its waits, and its triggers | [`freeze`](actors.md#freeze-wake-and-frozen), until `wake` |
| its walk, from inside its scripts | set the value that drives it to `retropp::Dir::None` |

- **One push holds one walk.** Push again on each tick the actor is held.
- **A walker pushed `{0, 0}` shows its standing frame,** facing the way it faced.

## Run the world with the scene

Hand the camera to a `WorldKit::Scene`, name the actor it follows, and make the scene's three calls:

```cpp
struct State {
    WorldKit::Scene scene;
};

State state{.scene = WorldKit::Scene{world, WorldKit::Camera{Castle, Hall}, config}};
state.scene.follow("marker");

loop.simTick([&](const retropp::InputState& in) { state.scene.tick(readInput(in), state); });
loop.renderLoop([&] {
    frame.layers = state.scene.layers(state);
    frame.regions = state.scene.fade();
    renderer.renderFrame(frame);
});
```

`world` is your validated world with its actors written in it, including one named `"marker"`;
`Castle` and `Hall` your layout and area numbers; `config` your `ActorKit::Config` with its `world` left
out; and `readInput`, `loop`, and `renderer` your input function, run loop, and renderer.

- **`config` names your bindings and handlers** for `State`, the type you hand `tick`. A game whose actors
  use the world alone writes `WorldKit::Scene{world, camera}`.
- **The scene sets the config's `world`** to the world it runs.
- **To hold everything still** under a menu or a message, leave `scene.tick` out for those ticks: the frame
  draws the world as it stands.
- **`tick` returns the camera's `Step`** ([React to a new area](#react-to-a-new-area)).

## Put an actor in the world

Write it in the `actors` of the level it belongs to: an area's for one that stays there, a layout's for
one that roams the layout, the world's for one that goes anywhere.

```cpp
const WorldKit::Area hall{.name = "hall",
                          .layers = {{.name = "ground", .tiles = &maps.hall, .art = stoneArt}},
                          .actorSlots = {{.name = "actors", .z = 10}},
                          .collision = &maps.hall,
                          .actors = {{.actor = Guard(art), .at = {40, 64}}}};   // the guard paces the hall
```

`maps.hall` is your map and `Guard(art)` your function returning an `ActorKit::Actor`. A layout's entry
names its area with `.in`, and a world's its place:

```cpp
const WorldKit::LayoutActor hound{.actor = Hound(art), .in = WideHall, .at = {120, 80}};
const WorldKit::WorldActor marker{.name = "marker", .actor = Marker(art), .in = {Castle, Hall}, .at = {76, 68}};
```

To spawn one while the game runs, hand the scene the same entry:

```cpp
state.scene.spawn(WorldKit::AreaActor{.actor = Bat(art), .at = {24, 24}}, {Castle, Cellar});
```

- **`at` is the actor's top-left in its area's pixels,** put exactly there, walls included.
- **A name is for an actor you need to find,** such as the one the camera follows. Names are unique
  across the whole world, and `validate` rejects one used twice.
- **A script spawns too,** with `ActorKit::spawn`; its actor stays in its area until you give it a reach.

## Let an actor roam beyond its area

Set its reach. In a handler, so one of its scripts decides when:

```cpp
const ActorKit::Handlers<State> handlers{
    {GoAnywhere, [](State& state, ActorKit::Id asker, const ScriptKit::Arguments&) {
         state.scene.actor(asker).reach(WorldKit::Reach::World);   // this is now a global actor
     }},
};
```

`GoAnywhere` is a `ScriptKit::Command` of yours that the hound's touch script asks for. From its next walk
the hound goes through every opening that leads somewhere, carried into the next area by the opening's
transition ([scene.md](scene.md#where-an-actor-goes-through-an-opening)).

| Set to | Its openings |
|---|---|
| `Reach::Area` | its area's openings all hold it: it stays in its area |
| `Reach::Layout` | it goes through the openings into its own layout's areas |
| `Reach::World` | it goes through every opening that leads somewhere |

- **The script asks; the handler sets it.** A script reaches the scene through a command, as it reaches
  anything of your game's.
- **A smaller reach governs the next crossing.** An actor already beyond it stays where it is.

## Despawn or hide an actor at the edge of its reach

Set its `atEdge`. A bat that flies up the cellar's stairs and is gone:

```cpp
const WorldKit::AreaActor bat{.actor = Bat(art), .at = {24, 24}, .atEdge = WorldKit::AtEdge::Despawn};
```

`Despawn` removes it as its center steps onto the stairs, or crosses a door's gap, and retires its id. To
keep it for later, `Hide` puts it out of the world instead: a hidden actor is outside every area, passed
over by every layer and every tick, with its id, its values, and its scripts kept. Put it back when your
game wants it:

```cpp
if (state.scene.actor(batId).hidden() && state.batReturns) {
    state.scene.actors().moveTo(batId, {Castle, Cellar}, {24, 24});
    state.batReturns = false;
}
```

`batId` is the bat's `ActorKit::Id` and `batReturns` a `bool` of your state's. On the next tick it is in
the cellar again, awake by its rule, its waits carrying on from where they stood, and shown fresh. The farm
runs this: its hens and its cat hide at the edge of their areas, and the program brings them back by name
([farm.md](farm.md#10-the-tick)).

- **`Stop`, the default, holds it at the opening.** At a spot it walks across and stays in its area.
- **The followed actor goes through every opening that leads somewhere.** While the camera follows it,
  its `atEdge` waits.
- **Spawn a despawned actor again** from its entry with `state.scene.spawn`.

## Freeze actors that are off screen

Set `awakeWhen` on the entries of a world big enough to care:

```cpp
const WorldKit::LayoutActor gardener{.actor = Gardener(art), .in = Garden, .at = {96, 40},
                                     .awakeWhen = WorldKit::AwakeWhen::InLayout};
```

`Gardener` is your function and `Garden` your area number. The gardener walks while any area of its layout
is on screen, and holds exactly as it is the rest of the time, drawn where it stands when its area comes
into view.

| `awakeWhen` | Awake while |
|---|---|
| `Always` (the default) | all the time |
| `InLayout` | any area of its layout is on screen |
| `OnScreen` | its own area is on screen |

- **On screen** is the camera's area, the areas across seams in view, and the area scrolling in.
- **A frozen actor carries on from exactly where it stopped:** its waits keep the ticks they had left.
- **To hold one still by hand,** call `state.scene.actor(id).freeze()`; `wake()` hands it back to its
  rule.

## Change a slot's sprites on their way to the screen

Hand `layers` a function. It is called with each area on screen, each of its slots, and that slot's
sprites, and what it returns is drawn:

```cpp
frame.layers = state.scene.layers(state, [&](WorldKit::Place place, std::string_view slot, LayerKit::Sprites sprites) {
    if (slot == "actors" && place == garden) {
        for (retropp::Sprite& sprite : sprites) {
            sprite.alpha = 0.75f;   // the garden's actors in its shade
        }
    }
    return sprites;
});
```

`garden` is a `WorldKit::Place` of yours.

- **Add sprites of your own** by pushing them onto `sprites`, placed in that area's pixels as the actors'
  are; the scene moves them into the current area's pixels with the rest.
- **Find one actor's sprite by its key,** `state.scene.actors().key(id)`.

## Drive the camera by hand beside the scene

The scene's camera is yours to move whenever you like, and the scene carries on from where you put it:

```cpp
state.scene.actors().moveTo(marker, {Castle, Hall}, {8, 56});                  // a warp within the area
state.scene.camera().place(world, state.scene.actors().box(marker));           // the camera on it at once
```

`marker` is the followed actor's `ActorKit::Id`. Every `Camera` call works on `state.scene.camera()`.

- **Into another area,** `moveTo` alone does it: on the next tick the scene puts the camera in the
  followed actor's new place, on its box.
- **While `state.scene.following()` is `ActorKit::kNoId`,** the camera stays where you
  put it, and a game that follows something of its own calls `camera().follow(world, box)` itself, its
  scroll or fade running at its own pace.

## React to a new area

`tick` returns the camera's `Step`, and its `entered` holds the place on the tick the camera changes area:

```cpp
const WorldKit::Step step = state.scene.tick(readInput(in), state);
if (step.entered) {
    music.play(themeOf(*step.entered));   // a new area: its music
}
```

`music`, `themeOf`, and `in` are your game's. By hand, `camera.follow` returns the same `Step`. The farm
brings its cat back this way, on the tick the hero walks into the yard ([farm.md](farm.md#10-the-tick)).

| To know | Read |
|---|---|
| that the camera came into an area, on that tick | `step.entered` |
| where the screen is at any moment | `state.scene.camera().layout()` and `area()` |
| whether a scroll or a fade is running | `state.scene.camera().transitioning()` |

- **During a scroll, `area()` is the area being left** until the scroll's last tick; during a fade it
  changes at the switch ([camera.md](camera.md#layout-area)).
- **An actor's own reaction** to the camera coming into its area is a script on `ActorKit::Enter`
  ([triggers.md](triggers.md#entered)).

## Save and load by copying the scene

A scene is a plain value: its camera, its config, and every actor, with their positions, values and
scripts' progress. Copying your state copies all of it.

```cpp
const State saved = state;   // a save, taken between ticks
// … the game runs on …
state = saved;               // a load: the world as it was, every actor where it was
```

- **A copy runs on by itself** from where the original was, with the same world, so the world outlives
  both.
- **Your own state goes with it:** whatever your bindings and handlers read and write is in `State`.
- **A save is taken between ticks,** so every request a script made on the last tick is in the copy and
  is written on the next.
- **By hand,** an `ActorKit::Actors` and a `WorldKit::Camera` copy the same way
  ([actors.md](actors.md#copying)).

## Open and shut something with Interact

Write a script that flips a value on Interact, and have the actor's solidity and look follow the value:

```cpp
// Each Interact flips the value it is handed.
ScriptKit::Script toggle(ScriptKit::Value<bool> value) {
    return {.name = "toggle", .on = ActorKit::Interact, .body = {set(value, !value)}};
}

ActorKit::Actor Gate() {
    return {.slot = "actors", .box = {.x = 0, .y = 0, .width = 8, .height = 16},
            .solid = !Open,
            .ownValues = {{Open, false}},
            .look = {{Open, gateOpenLook}, {gateShutLook}},
            .scripts = {toggle(Open)}};
}
```

`Open` is a `ScriptKit::Value<bool>`. Each gate spawned from `Gate()` owns its `Open`, so each opens and
shuts by itself.

| For | Change |
|---|---|
| one gate whose state your game also reads | bind `Open` in your `ScriptKit::Bindings` and leave it out of `ownValues` |
| a chest that opens once | use `.body = {set(value, true)}` |
| a door that opens from one side | add `.from = ActorKit::Below` to the script |
| a locked door | add `.when = HasKey` to the script, where `HasKey` is a value of your game's |

The hero has an `.actions` row for Interact, and your config has `.interactAction`
([Make the player an actor](#make-the-player-an-actor)).

## Make an actor solid while a value holds

Set `solid` to an expression. ActorKit works it out every tick:

```cpp
// A barrier that is down while the switch is on.
const ActorKit::Actor barrier{.slot = "actors", .box = {.x = 0, .y = 0, .width = 16, .height = 16},
                              .solid = !SwitchOn,
                              .look = {{SwitchOn, barrierDownLook}, {barrierUpLook}}};
```

`SwitchOn` is a `ScriptKit::Value<bool>` of your game's.

| `solid` | The actor is solid |
|---|---|
| `true` | always |
| `!SwitchOn` | while the switch is off |
| `Raised` | while its own `Raised` holds |
| `Health > 0` | while it has health left |
| `Locked && !HasKey` | while it is locked and the key is missing |

- **A script that sets the value on tick N changes the solidity on tick N + 1.**
- **Use the same value in the actor's `look`,** so what the player sees matches what stops them.
- **A walker standing in the box when it turns solid walks free of it,** and is stopped once the two are
  apart ([movers.md](movers.md#what-a-mover-collides-with)).

## Give each actor a value of its own

List the value in the actor's `ownValues`, with its starting worth:

```cpp
const ScriptKit::Value<int> Health;

ActorKit::Actor Slime() {
    return {.slot = "actors", .box = {.x = 0, .y = 8, .width = 16, .height = 8},
            .solid = true,
            .ownValues = {{Health, 3}},
            .look = {{Health <= 1, slimeHurtLook}, {slimeLook}},
            .scripts = {&hurt}};
}
```

`hurt` is a `ScriptKit::Script` that sets `Health`. Every slime spawned from `Slime()` starts with 3, and a
hit on one slime changes that slime's `Health`. To read and write an actor's own value from your code,
keep its id:

```cpp
std::vector<ActorKit::Id> slimes;
slimes.push_back(state.actors.spawn(Slime(), {.layout = 0, .area = 0}, {96, 40}));

for (const ActorKit::Id id : slimes) {
    if (state.actors.has(id) && state.actors.get(id, Health) == 1) {
        state.actors.set(id, Health, 3);   // a kind game: the slime is healed
    }
}
```

- **`get` and `set` take a value from the actor's `ownValues`.** They throw `std::out_of_range` for any
  other, so ask the actors that own it.
- **`has(id)` is `false` once an actor is removed.**
- **One `Value` constant can be listed by many kinds of actor,** and each actor has its own.

## Have one actor react to another

Actors affect each other through a value of your game's: one actor's script sets it, and the other actor
reads it.

```cpp
const ScriptKit::Value<bool> PlateDown;   // the game's: bound to State::plateDown
const ScriptKit::Value<bool> Alert;       // each guard's own

// The plate holds PlateDown true while something stands on it.
const ScriptKit::Script weigh{.name = "weigh", .on = ActorKit::Touch,
                              .body = {set(PlateDown, true), waitWhile(ActorKit::Touched), set(PlateDown, false)}};
// A guard's script starts on it.
const ScriptKit::Script notice{.name = "notice", .on = ActorKit::Becomes(PlateDown), .body = {set(Alert, true)}};

ActorKit::Actor Plate() {
    return {.slot = "underfoot", .box = {.x = 0, .y = 0, .width = 16, .height = 16},
            .look = {{PlateDown, plateDownLook}, {plateUpLook}},
            .scripts = {&weigh}};
}

// The portcullis reads it: raised, and passable, while the plate is down.
ActorKit::Actor Portcullis() {
    return {.slot = "actors", .box = {.x = 0, .y = 0, .width = 16, .height = 16},
            .solid = !PlateDown,
            .look = {{PlateDown, portcullisUpLook}, {portcullisDownLook}}};
}

ActorKit::Actor Guard() {
    return {.slot = "actors", .box = {.x = 0, .y = 8, .width = 16, .height = 8},
            .solid = true,
            .ownValues = {{Alert, false}},
            .look = {{Alert, guardAlertLook}, {guardLook}},
            .scripts = {&notice}};
}
```

An actor can read the value in five places:

| Place | Example | Effect |
|---|---|---|
| `solid` | `.solid = !PlateDown` | it blocks or lets through |
| `look` | `{PlateDown, portcullisUpLook}` | it changes what it shows |
| a script's `on` | `ActorKit::Becomes(PlateDown)` | a script starts when the value turns true |
| a script's `when` | `.when = PlateDown` | a trigger starts the script while the value holds |
| a script's body | `waitWhile(PlateDown)` | a running script waits on it or branches on it |

- **The value is your game's,** bound in your `ScriptKit::Bindings`, because two actors share it. An own
  value is its actor's alone.
- **For many plate-and-portcullis pairs,** use one value per pair: write `Plate` and `Portcullis` as
  functions that take the value.
- **For what a value leaves out,** such as a sound or a message, use a command
  ([scripts.md](scripts.md#commands)).

## Share one script among many actors

Write the script as a function of the values it acts on:

```cpp
// Touched, it makes `pressed` true, holds while `held` does, and makes it false again.
ScriptKit::Script pressWhile(ScriptKit::Value<bool> pressed, ScriptKit::Value<bool> held) {
    return {.name = "press", .on = ActorKit::Touch,
            .body = {set(pressed, true), waitWhile(held), set(pressed, false)}};
}
```

Each actor hands it the values it wants:

```cpp
.scripts = {pressWhile(Pressed, ActorKit::Touched)},     // a plate, with its own Pressed
```

```cpp
.scripts = {pressWhile(Splashing, ActorKit::Touched)},   // a puddle, with its own Splashing
```

- **A script made this way is started by its trigger.** Scripts that other scripts name in `call`, `stop`,
  `restart`, or `interrupts` are constants listed by address.
- **Build each actor value once and spawn from it.** Every actor spawned from one value shares the one
  script.

[scripts.md](scripts.md#share-a-script-with-a-function) covers this in full.

## Give a script something random

A script reads values and asks for commands, and both can carry a random number from your game.

**One roll a tick, for every actor.** Bind a value and roll it in your tick, before `ActorKit::tick`:

```cpp
const ScriptKit::Value<int> Roll;   // 0 to 99, rolled anew every tick

const ScriptKit::Bindings<State> bindings{
    {Roll, &State::roll},
};
```

```cpp
state.roll = static_cast<int>(state.random() % 100);
ActorKit::tick(state.actors, config, state.camera, input, state);
```

```cpp
// A hen that turns left on about one tick in fifty.
const ScriptKit::Script fidget{
    .name = "fidget",
    .on = ActorKit::Enter,
    .body = {loop({when(Roll < 2, {set(Heading, retropp::Dir::Left)}), wait(1)})},
};
```

`State` has `int roll` and `std::minstd_rand random`. Every actor reads the same roll on a given tick.

**A roll for each actor.** Ask for a command, and roll in its handler, which knows the asking actor:

```cpp
const ScriptKit::Command Turn{"turn"};

const ActorKit::Handlers<State> handlers{
    {Turn, [](State& state, ActorKit::Id asker, const ScriptKit::Arguments&) {
         constexpr std::array<retropp::Dir, 4> ways{retropp::Dir::Up, retropp::Dir::Right, retropp::Dir::Down,
                                                    retropp::Dir::Left};
         state.actors.set(asker, Heading, ways[state.random() % ways.size()]);
     }},
};

// Each hen turns a way of its own every second.
const ScriptKit::Script roam{.name = "roam", .on = ActorKit::Enter, .body = {loop({Turn(), wait(1s)})}};
```

`Heading` is a `ScriptKit::Value<retropp::Dir>` each hen owns and its mover is driven by.

- **Keep the generator in your game state.** A copied state then replays the same rolls.
- **The handler runs at the start of the tick after the script asked.**

## Walk toward the player

Drive the mover with a function that compares the actor's position with the player's:

```cpp
// A heading toward the player, while the slime is angry.
TopDownMovement::Directions chase(const ScriptKit::Values& values) {
    if (!values.get(Angry)) {
        return {};
    }
    const int dx = values.get(ActorKit::PlayerX) - values.get(ActorKit::X);
    const int dy = values.get(ActorKit::PlayerY) - values.get(ActorKit::Y);
    return {.up = dy < 0, .down = dy > 0, .left = dx < 0, .right = dx > 0};
}

ActorKit::Actor ChasingSlime() {
    return {.slot = "actors", .solid = true,
            .ownValues = {{Angry, false}},
            .scripts = {&provoke},
            .mover = ActorKit::movedBy<TopDownMovement::Walker>(slimeWalk, chase)};
}
```

`Angry` is a `ScriptKit::Value<bool>` the slime owns and `provoke` a `ScriptKit::Script` that sets it.

- **The slime walks diagonally until it is level with the hero on one axis, then straight.** It slides
  along walls and stops against the hero's box when the hero is solid.
- **While the hero is in another area,** `PlayerX` and `PlayerY` equal the slime's own position and the
  slime stands.
- **To flee,** swap the comparisons.
- **The function is handed the actor's own values and ActorKit's six**
  ([movers.md](movers.md#a-function-of-the-actors-values)).

## Start an actor's script from your game

Give the script a trigger of your own and raise it on the actor with `Actors::raise`. The trigger stays
out of your `TriggerMap`:

```cpp
enum class Game : std::uint8_t { Rung };
const ScriptKit::Trigger Rung{Game::Rung};

// A dog heads up toward the house when the bell is rung.
const ScriptKit::Script answer{.name = "answer", .on = Rung, .body = {set(Heading, retropp::Dir::Up)}};
```

```cpp
// Where your game rings the bell: every dog answers on the next tick.
for (const ActorKit::Id id : state.actors.ids()) {
    state.actors.raise(id, Rung);
}
```

`Heading` is a `ScriptKit::Value<retropp::Dir>` each dog owns and its mover is driven by. An actor whose
scripts are on other triggers stays as it is.

| To | Write |
|---|---|
| start it from one side alone | `.from = ActorKit::Below` on the script, and `raise(id, Rung, ActorKit::Below)` |
| start it while a condition holds | `.when = Awake` on the script; a raise that finds it false is used up |
| start it from another module | the module calls `raise` with a trigger of its own |
| start it from a script of another actor | a command whose handler calls `raise`; it starts in step 5 of the tick the handler runs in |

- **A running script carries on.** A raise that reaches it while it runs leaves it as it is
  ([actors.md](actors.md#raise)).
- **A frozen actor's raises wait** for its first tick awake.
- **For a trigger ActorKit detects,** bind it in your `TriggerMap` instead
  ([triggers.md](triggers.md#triggers-of-your-own)); a raise sets off every kind of trigger, detected
  ones included.

## Ride a part on an actor

Put a value of your own type in the actor's `parts`, and read it back by type with `Actors::part`. A
slime that drops five coins when it dies:

```cpp
// What a kind of actor gives up when it dies.
struct Loot {
    int coins = 0;
};

const ScriptKit::Command Died{"died"};

const ScriptKit::Script hurt{.name = "hurt", .on = Hit,
                             .body = {set(Health, Health - 1), when(Health <= 0, {Died(), ActorKit::remove()})}};

ActorKit::Actor Slime() {
    return {.slot = "actors", .box = {.x = 0, .y = 8, .width = 16, .height = 8}, .solid = true,
            .ownValues = {{Health, 3}}, .scripts = {&hurt}, .parts = {Loot{.coins = 5}}};
}

const ActorKit::Handlers<State> handlers{
    {Died, [](State& state, ActorKit::Id asker, const ScriptKit::Arguments&) {
         if (const Loot* loot = state.actors.part<Loot>(asker)) {
             state.coins += loot->coins;
         }
     }},
};
```

`Health` is a `ScriptKit::Value<int>`, `Hit` a trigger of yours, and `State` your game state's type, with
an `int coins` member.

- **The handler runs while the slime is live.** `Died()` and `ActorKit::remove()` are written in the order
  asked, and the removal waits until every request of the step is written.
- **A part belongs to the kind.** For what changes per actor, use an own value.
- **A module rides on actors the same way.** It defines a part type, the game puts one in `parts`, and the
  module reads it with `part`; ActorKit carries the part and leaves its meaning to the module.

## Keep several sets and choose their layers

Keep one `Actors` value for each group, tick each, and send each group's sprites to the layer you choose:

```cpp
struct State {
    ActorKit::Actors actors;   // the hero and everything it touches, blocks, and acts on
    ActorKit::Actors lights;   // torches and lamps: they share values alone with the rest
    WorldKit::Camera camera{0, 0};
    bool night = false;
};
```

```cpp
// Every tick.
ActorKit::tick(state.actors, config, state.camera, input, state);
ActorKit::tick(state.lights, config, state.camera, input, state);

// Every frame: in each area on screen, both sets' sprites at the "actors" slot, sorted together.
frame.layers = WorldKit::WorldLayers(state.camera, world);
for (const WorldKit::Shown& shown : state.camera.shown(world)) {
    const WorldKit::Place place{.layout = shown.layout, .area = shown.area};
    frame.layers.push_back(
        AreaSlot(world, shown, "underfoot", ActorKit::Sprites(state.actors, config, place, "underfoot", state)));
    LayerKit::Sprites standing = ActorKit::Sprites(state.lights, config, place, "actors", state);
    const LayerKit::Sprites actors = ActorKit::Sprites(state.actors, config, place, "actors", state);
    standing.insert(standing.end(), actors.begin(), actors.end());
    frame.layers.push_back(AreaSlot(world, shown, "actors", std::move(standing)));
}
```

`AreaSlot` is your component that puts one area's sprites at one slot on a layer of their own, written
whole in [drawing.md](drawing.md#three-ways-to-draw-actors). A torch in `lights` lights up when night
falls, through a value both sets are ticked with:

```cpp
const ScriptKit::Value<bool> Night;   // the game's: bound to State::night
const ScriptKit::Value<bool> Lit;     // each torch's own

const ScriptKit::Script kindle{.name = "kindle", .on = ActorKit::Becomes(Night), .body = {set(Lit, true)}};
```

| Between two sets | How |
|---|---|
| an event in one starts a script in the other | a script in the first sets a value of your game's, and a script in the second starts on `ActorKit::Becomes` of it; tick both with the same bindings |
| sprites on one layer | join both `Sprites` results into one list for the area's layer; each sprite's `z` sorts it among all of them |
| sprites on separate layers | give the sets' actors different `slot` names |

- **Touch, near, Interact, and solidity work inside a set.** Keep actors that touch, block, or act on each
  other in one set, as the hero and everything it meets are here.
- **Each set counts its ids from 1.** Keep each id with the set it came from.
- **A set you leave out of a tick stays as it is.** Skip `actors` while a menu is open and the torches
  keep running. To hold one actor still while the rest of its set runs, freeze it with
  `state.actors.freeze(id)` ([actors.md](actors.md#freeze-wake-and-frozen)).
- **A scene keeps one set,** so a game with several sets wires ActorKit by hand.

[concepts.md](concepts.md#several-sets) has the rules.

## Swing a sword

Give the hero a `CombatKit::Fighter` with a body and a move whose strike reaches ahead of it, started by a
member of your input:

```cpp
enum class Team : std::uint8_t { Hero, Enemy };

constexpr retropp::IntRect kFrame{.x = 0, .y = 0, .width = 16, .height = 16};

const CombatKit::Move slash{
    .name = "slash",
    .startup = 2,
    .active = 6,
    .recovery = 4,
    .strikes = {{.box = CombatKit::Faced::turned({.x = 0, .y = 16, .width = 16, .height = 8}, kFrame),
                 .hits = {Team::Enemy},
                 .payload = 1}},
    .holds = true,
};

const ActorKit::Actor swordsman{
    .slot = "actors",
    .solid = true,
    .mover = ActorKit::movedBy<TopDownMovement::InputWalker>(heroWalk, &Input::move),
    .parts = {CombatKit::Fighter{.bodies = {{.box = kFrame, .team = Team::Hero}},
                                 .moves = {slash},
                                 .starts = {{&Input::attack, "slash"}}}}};
```

`Input::attack` is a `bool` member of your input, true on the tick Attack is pressed, and `Input::move` its
`TopDownMovement::DirectionalInput`. Write `swordsman` in the world, and the scene runs the slash.

| Tick, from the press | The slash |
|---|---|
| 0 and 1 | startup: the blade is still sheathed |
| 2 to 7 | active: its strike, the 16 × 8 box ahead of the hero, hits each enemy body it meets, once |
| 8 to 11 | recovery |
| 12 | the slash is over; a press on this tick starts another |
| from 13 | the hero walks again |

- **Set the member from the press alone,** as `justPressed` reads it. A member held true starts a slash
  again on the first tick one may start.
- **The strike turns with the hero.** `Faced::turned` makes the boxes above, at the left, and at the right
  from the one below ([combat-kit.md](combat-kit.md#faced-faced)).
- **`holds` stands the hero** through the slash, its facing kept. Leave it off for a move made walking.
- **A blade that sweeps through an arc** is a strike for each position it passes, each out through its
  own ticks, its `during`; the move hits each enemy once a swing whichever position meets it first
  ([combat-kit.md](combat-kit.md#move)).
- **Draw the blade yourself** ([Draw a weapon during a move](#draw-a-weapon-during-a-move)).

## Make an enemy that hurts to touch

Give the enemy a body for the hero's strikes and a strike of its own, a hazard, out on every tick. Make it
passable, so the hero walks into it and the two overlap:

```cpp
const ActorKit::Actor slime{
    .slot = "actors",
    .solidToPlayer = false,
    .ownValues = {{Heading, retropp::Dir::None}},
    .mover = ActorKit::movedBy<TopDownMovement::Walker>(slimeWalk, Heading),
    .parts = {CombatKit::Fighter{
        .bodies = {{.box = kFrame, .team = Team::Enemy}},
        .strikes = {{.box = kFrame, .hits = {Team::Hero}, .payload = 1, .knockback = {.pixels = 8, .ticks = 8}}}}}};
```

`Heading` is a `ScriptKit::Value<retropp::Dir>` the slime's scripts steer it by, and `Team` and `kFrame`
are the ones above.

| What meets | Result |
|---|---|
| the slime's strike and the hero's body | one contact; the hero is pushed 8 pixels away from the slime over 8 ticks |
| the hero's slash and the slime's body | one contact a slash |
| the slime's strike and its own body | a strike passes over its own actor's bodies |

- **Two solid actors stop side by side,** and boxes the size of their frames stay apart. Make the one
  that hurts to touch passable, `solid` false and `solidToPlayer` false, as here.
- **Give the hero's body `invincible`** for a time it is safe after a touch
  ([Give a hit knockback and invincibility](#give-a-hit-knockback-and-invincibility)).

## Lay spikes

Spikes are a fighter that is a strike alone, on an object with a box and an empty mover:

```cpp
const ScriptKit::Value<bool> Armed;   // the game's: the spikes are out while it is true

const ActorKit::Actor spikes{
    .slot = "underfoot",
    .box = kFrame,
    .parts = {CombatKit::Fighter{.strikes = {{.box = kFrame, .hits = {Team::Hero}, .payload = 1, .on = Armed}}}}};
```

`Armed` is bound to a `bool` of your state. The strike is out while `Armed` holds, as a value drives any
`on` ([combat-kit.md](combat-kit.md#strike)).

- **A hazard hits a body it stays on once.** Give the strike an `again` of a few ticks to hurt again while
  the hero stands on it, or give the hero's body `invincible` so the spikes hit again once it runs out.
- **Draw the spikes under the hero** at an `"underfoot"` slot ([Draw things at more than one depth](#draw-things-at-more-than-one-depth)).

## Throw a projectile

A projectile is an actor of its own: spawned by a script, walked by its own heading, with a strike that
hits, and scripts that remove it when it lands or stops. One actor value per way it flies:

```cpp
const ScriptKit::Value<int> WasX;   // a ball's own: where it was a tick ago
const ScriptKit::Value<int> WasY;

// Removed on the tick after its strike lands, and on a tick it stands where it stood the tick before.
const ScriptKit::Script spent{.name = "spent", .on = CombatKit::Hit, .body = {ActorKit::remove()}};
const ScriptKit::Script roll{
    .name = "roll",
    .on = ActorKit::Enter,
    .body = {ScriptKit::loop({set(WasX, ActorKit::X), set(WasY, ActorKit::Y), ScriptKit::wait(1),
                              when(ActorKit::X == WasX && ActorKit::Y == WasY, {ActorKit::remove()})})}};

ActorKit::Actor Ball(retropp::Dir way) {
    return {.slot = "actors",
            .ownValues = {{Heading, way}, {WasX, 0}, {WasY, 0}},
            .scripts = {&roll, &spent},
            .mover = ActorKit::movedBy<TopDownMovement::Walker>(ballWalk, Heading),
            .parts = {CombatKit::Fighter{.strikes = {{.box = retropp::IntRect{.x = 0, .y = 0, .width = 8, .height = 8},
                                                      .hits = {Team::Enemy}, .payload = 2}}}}};
}
```

`ballWalk` is a `TopDownMovement::WalkerConfig` with a `speed` of 2, a small collision box, and the ball's
frames. The thrower spawns the one for the way it faces, from a script on a trigger your game raises with
that side:

```cpp
enum class Cue : std::uint8_t { Throw };
constexpr ScriptKit::Trigger Throw{Cue::Throw};

ScriptKit::Script ThrowTo(std::string_view name, ActorKit::Side side, retropp::Dir way, retropp::Vec2i offset) {
    return {.name = name, .on = Throw, .from = side, .body = {ActorKit::spawn(Ball(way), offset)}};
}
```

```cpp
// The thrower's scripts:
.scripts = {ThrowTo("throw left", ActorKit::Left, retropp::Dir::Left, {.x = -8, .y = 4}),
            ThrowTo("throw right", ActorKit::Right, retropp::Dir::Right, {.x = 16, .y = 4}),
            ThrowTo("throw up", ActorKit::Above, retropp::Dir::Up, {.x = 4, .y = -8}),
            ThrowTo("throw down", ActorKit::Below, retropp::Dir::Down, {.x = 4, .y = 16})},
```

```cpp
// Each tick, on the press, before scene.tick: the side the hero faces.
if (input.toss) {
    state.scene.actors().raise(hero, Throw, sideFacing(state.scene.actors().facing(hero)));
}
```

`input.toss` is a `bool` of your input, true on the press, and `sideFacing` your function from a
`retropp::Dir` to an `ActorKit::Side`: `Dir::Left` to `ActorKit::Left`, `Dir::Up` to `ActorKit::Above`,
and so on. The gym throws its medicine ball this way ([gym.md](gym.md#5-the-scripts)).

- **A raised trigger starts the scripts whose `from` is its side,** so the four throws differ by `from`
  alone ([actors.md](actors.md#raise)).
- **The ball takes part from the tick after its spawn,** and its `Enter` script starts on that tick.
- **Spawn it clear of the thrower's feet** if the thrower is solid; a ball spawned on solid ground stands,
  and `roll` removes it.

## Give a hit knockback and invincibility

Knockback is the strike's to declare, and invincibility the body's to withstand:

```cpp
const CombatKit::Strike touch{.box = kFrame,
                              .hits = {Team::Hero},
                              .payload = 1,
                              .knockback = {.pixels = 8, .ticks = 8}};   // 8 px away from the striker, a pixel a tick
const CombatKit::Body heroBody{.box = kFrame, .team = Team::Hero, .invincible = 48};   // 48 ticks out of play
```

| After the hit | The hero |
|---|---|
| the next 8 walks | is pushed a pixel each away from the slime, against walls, facing as it faced |
| the next 48 ticks | its body is out of play: every strike passes over it |
| tick 49, still on the slime | its body is back in play, and the slime's strike hits it again |

`stun` stands the struck too, its moves waiting, and `hitstop` stops both actors; each is off at its
default ([combat-kit.md](combat-kit.md#strike)).

- **Knockback pushes,** so the struck actor's mover has a `push`: TopDownMovement's walkers have one
  ([movers.md](movers.md#a-mover-of-your-own)). An actor with an empty mover is pushed outright, through
  walls.
- **Show the invincibility** with a flicker ([Flicker an invincible actor](#flicker-an-invincible-actor)).

## Freeze the stopped on ActorKit alone

On the scene, the scene freezes an actor in hitstop. A game on ActorKit alone freezes each stopped fighter
itself, before each tick:

```cpp
for (const ActorKit::Id id : state.actors.ids()) {
    if (state.fighters.has(id)) {
        if (state.fighters.stopped(id)) {
            state.actors.freeze(id);
        } else {
            state.actors.wake(id);
        }
    }
}
ActorKit::tick(state.actors, config, state.camera, input, state);
CombatKit::tick(state.fighters, state.actors, config, input, state);
```

`state.fighters` is the `CombatKit::Fighters` beside `state.actors`.

- **This loop wakes every fighter out of hitstop,** a fighter you froze for another reason included. Keep
  your own record of those, and leave them frozen.
- **A frozen fighter's hitstop counts down,** so the stop ends ([combat-kit.md](combat-kit.md#stopped-and-stunned)).

## Draw a weapon during a move

Read the fighter's move as the frame is built, and add the weapon's sprite at the actor's slot through the
scene's `dress` function:

```cpp
frame.layers = state.scene.layers(state, [&](WorldKit::Place, std::string_view slot, LayerKit::Sprites sprites) {
    const std::optional<CombatKit::Playing> move =
        state.scene.fighters().has(hero) ? state.scene.fighters().active(hero) : std::nullopt;
    if (slot == "actors" && move && move->phase == CombatKit::Phase::Active) {
        const retropp::Vec2i at = state.scene.actors().position(hero);
        const retropp::IntRect reach = CombatKit::faced(bladeReach, state.scene.actors().facing(hero));
        sprites.push_back(retropp::Sprite{.key = "sword",
                                          .x = at.x + reach.x,
                                          .y = at.y + reach.y,
                                          .z = at.y + 16,   // in front of the hero's feet
                                          .size = {.width = reach.width, .height = reach.height},
                                          .atlas = swordSheet.atlasId,
                                          .tile = swordSheet[0].tile,
                                          .palette = swordPalette});
    }
    return sprites;
});
```

`bladeReach` is the strike's `CombatKit::Faced`, `swordSheet` a `retropp::AtlasManifest` holding the
blade, and `swordPalette` its `retropp::PaletteId`. A sprite of the slot sorts by its `z` among the actors'.

- **`has` first.** A frame drawn before the hero's first tick finds its row still to be made, and
  `active` throws for an actor whose row is still to be made.
- **`dress` is called for each area on screen** and each of its slots; check the place too in a world with
  more than one area on screen at once.
- **Turn the art for each facing** with the sprite's `rotation`, or pick a slot per facing.

## Flicker an invincible actor

Drop the actor's sprite on every other few ticks of its invincibility, in the scene's `dress` function:

```cpp
frame.layers = state.scene.layers(state, [&](WorldKit::Place, std::string_view, LayerKit::Sprites sprites) {
    const CombatKit::Fighters& fighters = state.scene.fighters();
    if (fighters.has(hero)) {
        const std::optional<CombatKit::Elapsed> out = fighters.invincible(hero);
        if (out && (out->elapsed / 4) % 2 == 1) {
            const std::string key = state.scene.actors().key(hero);
            std::erase_if(sprites, [&](const retropp::Sprite& sprite) { return sprite.key.value == key; });
        }
    }
    return sprites;
});
```

| Ticks of the invincibility | The hero |
|---|---|
| 0 to 3 | drawn |
| 4 to 7 | gone |
| 8 to 11 | drawn |
| … and so on, to the end | drawn once it is over |

- **The actor's key finds its sprite** among the slot's ([drawing.md](drawing.md#keys)).
- **Change the 4** for a faster or slower flicker.

## Read the hits of a tick

After each `scene.tick`, read the contacts the fighters report: one per strike meeting a body, on the tick
they first meet:

```cpp
(void)state.scene.tick(input, state);
for (const CombatKit::Contact& contact : state.scene.fighters().contacts()) {
    if (contact.striker == hero) {
        ++state.hits;   // the hero landed one
    }
    if (contact.struck == hero) {
        ++state.hurts;   // the hero took one
    }
}
```

`hits` and `hurts` are `int` members of your state.

| A `Contact`'s field | Holds |
|---|---|
| `striker`, `struck` | the actors' ids |
| `strike`, `body` | which of the striker's strikes and the struck's bodies |
| `from` | the way from the struck toward the striker |
| `payload` | the strike's payload |

- **Read them after the tick and before the next.** `contacts()` holds the last tick's alone.
- **Play a hit sound, shake the screen, or count a combo** from them; anything slower belongs in the
  actors' `Hurt` and `Hit` scripts ([combat-kit.md](combat-kit.md#hit-hurt-on)).

## Buffer a press by hand

A press during a move outside its cancel window is passed over. Keep it in your state for a few ticks, and
hand it on until a move starts:

```cpp
// In your state:  int attackKept = 0;   the ticks a press of Attack is kept

Input input = readInput(in);
if (input.attack) {
    state.attackKept = 8;   // keep a press for 8 ticks
}
input.attack = state.attackKept > 0;
(void)state.scene.tick(input, state);

const std::optional<CombatKit::Playing> move = state.scene.fighters().active(hero);
if (move && move->tick == 0) {
    state.attackKept = 0;   // the press started a move
} else if (state.attackKept > 0) {
    --state.attackKept;
}
```

`readInput` is your function from the engine's input to your `Input`, and `in` the tick's
`retropp::InputState`.

| Press | Result |
|---|---|
| between moves | the move starts that tick |
| 5 ticks before the move playing ends | the next move starts the tick after it ends |
| 10 ticks before the move playing ends | the press runs out first; the next press starts the move |

- **Motion inputs** — a quarter circle and the like — are the same in your input code: read the pad's
  last few ticks, and set a start's member on the tick the motion completes.
