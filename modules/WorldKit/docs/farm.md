# The farm

This page walks through the module's second program, a farmyard of three areas — a yard, a field, and a
pond — run by the [scene](scene.md), as the [castle](getting-started.md) is. Beside what the castle shows,
the farm shows a movement module's walkers plugged into the scene; two actor slots in every area; values,
commands, and script functions of the game's own; a custom shader run on an actor's sprite; and actors
hidden at the edge of their reach and brought back by the program.

| Actor | Where | What it does |
|---|---|---|
| the hero | starts in the yard | walks by the arrow keys, WASD, or a d-pad; presses Interact with X or a pad's A button; and is followed by the camera |
| the bell | the yard | rings for a second when the hero presses Interact standing below it |
| the dog | the yard, by its kennel | sleeps until the hero comes near, and from then on trots to the bell and back when it rings |
| the gate | the yard's east fence | opens and shuts with Interact, and is solid while shut |
| the puddle | the yard | splashes while the hero stands in it |
| the cat | the yard, against the south fence | bolts out through the gap when the hero comes near, and is back in its place the next time the hero walks into the yard |
| four hens | the field | scatter when the camera comes into the field, wander, and lay three eggs each, then go to roost out through the field's gate; the bell calls them back |
| the eggs | where the hens lay them | are picked up when the hero walks onto them |
| the pond | south of the yard | ripples out from the hero's feet with every step the hero takes in it |

The source is [`examples/farm/farm.cpp`](../examples/farm/farm.cpp), with the farm's names in
[`examples/farm/farm.h`](../examples/farm/farm.h), its scripts in
[`examples/farm/scripts/`](../examples/farm/scripts/), the pond's shader in
[`examples/farm/shaders/`](../examples/farm/shaders/), and its art in
[`examples/farm/assets/`](../examples/farm/assets/). It builds as the `WorldKit-example-farm` target, and
the code on this page is taken from those files.

## Contents

