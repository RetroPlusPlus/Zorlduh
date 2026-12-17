# WorldKit — a world of areas

`WorldKit` builds a game's world on the [Polyrhythm](https://github.com/RetroPlusPlus/Polyrhythm) engine
out of **areas** — dungeon rooms, overworld screens, caves — each with its own maps and art, drawn in
layers at depths the game gives, grouped into **layouts** and joined only by the **openings** in them. A
game says what each area is and where each opening leads; WorldKit says what is solid, takes the thing
the screen follows through each opening — by a scroll, a fade, or seamlessly, with the next area there
beyond the wall — keeps the camera within the area, and draws whatever is on screen, with the game's
sprites at each area's actor slots: over a path, under a canopy. What walks through the world is the
game's own, a movement module's, or an **actor** of the module's own kind: a value with a mover, looks,
and scripts. Its **scene** runs the whole world for a game that hands its camera over: every actor
written in the world, the camera following one of them, each actor carried through the openings its
reach allows, and the frame. Its **combat** lets actors fight: bodies, strikes, moves, and the contact
between them.

The castle, [`examples/getting_started.cpp`](examples/getting_started.cpp), run by the scene (an excerpt:
the file has the rest of each area):

```cpp
// The world, once: its layouts and areas, and who starts where. Where an inhabitant is written is how far
// it may roam.
return WorldKit::World{
    .layouts = {
        WorldKit::Layout{
            .name = "castle",
            .areas = {
                WorldKit::Area{.name = "hall", .layers = {Ground(maps.hall, art, art.hall)}, .actorSlots = kActorSlots,
                               .collision = &maps.hall,
                               .openings = {{.name = "east door", .side = Side::East, .span = {7, 10},
                                             .transition = Transition::Scroll,
                                             .leadsTo = {.area = CastleArea::WideHall, .opening = "west door"}}},
                               .actors = {{.actor = Guard(art), .at = {40, 64}}}},
                …   // the wide hall, and the cellar with its bat
            },
            .actors = {{.actor = Hound(art), .in = CastleArea::WideHall, .at = {120, 80}}},
            …   // its cell size, open value, and view
        },
        …   // the grounds: the garden and the orchard, and the gardener
    },
    .actors = {{.name = "marker", .actor = Marker(art), .in = {Layout::Castle, CastleArea::Hall}, .at = {76, 68}}},
};

// The scene, once: the world, the camera the program creates, handed over, and the actor it follows.
State state{.scene = WorldKit::Scene{world, camera, config}};
state.scene.follow("marker");

// Each tick, and each frame.
state.scene.tick(readInput(input), state);
frame.layers = state.scene.layers(state);
frame.regions = state.scene.fade();
```

| Piece | What it is | Page |
|---|---|---|
| `Area`, `MapLayer`, `ReservedLayer`, `ActorSlot`, `Opening`, `Layout`, `World`, `validate` | what a world is: named layouts of named areas, their layers, the depths they reserve for layers of the game's own, their slots, and their openings and where each leads | [docs/areas.md](docs/areas.md) |
| `ActorZ`, `LayerZ`, `placeOf` | a slot's or a layer's depth, declared or drawn for an area on screen, and a place found by its names | [docs/areas.md](docs/areas.md#actorz), [docs/camera.md](docs/camera.md#actorz-layerz-by-shown) |
| `Camera` | which layout and area the screen is in, where it looks, the scroll or fade running | [docs/camera.md](docs/camera.md) |
| `AreaSolids` | what is solid in an area, for anything that moves | [docs/camera.md](docs/camera.md#areasolids) |
| `WorldLayers`, `Actors`, `Fade`, `TopZ` | the areas on screen as tile layers, each alone at its declared depths and spread among the others when several are on screen, the game's sprites at an actor slot, confined to the view, the fade over them, and the depth above it all | [docs/drawing.md](docs/drawing.md) |
| `AreaActor`, `LayoutActor`, `WorldActor`, `AnyActor`, `Reach`, `AtEdge`, `AwakeWhen` | the actors that start in an area, a layout, or the world, how far each may roam, what it does at the edge of that, and when it is awake | [docs/areas.md](docs/areas.md#areaactor-layoutactor-worldactor) |
| `Scene`, `SceneActor`, `SceneLayerKey` | the world running: the camera handed over and the actor it follows, every actor ticked, carried through openings, and drawn, and each actor's reach, edge, and freeze | [docs/scene.md](docs/scene.md) |
| `Actor`, `Actors`, `Config`, `tick` | what an actor is, a set of live actors, the world and your triggers, bindings, and handlers, and one tick of every actor | [docs/actors.md](docs/actors.md) |
| `Interact`, `Touch`, `Near`, `Enter`, `Becomes`, `TriggerMap` | the triggers that start scripts, ActorKit's and your own | [docs/triggers.md](docs/triggers.md) |
| `OwnValue`, `Touched`, `X`, `Y`, `PlayerHere`, `PlayerX`, `PlayerY`, `spawn`, `remove`, `Handlers` | an actor's values, the six ActorKit fills in, and what a script asks of ActorKit and of your game | [docs/scripts.md](docs/scripts.md) |
| `movedBy`, `Mover`, `Solids` | what moves an actor: a mover of your type, driven by your input, a value, or a function | [docs/movers.md](docs/movers.md) |
| `Look`, `lookOf`, `Looks`, `Sprites` | what an actor shows, and the sprites of a slot | [docs/drawing.md](docs/drawing.md#look-lookof) |

## Actors

ActorKit is the part of the module for the people, creatures, and objects in a world: a hero, a hen, a
gate, a sign. You describe an actor as a plain value and spawn as many from it as you like, at any time.
One call each tick walks every actor, works out what happened between them, and steps their scripts.
Asked, an actor reports where it is, and a set of actors reports its sprites for you to draw.

ActorKit has its own headers, `"ActorKit/…"`, its own namespace, `ActorKit`, and its own target,
`ActorKit::ActorKit`. A game with a system of its own for what lives in the world links
`WorldKit::WorldKit` alone. [docs/concepts.md](docs/concepts.md#an-actor-is-a-value) explains an actor,
a set, and a tick.

The scene, `WorldKit::Scene` in `"WorldKit/scene.h"`, runs ActorKit for a game: you write the actors in
the world, hand the scene your camera, and name the actor it follows ([docs/scene.md](docs/scene.md)).
Every ActorKit call stays yours on the scene's actors. Three ways to work, in the one module:

| You want | You use |
|---|---|
| a world with your own system for what lives in it | WorldKit's world, camera, solids, and layers; every ActorKit header stays out |
| ActorKit, wired your own way | ActorKit's set, `tick`, and `Sprites` by hand beside the camera ([docs/how-to.md](docs/how-to.md#follow-the-player-with-the-camera), [docs/drawing.md](docs/drawing.md#three-ways-to-draw-actors)) |
| the whole world run for you | `WorldKit::Scene`, as the castle, the farm, and the gym do ([docs/getting-started.md](docs/getting-started.md), [docs/farm.md](docs/farm.md), [docs/gym.md](docs/gym.md)) |

The movers are yours: `movedBy` takes any mover type with the members it lists, and `TopDownMovement`'s
walkers are two.

| Header | Note |
|---|---|
| `ActorKit/sprites.h` | The only ActorKit header that creates a draw type (`retropp::Sprite`). The other ActorKit headers are for simulation code. |
| `ActorKit/tick.h` | Reads the `WorldKit::Camera` it is handed: its area, and whether a scroll or fade is running. |

## Combat

CombatKit is the part of the module for actors that fight: a hero's sword, a slime that hurts to touch, a
boxer's jab and hook. An actor fights through a part it carries, a `CombatKit::Fighter`: its bodies, the
boxes strikes hit, each of a team; its hazards, strikes out on every tick; and its moves, each with
startup, active, and recovery ticks and the strikes it puts out in the active ones. One call each tick,
after ActorKit's, starts moves, finds every strike meeting a body, and applies what the strike declares —
hitstop, knockback, and stun — and the body's invincibility. A hit sets off `CombatKit::Hurt` on the struck
and `CombatKit::Hit` on the striker, so health, death, drops, and sounds are scripts and code of your own.

```cpp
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
const ActorKit::Actor hero{.slot      = "actors",
                           .ownValues = {{Damage, 0}},
                           .mover     = ActorKit::movedBy<TopDownMovement::InputWalker>(heroWalk, &Input::move),
                           .parts     = {CombatKit::Fighter{
                               .bodies  = {{.box = kFrame, .team = Team::Hero, .invincible = 48}},
                               .moves   = {slash},
                               .starts  = {{&Input::attack, "slash"}},
                               .payload = Damage}}};

// Each tick.
ActorKit::tick(state.actors, config, state.camera, input, state);
CombatKit::tick(state.fighters, state.actors, config, input, state);
```

`Team` is your enum of teams, `kFrame` the 16 × 16 box the hero's art fills, `Damage` a
`ScriptKit::Value<int>`, `heroWalk` a `TopDownMovement::WalkerConfig`, and `state.fighters` a
`CombatKit::Fighters` beside the actors.

On the scene those two calls are the scene's: `scene.tick` runs ActorKit's tick and CombatKit's, freezes
each actor in hitstop for the stop's length, and keeps the fighters as `scene.fighters()`
([docs/combat-kit.md](docs/combat-kit.md#on-the-scene)). The gym, [docs/gym.md](docs/gym.md), is a fight
on the scene.

CombatKit has its own headers, `"CombatKit/…"`, its own namespace, `CombatKit`, and its own target,
`CombatKit::CombatKit`. It reads ActorKit and writes through three of its calls: `push`, `raise`, and `set`
of the payload value. Its pure level — `faced.h`, `move.h`, and `latches.h` — stands on the engine and
ScriptKit alone, for a game that places its own boxes.

| Piece | What it is | Page |
|---|---|---|
| `Fighter`, `Body`, `Strike`, `Move`, `Start` | what an actor fights with | [docs/combat-kit.md](docs/combat-kit.md#fighter) |
| `Fighters`, `tick` | the fighters of a set, their moves, stops, stuns, and invincibility, the contacts, and the tick | [docs/combat-kit.md](docs/combat-kit.md#fighters) |
| `Hit`, `Hurt` | the triggers a hit sets off | [docs/combat-kit.md](docs/combat-kit.md#hit-hurt-on) |
| `Faced`, `Ticks`, `Timeline`, `Latches`, `Contact` | boxes for each facing, durations, moves on a timeline, and contact between boxes you place | [docs/combat-kit.md](docs/combat-kit.md#the-pure-level) |

## Requirements

C++20. The engine as the CMake target `retropp::engine`, [LayerKit](../LayerKit/README.md) as
`LayerKit::LayerKit` and [CameraKit](../CameraKit/README.md) as `CameraKit::CameraKit`; for the actors
and the scene, [ScriptKit](../ScriptKit/README.md) as `ScriptKit::ScriptKit`; combat needs the actors.
The module is header-only
and is meant to leave this repository as a standalone module.

## Using it

```cmake
add_subdirectory(modules/ScriptKit)   # for ActorKit
add_subdirectory(modules/LayerKit)
add_subdirectory(modules/CameraKit)
add_subdirectory(modules/WorldKit)
target_link_libraries(my-game PRIVATE WorldKit::WorldKit)   # the world alone
target_link_libraries(my-game PRIVATE ActorKit::ActorKit)   # the world and its actors
target_link_libraries(my-game PRIVATE CombatKit::CombatKit) # the world, its actors, and their combat
```

The directory's `CMakeLists.txt` defines three INTERFACE targets on one include directory:

| Target | Headers | Expects |
|---|---|---|
| `WorldKit::WorldKit` | `"WorldKit/…"` but `scene.h` | the engine as `retropp::engine`, the layer kit as `LayerKit::LayerKit`, and the camera as `CameraKit::CameraKit` |
| `ActorKit::ActorKit` | `"ActorKit/…"` | `WorldKit::WorldKit` and ScriptKit as `ScriptKit::ScriptKit`; defined when `ScriptKit::ScriptKit` exists as the directory is added |
| `CombatKit::CombatKit` | `"CombatKit/…"` and `"WorldKit/scene.h"` | `ActorKit::ActorKit`; defined when it is |

A game that includes `WorldKit/scene.h` links `CombatKit::CombatKit`, which links `ActorKit::ActorKit`.

| CMake option | Default | Effect |
|---|---|---|
| `WORLDKIT_BUILD_EXAMPLES` | `ON` when this directory is the top-level project, otherwise `OFF` | Builds `WorldKit-example-getting-started`, the castle [docs/getting-started.md](docs/getting-started.md) walks through; `WorldKit-example-farm`, the farmyard [docs/farm.md](docs/farm.md) walks through; and `WorldKit-example-gym`, the boxing gym [docs/gym.md](docs/gym.md) walks through. The castle is built when `CombatKit::CombatKit` exists: it runs on the scene, with a mover of its own. The farm is built when `CombatKit::CombatKit` and `TopDownMovement::TopDownMovement` exist: it runs on the scene, with TopDownMovement's walkers. The gym is built when those two and `TextKit::TextKit` exist: it runs on the scene, its fighters walk with TopDownMovement's walkers, and its count is TextKit's text. Each reads its maps, sheets, and palettes from its own `assets/` directory. |

## Documentation

**Start with [docs/getting-started.md](docs/getting-started.md)**, then [docs/concepts.md](docs/concepts.md)
for the model. The index is [docs/README.md](docs/README.md): every page, a task index, a name index over
the three header sets, and what the module provides and what it leaves to your game.

| Page | Covers |
|---|---|
| [docs/getting-started.md](docs/getting-started.md) | the castle, run by the scene, part by part |
| [docs/farm.md](docs/farm.md) | the farm, run by the scene with TopDownMovement's walkers: two slots, the game's values and commands, a custom shader, and actors hidden and brought back |
| [docs/gym.md](docs/gym.md) | the gym, a fight run by the scene: punches with a cancel window, hitstop, knockback, stun, invincibility, a moving hazard, a thrown ball, and the hits counted and drawn by the program |
| [docs/concepts.md](docs/concepts.md) | the model: areas, openings, solids, the camera, drawing, actors, the scene, combat, lifetimes |
| [docs/how-to.md](docs/how-to.md) | recipes |
| [docs/scene.md](docs/scene.md) | the scene, and its reference |
| [docs/areas.md](docs/areas.md), [docs/camera.md](docs/camera.md), [docs/drawing.md](docs/drawing.md) | the world's reference: `area.h`, `camera.h` with `solids.h`, `world_layers.h` with `look.h` and `sprites.h` |
| [docs/actors.md](docs/actors.md), [docs/triggers.md](docs/triggers.md), [docs/scripts.md](docs/scripts.md), [docs/movers.md](docs/movers.md) | the actors' reference |
| [docs/combat-kit.md](docs/combat-kit.md) | combat's reference |
| [docs/troubleshooting.md](docs/troubleshooting.md), [docs/testing.md](docs/testing.md) | symptoms and every exception; testing code that uses the module |

## Layout

```
modules/WorldKit/
  CMakeLists.txt                    the WorldKit::WorldKit, ActorKit::ActorKit, and CombatKit::CombatKit targets
                                    and the example option
  LICENSE                           MIT
  include/WorldKit/
    area.h                          Side, Transition, Span, Destination, Opening, CellValue, MapLayer,
                                    ReservedLayer, ActorSlot, Place, Reach, AtEdge, AwakeWhen, AnyActor,
                                    AreaActor, LayoutActor, WorldActor, Area, CameraLaw, Layout, World,
                                    validate, ActorZ, LayerZ, placeOf
    solids.h                        AreaSolids
    camera.h                        Step, Shown, ActorZ and LayerZ by Shown, and Camera
    world_layers.h                  AreaLayerKey, ActorsKey, TopZ, ViewStencil, WorldLayers, Actors, Fade
    scene.h                         SceneLayerKey, SceneActor, Scene (with CombatKit::CombatKit)
  include/ActorKit/
    actor.h                         Actor, Id, Side, ScriptRef, Scripts, ActionRow, Actions, AnyPart, Parts
    actors.h                        Confinement, Actors
    mover.h                         movedBy, Mover, Solids
    look.h                          Look, lookOf, LookRule, Looks
    values.h                        OwnValue, OwnValues, Touched, X, Y, PlayerHere, PlayerX, PlayerY
    triggers.h                      On, Interact, Touch, Near, Enter, Becomes, TriggerMap, actedOn, touched, near, entered, becomes
    commands.h                      spawn, remove, Handler, Handlers
    config.h                        Config, AnyBindings, AnyHandlers
    tick.h                          tick
    sprites.h                       Sprites
  include/CombatKit/
    faced.h                         Faced, faced
    move.h                          Ticks, Team, Teams, Knockback, Strike, Phase, Window, Move, Playing, Timeline
    latches.h                       PlacedBody, PlacedStrike, Contact, Latches
    triggers.h                      On, Hit, Hurt
    fighter.h                       Body, Start, Fighter
    fighters.h                      Elapsed, Fighters
    tick.h                          tick
  examples/getting_started.cpp      the getting-started program: the castle and its grounds, run by the scene
  examples/assets/                  the castle's sheets, palette images, and maps
  examples/farm/
    farm.cpp                        the second program: a farmyard, run by the scene
    farm.h                          its places, values, and commands
    scripts/                        its scripts, a file each: answer, bolt, lay, pick_up, press_while, ring,
                                    scatter, splash, toggle, wake, wander
    shaders/                        the pond's ripple shader
    assets/                         its sheets, palette images, and maps
  examples/gym/
    gym.cpp                         the third program: a boxing gym, run by the scene
    gym.h                           its teams, sizes, values, trigger, and command
    scripts/                        its scripts, a file each: flinch, roll, score, spar, sway, swing, toss
    assets/                         its sheets, palette images, font, and maps
  docs/                             the guide: one index, sixteen pages
```

`world_layers.h` and `scene.h` are the headers under `include/WorldKit/` that build draw types, and
`sprites.h` the one under `include/ActorKit/`, so a game's simulation includes the rest and stays plain
data. Every header under `include/CombatKit/` is simulation.

## License

MIT, in [LICENSE](LICENSE). The engine keeps its own license.