- [1. Build it](#1-build-it)
- [2. Run it](#2-run-it)
- [3. The art](#3-the-art)
- [4. The world, with who lives where](#4-the-world-with-who-lives-where)
- [5. The actors](#5-the-actors)
- [6. The farm's names](#6-the-farms-names)
- [7. The scripts](#7-the-scripts)
- [8. The input, the state, and the config](#8-the-input-the-state-and-the-config)
- [9. The scene](#9-the-scene)
- [10. The tick](#10-the-tick)
- [11. Drawing it](#11-drawing-it)
- [12. The pond's ripples](#12-the-ponds-ripples)
- [13. Where to go next](#13-where-to-go-next)

## 1. Build it

The program needs the engine as the CMake target `retropp::engine`; LayerKit, CameraKit, and ScriptKit, so
that WorldKit defines `ActorKit::ActorKit` and `CombatKit::CombatKit`, which the scene runs; and TopDownMovement, whose walkers
move its actors. Add ScriptKit and TopDownMovement before WorldKit, and turn the examples on:

```cmake
add_subdirectory(engine)
add_subdirectory(modules/ScriptKit)
add_subdirectory(modules/LayerKit)
add_subdirectory(modules/TopDownMovement)
add_subdirectory(modules/CameraKit)
set(WORLDKIT_BUILD_EXAMPLES ON CACHE BOOL "" FORCE)
add_subdirectory(modules/WorldKit)
```

```sh
cmake -S . -B build
cmake --build build --target WorldKit-example-farm
```

The executable lands in the build tree under `modules/WorldKit/`. WorldKit's `CMakeLists.txt` calls the
engine's `retropp_autocompile_shaders` for the target, which compiles the pond's shader into the
executable ([12. The pond's ripples](#12-the-ponds-ripples)). The engine's `docs/guide/build-and-consume.md`
covers building the engine.

## 2. Run it

The window shows a fenced yard: a kennel in the top-left corner with a dog asleep beside it, a bell at
the top, a puddle at the bottom-left, a gray cat at the bottom-right against the south fence, a gate in
the east fence, a gap in the south fence, and the hero.

| Do this | What you see |
|---|---|
| Hold a direction | The hero walks, and stops at the fence, the kennel, the bell, the dog, and the shut gate. |
| Stand below the bell, face it, and press X | The bell swings for a second. |
| Press X at the bell from its side | The bell stays still. |
| Walk to within 24 pixels of the dog | The dog wakes and stands up. |
| Ring the bell with the dog awake | The dog trots right, stops beside the bell for two seconds, and trots back to its kennel. |
| Stand in the puddle | The puddle splashes for as long as the hero stands in it, drawn under the hero's feet. |
| Walk toward the cat | Once the hero is within 24 pixels, the cat runs west along the fence to the gap, down through it, and is gone. |
| Once the cat is gone, walk out of the yard and back in | The cat sits in its place again. |
| Face the gate and press X | The gate opens. Press X again and it shuts. |
| Walk through the open gate | The screen scrolls to the field. Four hens run for half a second, each its own way, then start to wander. |
| Wait in the field | Every four seconds each hen lays an egg, until it has laid three. At the end of the round after its third egg, each hen walks to the rows of the field's gate, out through it, and is gone: all four within about 18 seconds of the camera coming into the field. |
| Walk onto an egg | The egg is gone, and an egg is added to the row along the top of the screen. |
| Leave the field and come back later | The hens have gone on wandering, laying, and roosting while the camera was away. |
| Ring the bell once the hens are gone | Every hen that went to roost is back in the field, where it started. Walk into the field, and they scatter, wander, and lay three eggs each again. |
| Walk through the gap in the yard's south fence | The screen scrolls down to the pond. |
| Walk through the pond | Each step sends a ring of ripples out from the hero's feet. The rings of several steps spread over each other and fade. |

Close the window to quit.

## 3. The art

`examples/farm/assets/` holds three sheets, fifteen palette images, and each area's two maps.

| File | Size | Contents |
|---|---|---|
| `maps/<area>/tiles.png` | 20 × 16, 40 × 24, 20 × 16 | each area's tile map, `yard`, `field`, and `pond`: one 8-bit gray pixel per cell, the fence 64, the kennel 128, the grass 255 |
| `maps/<area>/collision.png` | the same | each area's collision map: the fence and the kennel 0, solid; the grass 255, open |
| `tiles.png` | 24 × 8 | three 8 × 8 cells: grass, fence, kennel |
| `sprites.png` | 128 × 80 | 16 × 16 frames, eight to a row. A row each of walking frames for the hero, the dog, and the hen: two facing down, two up, two left, two right. The fourth row holds the sleeping dog, the bell still and swinging, the gate shut and open, the puddle still and splashing, and the egg. The fifth row is the cat's walking frames, in the same order as the others. |
| `pond.png` | 128 × 128 | one slot: the pond, 128 × 80, in its middle rows, with glints and dark specks on the water |
| `palettes/*.png` | 4 × 1 each | the colors of the grass, the field, the fence, the kennel, the hero, the dog, the bell, the gate, the puddle, the egg, four hens, and the cat |

The sheets are indexed PNGs: each pixel is a palette index, and a palette image supplies the colors. The
four hens share the hen's frames through four palettes, and the pond is drawn through the puddle's.

The program reads the files from the directory `WORLDKIT_FARM_ASSETS` names, which WorldKit's
`CMakeLists.txt` defines, and loads them with the engine's `loadAtlasFromMemory`:

```cpp
.sprites = renderer.loadAtlasFromMemory(readAsset("sprites.png"), retropp::AssetDimensions{.width = 16, .height = 16},
                                        retropp::ContentKind::Tileset, retropp::ReadOrder::LeftRightThenDown,
                                        /*count=*/40, retropp::TransparentIndices::of({0})),
.pond = renderer.loadAtlasFromMemory(readAsset("pond.png"), retropp::AssetDimensions{.width = 128, .height = 128},
                                     retropp::ContentKind::Tileset, retropp::ReadOrder::LeftRightThenDown,
                                     /*count=*/1, retropp::TransparentIndices::of({0})),
```

An enum names the sprite sheet's slots:

```cpp
enum Sprite : std::size_t {
    kHeroWalk = 0,
    kDogWalk = 8,
    kHenWalk = 16,
    kDogAsleep = 24,
    kBellStill,
    kBellSwinging,
    kGateShut,
    kGateOpen,
    kPuddleStill,
    kPuddleSplashing,
    kEgg,
    kCatWalk = 32,
};
```

The engine's `docs/guide/images-and-transparency.md` covers sheets and `docs/guide/tiles-and-color.md`
covers palettes.

## 4. The world, with who lives where

The world is one layout of three areas, each with a ground layer, a collision map, two actor slots, its
openings, and the actors that start in it. Each area's maps are read from its two map PNGs with the
engine's `loadMapPngFromMemory`, and their values name what a cell is:

```cpp
enum class Cell : std::uint16_t { Fence = 64, Kennel = 128, Grass = 255 };
```

```cpp
enum class Collision : std::uint16_t { Solid = 0, Open = 255 };
```

```cpp
AreaMaps loadArea(const std::string& area) {
    return AreaMaps{.tiles = retropp::loadMapPngFromMemory(readAsset("maps/" + area + "/tiles.png")),
                    .collision = retropp::loadMapPngFromMemory(readAsset("maps/" + area + "/collision.png"))};
}
```

```cpp
struct Maps {
    AreaMaps yard = loadArea("yard");
    AreaMaps field = loadArea("field");
    AreaMaps pond = loadArea("pond");
};
```

`AreaMaps` is the program's own: an area's tile map, `tiles`, drawn as the ground, and its collision map,
`collision`, which says what is solid. The world, with every actor in it:

```cpp
WorldKit::World FarmWorld(const Maps& maps, const Art& art) {
    using WorldKit::Side;
    using WorldKit::Transition;
    std::vector<WorldKit::AreaActor> hens;
    for (const HenStart& hen : kHens) {
        hens.push_back({.name = std::string{hen.name},
                        .actor = Hen(art, art.*hen.colors, hen.flees),
                        .at = hen.at,
                        .atEdge = WorldKit::AtEdge::Hide});
    }
    return WorldKit::World{
        .layouts = {WorldKit::Layout{
            .name = "farm",
            .areas = {
                WorldKit::Area{.name = "yard",
                               .layers = {{.name = "ground", .tiles = &maps.yard.tiles, .art = Ground(art, art.grass), .z = kGroundZ}},
                               .actorSlots = {{.name = "underfoot", .z = kUnderfootZ}, {.name = "actors", .z = kActorsZ}},
                               .collision = &maps.yard.collision,
                               .openings = {{.name = "gate", .side = Side::East, .span = {7, 8},
                                             .transition = Transition::Scroll,
                                             .leadsTo = {.area = Area::Field, .opening = "gate"}},
                                            {.name = "gap", .side = Side::South, .span = {9, 10},
                                             .transition = Transition::Scroll,
                                             .leadsTo = {.area = Area::Pond, .opening = "gap"}}},
                               .actors = {{.actor = Bell(art), .at = {.x = kBellX, .y = 16}},
                                          {.actor = Dog(art), .at = {.x = kKennelX, .y = 16}},
                                          {.actor = Gate(art), .at = {.x = 152, .y = 56}},
                                          {.actor = Puddle(art), .at = {.x = 32, .y = 96}},
                                          {.name = "cat", .actor = Cat(art), .at = kCatSpot,
                                           .atEdge = WorldKit::AtEdge::Hide}}},
                WorldKit::Area{.name = "field",
                               .layers = {{.name = "ground", .tiles = &maps.field.tiles, .art = Ground(art, art.field), .z = kGroundZ}},
                               .actorSlots = {{.name = "underfoot", .z = kUnderfootZ}, {.name = "actors", .z = kActorsZ}},
                               .collision = &maps.field.collision,
                               .openings = {{.name = "gate", .side = Side::West, .span = {11, 12},
                                             .transition = Transition::Scroll,
                                             .leadsTo = {.area = Area::Yard, .opening = "gate"}}},
                               .actors = hens},
                WorldKit::Area{.name = "pond",
                               .layers = {{.name = "ground", .tiles = &maps.pond.tiles, .art = Ground(art, art.grass), .z = kGroundZ}},
                               .actorSlots = {{.name = "underfoot", .z = kUnderfootZ}, {.name = "actors", .z = kActorsZ}},
                               .collision = &maps.pond.collision,
                               .openings = {{.name = "gap", .side = Side::North, .span = {9, 10},
                                             .transition = Transition::Scroll,
                                             .leadsTo = {.area = Area::Yard, .opening = "gap"}}},
                               .actors = {{.actor = PondActor(art), .at = {.x = 16, .y = 4}}}},
            },
            .cellSize = kCell,
            .open = Collision::Open,
            .view = kView,
            .scrollAligns = true,
        }},
        .actors = {{.name = "hero", .actor = Hero(art), .in = {.layout = Layout::Farm, .area = Area::Yard},
                    .at = kHeroStart}},
    };
}
```

**The areas.** The layout is named `"farm"`; its areas `"yard"`, `"field"`, and `"pond"`; and its
`scrollAligns` is on, so the scroll into the field also lines the view up within the field. Every area has
the actor slots `"underfoot"` at depth 5 and `"actors"` at depth 10, over the ground at depth 0: an actor's
`slot` names one, and the slot's depth is where its sprite is drawn.

| Area | Map | Openings |
|---|---|---|
| the yard | 20 × 16 cells of 8 pixels: one screen | a gate in the east fence to the field, a gap in the south fence to the pond |
| the field | 40 × 24: larger than the screen | a gate in the west fence back to the yard |
| the pond | 20 × 16: one screen | a gap in the north fence back to the yard |

**Who lives where.** Where an entry is written is how far its actor may roam, its reach:

| Actor | Written in | Reach | Its settings |
|---|---|---|---|
| the hero | the world's `actors`, named `"hero"`, starting in the yard | anywhere | — |
| the bell, the dog, the gate, and the puddle | the yard's `actors` | the yard | — |
| the cat | the yard's `actors`, named `"cat"` | the yard | `atEdge = Hide`: hidden at the edge of its reach |
| the four hens | the field's `actors`, each named | the field | `atEdge = Hide` |
| the pond | the pond's `actors` | the pond | — |

`at` is the actor's top-left in its area's pixels. A name is how the program finds an actor in the scene:
the hero to follow, and the cat and each hen to bring back. Every actor is awake all the time, the
default `awakeWhen`, so the hens go on in the field while the camera is elsewhere.

The hens' entries are built from one table, which also holds the place the program brings each hen back to:

```cpp
struct HenStart {
    std::string_view name;
    retropp::PaletteId Art::*colors;
    retropp::Dir flees;
    retropp::Vec2i at;
};

constexpr std::array<HenStart, 4> kHens{{
    {.name = "brown hen", .colors = &Art::henBrown, .flees = retropp::Dir::Left, .at = {.x = 80, .y = 56}},
    {.name = "white hen", .colors = &Art::henWhite, .flees = retropp::Dir::Up, .at = {.x = 136, .y = 112}},
    {.name = "black hen", .colors = &Art::henBlack, .flees = retropp::Dir::Right, .at = {.x = 216, .y = 80}},
    {.name = "gold hen", .colors = &Art::henGold, .flees = retropp::Dir::Down, .at = {.x = 176, .y = 88}},
}};
```

`colors` names a palette member of `Art`, and `art.*hen.colors` reads it, since the table is a constant and
the palettes are loaded at run time. `WorldKit::validate(world)` is called once after building the world, and
checks the openings and the entries alike ([areas.md](areas.md#validate)).

## 5. The actors

Each actor is a value, made by a function from the loaded art. The ones that walk move with
TopDownMovement's walkers, handed to ActorKit with `movedBy` ([movers.md](movers.md)).

The hero is an `InputWalker` the pad steers:

```cpp
constexpr retropp::Vec2i kHeroStart{.x = 72, .y = 96};
constexpr retropp::IntRect kHeroFeet{.x = 3, .y = 10, .width = 10, .height = 6};

ActorKit::Actor Hero(const Art& art) {
    return {.slot = "actors",
            .solid = true,
            .mover = ActorKit::movedBy<TopDownMovement::InputWalker>(Walk(art, kHeroWalk, art.hero, kHeroFeet),
                                                                     &Input::move),
            .actions = {{Action::Interact, &Input::interact}},
            .setsOff = {ActorKit::On::Touch, ActorKit::On::Near}};
}
```

| Field | Value | Meaning |
|---|---|---|
| `slot` | `"actors"` | drawn at the `"actors"` slot |
| `solid` | `true` | the dog stops at the hero; the cat and the hens walk through it, by their own `solidToPlayer` |
| `mover` | an `InputWalker`, driven by `Input::move` | the pad steers it. `Walk(…)` builds its `WalkerConfig`: the hero's row of the sheet, its palette, and `kHeroFeet`, a 10 × 6 collision box at its feet. |
| `actions` | Interact, driven by `Input::interact` | pressing X performs Interact on the actor the hero faces |
| `setsOff` | `Touch` and `Near` | the hero's body sets off the touch scripts of the puddle, the eggs, and the pond; and the near scripts of the dog and the cat |

The gate is an object: it has a box and an empty `mover`. Its solidity and its look both follow
`GateOpen`:

```cpp
ActorKit::Actor Gate(const Art& art) {
    return {.slot = "actors",
            .box = {.x = 0, .y = 0, .width = 8, .height = 16},
            .solid = !GateOpen,
            .look = {{GateOpen, LookOf(art, kGateOpen, art.gate)}, {LookOf(art, kGateShut, art.gate)}},
            .scripts = {toggle(GateOpen)}};
}
```

The dog owns two values, shows its sleeping look until it is awake, and is moved by a `Walker` its
`Heading` drives:

```cpp
ActorKit::Actor Dog(const Art& art) {
    return {.slot = "actors",
            .solid = true,
            .ownValues = {{Awake, false}, {Heading, retropp::Dir::None}},
            .look = {{!Awake, LookOf(art, kDogAsleep, art.dog)}},
            .scripts = {&wake, &answer},
            .mover = ActorKit::movedBy<TopDownMovement::Walker>(
                Walk(art, kDogWalk, art.dog, {.x = 2, .y = 8, .width = 12, .height = 8}), Heading)};
}
```

While `Awake` is false the look applies; once it is true, the dog shows its walker's frame.

A hen is a function of its colors and the way it flees, so the four hens are four calls:

```cpp
ActorKit::Actor Hen(const Art& art, retropp::PaletteId colors, retropp::Dir flees) {
    return {.slot = "actors",
            .solid = true,
            .solidToPlayer = false,
            .ownValues = {{Heading, retropp::Dir::None}, {Laid, 0}},
            .scripts = {scatter(flees), wander(flees), lay(Egg(art))},
            .mover = ActorKit::movedBy<TopDownMovement::Walker>(Walk(art, kHenWalk, colors, kSmallFeet), Heading)};
}
```

A hen is solid, so the hero stops against it. Its `solidToPlayer` is false, so its own walk goes through
the hero: a hero standing in a hen's way is walked through ([actors.md](actors.md#actor)).

The cat is passable and its `solidToPlayer` is false, so the cat and the hero walk through each other. Its
one script is `bolt`:

```cpp
ActorKit::Actor Cat(const Art& art) {
    return {.slot = "actors",
            .solidToPlayer = false,
            .ownValues = {{Heading, retropp::Dir::None}},
            .scripts = {&bolt},
            .mover = ActorKit::movedBy<TopDownMovement::Walker>(Walk(art, kCatWalk, art.cat, kSmallFeet), Heading)};
}
```

```cpp
constexpr retropp::Vec2i kCatSpot{.x = 120, .y = 105};
```

`kCatSpot` puts the cat's feet against the south fence, east of the gap, and more than 24 pixels from
where the hero starts and from where it comes into the yard through the gate and through the gap, so the
cat sits still until the hero walks toward it.

The pond lies under the hero's feet, and its box is the water:

```cpp
ActorKit::Actor PondActor(const Art& art) {
    return {.slot = "underfoot",
            .box = {.x = 8, .y = 32, .width = 112, .height = 64},
            .ownValues = {{SteppedX, 0}, {SteppedY, 0}},
            .look = ActorKit::lookOf(art.pond, 0, art.puddle),
            .scripts = {&splash}};
}
```

The water is the middle 80 rows of the pond's 128-pixel art, so the box starts 32 pixels down. The bell,
the puddle, and the egg are objects like the gate. The puddle's and the pond's `slot` is `"underfoot"`,
which is how they are drawn under the hero. [actors.md](actors.md#actor) covers every field.

## 6. The farm's names

`farm.h` declares what the scripts are written in, and every script file includes it.

```cpp
// The farm's values: one instance each, kept in its state and bound there.
inline const ScriptKit::Value<bool> GateOpen;    // the gate to the field stands open
inline const ScriptKit::Value<bool> BellRung;    // the bell is ringing

// The farm's first command: count an egg as picked up. A command is done once for every script that asks,
// so three eggs picked up on one tick count as three; farm.cpp has the handler.
inline const ScriptKit::Command Collect{"collect"};
inline ScriptKit::Entry collect() { return Collect(); }

// The farm's second command: ripple the asking actor's sprite from a point in the sprite's own art
// pixels, `x` across and `y` down from its top-left. farm.cpp has the handler.
inline const ScriptKit::Command Ripple{"ripple"};
inline ScriptKit::Entry ripple(ScriptKit::Expr<int> x, ScriptKit::Expr<int> y) { return Ripple(x, y); }
```

```cpp
// Values an actor owns: each actor that lists one in its ownValues holds its own instance.
inline const ScriptKit::Value<bool> Awake;            // the dog's
inline const ScriptKit::Value<bool> Splashing;        // the puddle's
inline const ScriptKit::Value<int> Laid;              // each hen's: the eggs it has laid
inline const ScriptKit::Value<retropp::Dir> Heading;  // the dog's, each hen's, and the cat's: where its walker heads
inline const ScriptKit::Value<int> SteppedX;          // the pond's: where the hero stood at its last ripple
inline const ScriptKit::Value<int> SteppedY;
```

| Kind | Names | Where the worth is kept |
|---|---|---|
| the farm's values | `GateOpen`, `BellRung` | in the program's state, one of each |
| values an actor owns | `Awake`, `Splashing`, `Laid`, `Heading`, `SteppedX`, `SteppedY` | in each actor that lists the value |
| commands | `Collect`, `Ripple` | the program's handlers: one adds to its egg count, the other starts a ripple |

The places the hens and the cat head for, in their areas' pixels, and the feet they line up by:

```cpp
// The field's gate, the opening in its west fence: the pixel rows from kFieldGateTop up to kFieldGateBottom.
inline constexpr int kFieldGateTop = 88;
inline constexpr int kFieldGateBottom = 104;

// The yard's gap, the opening in its south fence: the pixel columns from kGapLeft up to kGapRight.
inline constexpr int kGapLeft = 72;
inline constexpr int kGapRight = 88;

// The feet of a hen and of the cat: the box each one's walker collides with, from the top-left of its frame.
inline constexpr retropp::IntRect kSmallFeet{.x = 3, .y = 9, .width = 10, .height = 6};
```

The farm's scripts start on ActorKit's own triggers, which `farm.h` brings into its namespace:

```cpp
using ActorKit::Becomes;    // a value goes from false to true
using ActorKit::Enter;      // the camera comes into the actor's area
using ActorKit::Interact;   // the hero, facing the actor, presses Interact
using ActorKit::Near;       // the hero comes within a distance
using ActorKit::Touch;      // the hero walks onto the actor
```

[scripts.md](scripts.md#values) covers the kinds of value and
[triggers.md](triggers.md#actorkits-own-triggers) the triggers.

## 7. The scripts

Each script is a file in `examples/farm/scripts/`.

| Script | On | What it does |
|---|---|---|
| `ring` | `Interact`, from below | sets `BellRung`, waits a second, and clears it |
| `wake` | `Near(24)` | sets the dog's `Awake` |
| `answer` | `Becomes(BellRung)`, when `Awake` | steers the dog to the bell, waits two seconds, and steers it back |
| `toggle(value)` | `Interact` | flips the value it is handed |
| `pressWhile(pressed, held)` | `Touch` | sets `pressed`, waits while `held` holds, and clears `pressed` |
| `scatter(flees)` | `Enter` | heads the hen one way for half a second |
| `wander(first)` | `Enter` | after a second, walks the hen round in legs, turning clockwise, until a round ends with three eggs laid; then steers it out through the field's gate |
| `lay(egg)` | `Enter` | every four seconds spawns an egg, until the hen's `Laid` counts three |
| `pickUp` | `Touch` | asks for `Collect`, and removes the egg |
| `splash` | `Touch` | while the hero is in the pond, asks for `Ripple` at the hero's feet each time the hero has moved |
| `bolt` | `Near(24)` | steers the cat along the fence to the yard's gap, and out through it |

The bell's script is a constant:

```cpp
inline const ScriptKit::Script ring{
    .name = "ring",
    .on = Interact,
    .from = ActorKit::Below,
    .body = {
        set(BellRung, true), wait(1s), set(BellRung, false),
    },
};
```

`from` keeps it to an actor standing below the bell. The bell's look reads `BellRung`, so the bell swings
for the second the value is true; for that second the program also calls the roosting hens home
([10. The tick](#10-the-tick)).

The dog's `answer` starts when `BellRung` becomes true, for a dog that is awake. It steers the dog's
walker through the dog's own `Heading`, and reads where the dog is from `ActorKit::X`:

```cpp
inline const ScriptKit::Script answer{
    .name = "answer",
    .on = Becomes(BellRung),
    .when = Awake,
    .body = {
        loopWhile(ActorKit::X < kBellX - 16, {set(Heading, retropp::Dir::Right), wait(1)}),
        set(Heading, retropp::Dir::None),
        wait(2s),
        loopWhile(ActorKit::X > kKennelX, {set(Heading, retropp::Dir::Left), wait(1)}),
        set(Heading, retropp::Dir::None),
    },
};
```

The bell and the dog share the value alone: the bell's script sets `BellRung`, and the dog's script starts
on it.

The puddle's script is a function, so any actor can list it with values of its own:

```cpp
inline ScriptKit::Script pressWhile(ScriptKit::Value<bool> pressed, ScriptKit::Value<bool> held) {
    return {
        .name = "press",
        .on = Touch,
        .body = {set(pressed, true), waitWhile(held), set(pressed, false)},
    };
}
```

The puddle lists `pressWhile(Splashing, ActorKit::Touched)`: touched, it sets its own `Splashing`, and
clears it when `ActorKit::Touched` turns false. [scripts.md](scripts.md#share-a-script-with-a-function)
covers script functions.

An egg's script counts the egg and removes it:

```cpp
inline const ScriptKit::Script pickUp{
    .name = "pick up",
    .on = Touch,
    .body = {collect(), ActorKit::remove()},
};
```

The count is a command, so every egg picked up on one tick is counted
([scripts.md](scripts.md#count-with-a-command)).

A hen's `wander` is its day, from its rounds to its roost:

```cpp
inline ScriptKit::Script wander(retropp::Dir first) {
    // One round: a leg each way, starting with `first`.
    ScriptKit::Body round;
    retropp::Dir way = first;
    for (int leg = 0; leg < 4; ++leg) {
        round.push_back(set(Heading, way));
        round.push_back(wait(700ms));
        round.push_back(set(Heading, retropp::Dir::None));
        round.push_back(wait(900ms));
        way = clockwise(way);
    }
    return {
        .name = "wander",
        .on = Enter,
        .body = {
            wait(1s),
            loopWhile(Laid < 3, std::move(round)),
            // To roost: down or up until the hen's feet are within the gate's rows, then out through it.
            loopWhile(ActorKit::Y + kSmallFeet.y < kFieldGateTop, {set(Heading, retropp::Dir::Down), wait(1)}),
            loopWhile(ActorKit::Y + kSmallFeet.y + kSmallFeet.height > kFieldGateBottom,
                      {set(Heading, retropp::Dir::Up), wait(1)}),
            set(Heading, retropp::Dir::Left),
            waitWhile(Heading == retropp::Dir::Left),
        },
    };
}
```

| Part | What it does |
|---|---|
| `loopWhile(Laid < 3, std::move(round))` | walks rounds of four legs, each 700 ms walking and 900 ms standing, and checks `Laid` as each round begins; `lay` counts the eggs into it |
| the two `loopWhile`s on `ActorKit::Y` | steer the hen down or up a pixel a tick until its feet, `kSmallFeet` below its top-left, are within the gate's rows 88 to 103 |
| `set(Heading, retropp::Dir::Left)` | walks it west along the gate's rows and out through the gate |
| `waitWhile(Heading == retropp::Dir::Left)` | holds the script there: the scene hides the hen as it goes through the gate, and the hen waits, hidden, until the program brings it back with its `Heading` set to `Dir::None`; the wait then ends, and the script with it |

The field's gate leads outside the hen's reach, so with `atEdge = Hide` its walk goes through the gate and
the scene hides it there ([scene.md](scene.md#the-edge-of-a-reach)). The four hens start their days on
the same `Enter` and lay on the same four-second beat, so they roost one after another, as each finishes
its round.

The cat's `bolt` heads for the yard's gap the same way:

```cpp
inline const ScriptKit::Script bolt{
    .name = "bolt",
    .on = Near(24),
    .body = {
        loopWhile(ActorKit::X + kSmallFeet.x < kGapLeft, {set(Heading, retropp::Dir::Right), wait(1)}),
        loopWhile(ActorKit::X + kSmallFeet.x + kSmallFeet.width > kGapRight, {set(Heading, retropp::Dir::Left), wait(1)}),
        set(Heading, retropp::Dir::Down),
        waitWhile(Heading == retropp::Dir::Down),
    },
};
```

| Part | What it does |
|---|---|
| `.on = Near(24)` | starts when the hero comes within 24 pixels of the cat |
| the two `loopWhile`s on `ActorKit::X` | steer the cat west or east a pixel a tick until its feet are within the gap's columns 72 to 87 |
| `set(Heading, retropp::Dir::Down)` | walks it south, out through the gap |
| `waitWhile(Heading == retropp::Dir::Down)` | holds the script while the cat is hidden, as `wander`'s last wait holds a hen's |

- **The cat and the hens walk through the hero.** Their `solidToPlayer` is false, so a hero standing in the
  way of a bolt or a roost is walked through; the fence and every other solid actor still stop them.
- **Each `loopWhile` looks once a tick.** `set` is written on the tick after the script asks, and
  `wait(1)` lets that tick's walk happen before the next look
  ([scripts.md](scripts.md#when-a-request-is-written)).

The pond's script runs for as long as the hero is in the water:

```cpp
inline const ScriptKit::Script splash{
    .name = "splash",
    .on = Touch,
    .body = {
        loopWhile(ActorKit::Touched,
                  {
                      when(ActorKit::PlayerX != SteppedX || ActorKit::PlayerY != SteppedY,
                           {
                               ripple(ActorKit::PlayerX + kFeetX - ActorKit::X,
                                      ActorKit::PlayerY + kFeetY - ActorKit::Y),
                               set(SteppedX, ActorKit::PlayerX),
                               set(SteppedY, ActorKit::PlayerY),
                           }),
                      wait(kStepTicks),
                  }),
    },
};
```

| Part | What it does |
|---|---|
| `loopWhile(ActorKit::Touched, …)` | keeps going while the hero overlaps the pond, and ends when the hero steps out; the next step in starts it again |
| `wait(kStepTicks)` | looks once every 8 ticks: one frame of the hero's walk |
| `when(… != SteppedX …)` | ripples when the hero has moved since the last ripple, so a hero standing still makes one |
| `ActorKit::PlayerX + kFeetX - ActorKit::X` | the middle of the hero's feet, less the pond's own position: a point in the pond's art pixels |

The camera follows the hero, which makes it the player ([9. The scene](#9-the-scene)), so `PlayerX` and
`PlayerY` are its position. The script asks for the `Ripple` command, and the program's handler and
shader draw the ripple ([12. The pond's ripples](#12-the-ponds-ripples)).

## 8. The input, the state, and the config

The program reads the engine's input once per tick into a plain value of its own:

```cpp
struct Input {
    TopDownMovement::DirectionalInput move;
    bool interact = false;
};

Input readInput(const retropp::InputState& in) {
    return Input{
        .move = TopDownMovement::readDirections(
            in, {.up = Action::Up, .down = Action::Down, .left = Action::Left, .right = Action::Right}),
        .interact = in.justPressed(Action::Interact),
    };
}
```

`move` drives the hero's walker and `interact` the hero's Interact action. `interact` is true on the tick
the button goes down, so one press performs the action once.

The state holds the scene, what the farm's values and commands are bound to, and the ripples running on
the pond:

```cpp
struct State {
    WorldKit::Scene scene;
    int eggs = 0;
    bool gateOpen = false;
    bool bellRung = false;
    std::vector<Rippling> ripples;
};
```

The config names the farm's values, its commands, and its Interact action:

```cpp
    const ScriptKit::Bindings<State> bindings{
        {GateOpen, &State::gateOpen},
        {BellRung, &State::bellRung},
    };
    const ActorKit::Handlers<State> handlers{
        {Collect, [](State& state, ActorKit::Id, const ScriptKit::Arguments&) { ++state.eggs; }},
        // A new ripple over the asking actor's sprite. With kRipplesAtOnce already running there, the oldest
        // of them makes room.
        {Ripple, [](State& state, ActorKit::Id asker, const ScriptKit::Arguments& arguments) {
             const auto mine = [asker](const Rippling& ripple) { return ripple.actor == asker; };
             if (static_cast<std::size_t>(std::count_if(state.ripples.begin(), state.ripples.end(), mine)) >=
                 kRipplesAtOnce) {
                 state.ripples.erase(std::find_if(state.ripples.begin(), state.ripples.end(), mine));
             }
             state.ripples.push_back({.actor = asker,
                                      .center = {.x = static_cast<float>(arguments.number(0)),
                                                 .y = static_cast<float>(arguments.number(1))}});
         }},
    };
    const ActorKit::Config config{.interactAction = Action::Interact, .bindings = &bindings, .handlers = &handlers};
```

| Field | Value | Meaning |
|---|---|---|
| `interactAction` | `Action::Interact` | the input action `ActorKit::Interact` stands for |
| `bindings` | `GateOpen` and `BellRung`, each bound to a member of `State` | where the farm's two values are kept |
| `handlers` | `Collect` and `Ripple` | what the program does when an egg's script asks to be counted, and when the pond's script asks for a ripple |
| `world` | left to the scene | the scene sets it to the world it runs |

The `Ripple` handler is handed the asking actor's id, the pond's, and records a new ripple on it at the
point the script worked out. [actors.md](actors.md#config) covers the config.

## 9. The scene

```cpp
    WorldKit::Camera camera{Layout::Farm, Area::Yard};
    camera.place(world, {.x = kHeroStart.x + kHeroFeet.x, .y = kHeroStart.y + kHeroFeet.y,
                         .width = kHeroFeet.width, .height = kHeroFeet.height});
    State state{.scene = WorldKit::Scene{world, camera, config}};
    state.scene.follow("hero");
```

The camera is placed on the hero's box at its start, `kHeroFeet` from `kHeroStart`, so the first frame
shows the hero where it stands. `WorldKit::Scene{world, camera, config}` spawns every actor the world
lists, in the order the world is written, and keeps the camera. `follow("hero")` names the actor the camera
follows, which also makes it the player ActorKit's `PlayerX` and `PlayerY` read
([scene.md](scene.md#follow-and-following)).

| What happens | Done by the scene |
|---|---|
| each actor's scripts step and its walker walks | through ActorKit, against the area's fences and the solid actors beside it |
| the hero goes through the gate or the gap | the camera's scroll, the hero carried; every other actor holds still while the scroll runs |
| the dog, the bell, the gate, and the puddle | stay in the yard, their reach |
| a hen goes through the field's gate, or the cat through the gap | hidden: `AtEdge::Hide` |
| a hidden hen or the cat put back in the world by the program | back on the scene's next tick, shown fresh where it is put |

## 10. The tick

```cpp
    loop.simTick([&](const retropp::InputState& in) {
        AdvanceRipples(state.ripples);   // the ripples age on while a scroll holds the world still
        const WorldKit::Step step = state.scene.tick(readInput(in), state);
        CallTheHensHome(state);
        BringTheCatBack(state, step);
    });
```

| Line | What it does |
|---|---|
| `AdvanceRipples` | ages every running ripple by a tick and drops the ones that have run their course ([12. The pond's ripples](#12-the-ponds-ripples)) |
| `state.scene.tick` | runs every actor and the camera ([scene.md](scene.md#what-the-scene-does-in-a-tick)), and returns the camera's `Step` |
| `CallTheHensHome` | while the bell rings, puts every roosting hen back in the field |
| `BringTheCatBack` | on the tick the hero walks into the yard, puts the cat back at `kCatSpot` |

The two calls of the program's own bring the hidden actors back. A hidden actor is outside every area,
with its id, its values, and its scripts kept; `Actors::moveTo` into a place of the world brings it back
on the scene's next tick ([how-to.md](how-to.md#despawn-or-hide-an-actor-at-the-edge-of-its-reach)).

```cpp
void CallTheHensHome(State& state) {
    if (!state.bellRung) {
        return;
    }
    ActorKit::Actors& actors = state.scene.actors();
    for (const HenStart& hen : kHens) {
        const WorldKit::SceneActor actor = state.scene.actor(hen.name);
        if (actor.hidden()) {
            actors.moveTo(actor.id(), {.layout = Layout::Farm, .area = Area::Field}, hen.at);
            actors.set(actor.id(), Heading, retropp::Dir::None);
            actors.set(actor.id(), Laid, 0);
        }
    }
}
```

| Line | Why |
|---|---|
| `state.scene.actor(hen.name).hidden()` | finds each hen by its name, each time, and asks whether the scene has hidden it |
| `moveTo(…, hen.at)` | puts it where it started in the field, from `kHens` |
| `set(…, Heading, retropp::Dir::None)` | stops its walker and ends `wander`'s last wait on its next tick |
| `set(…, Laid, 0)` | gives it three eggs to lay again |

A hen brought back stands where it is put until the camera next comes into the field: `scatter`,
`wander`, and `lay` start on `Enter`. A hen still out in the field when the bell rings carries on as it
is.

```cpp
void BringTheCatBack(State& state, const WorldKit::Step& step) {
    if (step.entered != WorldKit::Place{.layout = Layout::Farm, .area = Area::Yard}) {
        return;
    }
    const WorldKit::SceneActor cat = state.scene.actor("cat");
    if (cat.hidden()) {
        state.scene.actors().moveTo(cat.id(), {.layout = Layout::Farm, .area = Area::Yard}, kCatSpot);
        state.scene.actors().set(cat.id(), Heading, retropp::Dir::None);
    }
}
```

`step.entered` holds the yard on the tick the camera comes into it, whether through the gate or the gap
([how-to.md](how-to.md#react-to-a-new-area)). The cat comes back on the scene's next tick, its `bolt` ends
there, and it sits at `kCatSpot` until the hero walks toward it again.

## 11. Drawing it

```cpp
    // The scene's layers, with the "underfoot" sprites of each area on screen carrying their ripples.
    const auto dress = [&](WorldKit::Place, std::string_view slot, LayerKit::Sprites sprites) {
        if (slot == "underfoot") {
            return Rippled(state, std::move(sprites), rippleShader);
        }
        return sprites;
    };

    retropp::FrameDrawState frame;
    loop.renderLoop([&] {
        frame.layers = state.scene.layers(state, dress);
        frame.layers.push_back(LayerKit::SpriteLayer("hud:eggs", hudZ, {EggRow(state.eggs, art)}));
        frame.regions = state.scene.fade();
        renderer.renderFrame(frame);
    });
```

`state.scene.layers(state, dress)` is the world's map layers and one sprite layer for each slot, holding
the actors of every area on screen ([scene.md](scene.md#drawing)). Each area's ground is at depth 0, the
`"underfoot"` slot's sprites at 5, and the `"actors"` slot's at 10, so the puddle and the pond are drawn
under the hero. `dress` is handed each area's sprites at each slot on their way to the screen; it puts the
pond's ripples on the `"underfoot"` sprites and passes the rest through
([12. The pond's ripples](#12-the-ponds-ripples)).

- **Each sprite's `z` is the bottom of its actor's box,** so the hero is drawn in front of the bell when it
  stands below it and behind the bell when it stands above.
- **`hudZ` is `WorldKit::TopZ(world) + 1`,** read once after the world is built: a depth above every layer
  of the world, whatever is on screen. The layer `"hud:eggs"` holds `EggRow`, the program's own component:
  one sprite along the top of the screen for each egg in `state.eggs`.
- **`state.scene.fade()`** is the color fill over the screen while a fade runs; the farm's openings
  scroll, so it stays empty here.

## 12. The pond's ripples

A ripple goes from the pond's script to the screen in four steps.

| Step | Where | What happens |
|---|---|---|
| 1. The script asks. | `splash`, in ActorKit's tick | It asks for `Ripple` at the hero's feet, in the pond's art pixels. |
| 2. The handler records it. | the `Ripple` handler, at the start of ActorKit's next tick | A `Rippling` for the pond is added to `state.ripples`, at age 0. |
| 3. The tick ages it. | `AdvanceRipples`, at the top of each tick | Each ripple ages a tick, and one 60 ticks old is dropped. |
| 4. The frame draws it. | `Rippled`, through `dress`, each frame | The ripples running on the pond go onto the pond's sprite as one effect, which the ripple shader draws. |

The shader is the example's own, `examples/farm/shaders/ripple_ring.frag.hlsl`. The program registers it
by its path, and the build compiles it into the executable:

```cpp
    const retropp::PostProcessStageId rippleShader =
        renderer.registerPostProcessStage("examples/farm/shaders/ripple_ring.frag.hlsl");
```

`Rippled` puts every ripple running on an actor into one effect on its sprite, matching each sprite to
its actor by the actor's sprite key:

```cpp
LayerKit::Sprites Rippled(const State& state, LayerKit::Sprites sprites, retropp::PostProcessStageId shader) {
    const ActorKit::Actors& actors = state.scene.actors();
    for (const ActorKit::Id id : actors.ids()) {
        const std::string key = actors.key(id);
        for (retropp::Sprite& sprite : sprites) {
            if (sprite.key.value != key) {
                continue;
            }
            if (const std::optional<retropp::ScreenSpaceEffect> ripples = RipplesOn(state, id, sprite.size, shader)) {
                sprite.effects.push_back(*ripples);
            }
        }
    }
    return sprites;
}
```

`RipplesOn` builds that effect: a `ScreenSpaceEffectKind::Custom` naming the shader, with up to four
ripples, each where the foot came down, how far its front has traveled, and how strong it still is.

| The shader draws | From |
|---|---|
| a band of rings 6 pixels apart around each ripple's front | `ringWidth`, `ringSpacing` |
| the front moving outward a pixel a tick | the ripple's age |
| crests pushing the art out by whole pixels and lightening it, troughs darkening it | `ringPush`, `ringShade` |
| several ripples added together, the newest taking the oldest's place past four | `ringA` to `ringD` |
| the ripple fading over its 60 ticks | each ripple's strength |

- **One effect carries all of an actor's ripples.** A custom effect on a sprite reads the sprite's own
  art, so a second custom effect would draw over the first.
- **The pond's art is square.** The shader works in the sprite's own pixels at any size; the square
  sheet keeps the rings round.
- **The ripples are the program's.** ActorKit tells the program where the hero's feet were, through
  `PlayerX` and `PlayerY` and the `Ripple` command; the program keeps the ripples and draws them.
- **The ripples age on through a scroll.** `AdvanceRipples` is the program's call, outside the scene, so a
  ripple keeps fading while the scene holds the world still.

The engine's `docs/guide/rendering.md`, "Custom shader stages", covers registering a shader, and its
`docs/guide/blend-modes.md`, "Custom effects on a sprite", covers running one on a sprite.

## 13. Where to go next

| To | Read |
|---|---|
| see everything the scene does, and every call on it | [scene.md](scene.md) |
| hide an actor and bring it back, or react to a new area | [how-to.md](how-to.md#despawn-or-hide-an-actor-at-the-edge-of-its-reach), [how-to.md](how-to.md#react-to-a-new-area) |
| wire ActorKit by hand beside a camera of your own | [how-to.md](how-to.md#follow-the-player-with-the-camera), [drawing.md](drawing.md#three-ways-to-draw-actors) |
| learn how the parts fit together and what a tick does | [concepts.md](concepts.md) |
| look up every field of an actor, and the set | [actors.md](actors.md) |
| see what starts a script, and triggers of your own | [triggers.md](triggers.md) |
| use values, commands, and a shared script | [scripts.md](scripts.md) |
| use movers and what drives them | [movers.md](movers.md) |
| draw looks, slots, and sprite keys | [drawing.md](drawing.md) |
| fix a problem | [troubleshooting.md](troubleshooting.md) |
| test code that uses the module | [testing.md](testing.md) |
