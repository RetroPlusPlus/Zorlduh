# WorldKit — guide

The guide to the WorldKit module: a world of areas on the Polyrhythm engine, the camera that keeps the
screen in an area and takes the thing it follows through the openings, the actors that live in the world,
the scene that runs all of it, and the combat between actors. Every page is written against the headers in
`include/WorldKit/`, `include/ActorKit/`, and `include/CombatKit/`.

**New here? Start with [getting-started.md](getting-started.md):** a complete program run by the scene, a
castle and its grounds joined by doors, stairs, and a seam, with five inhabitants, explained part by part.
Then read [concepts.md](concepts.md) for the model and [how-to.md](how-to.md) for recipes.

## Contents

- [The pages](#the-pages)
- [Find it by task](#find-it-by-task)
- [Find it by name](#find-it-by-name)
- [The module does, your game does](#the-module-does-your-game-does)
- [Provided and left to your game](#provided-and-left-to-your-game)

## The pages

| Page | Answers | Covers |
|---|---|---|
| [getting-started.md](getting-started.md) | How do I get something running? | The castle: a program run by the scene, two layouts joined by doors, stairs, and a seam, five inhabitants written in the world, built as `WorldKit-example-getting-started` and explained part by part |
| [farm.md](farm.md) | How do I build a game's interactions on the scene? | The farm: the second program, `WorldKit-example-farm`, run by the scene — TopDownMovement's walkers, two slots, the game's values, commands, and script functions, a custom shader on a sprite, and actors hidden at the edge of their reach and brought back by the program |
| [gym.md](gym.md) | How do I build a fight on the scene? | The gym: the third program, `WorldKit-example-gym`, a boxing ring run by the scene — two punches with a cancel window, hitstop, knockback, stun, and invincibility, a bag that is a body alone, a moving hazard, a thrown ball, a move started by a script, and the hits counted and the gloves and flicker drawn by the program |
| [concepts.md](concepts.md) | How does it work? | Areas, layouts, and openings; what is solid; a tick of following; scrolls, fades, and seams; the camera and its law; drawing and depth; an actor as a value; a set; a tick of actors; values, triggers, and movers; the scene; several sets; combat; where each part lives; lifetimes |
| [how-to.md](how-to.md) | How do I do this task? | Recipes for the world, the layers, movement by hand, the scene, switches and scripts, sets, and combat |
| [scene.md](scene.md) | How does the world run? | `Scene` and `SceneActor`: what a tick does, combat included, where actors go through openings, the edge of a reach, awake or frozen, drawing, the level beneath, and the reference |
| [areas.md](areas.md) | What exactly is in `area.h`? | Every type of the world, `validate`'s rules and messages, `ActorZ`, `LayerZ`, and `placeOf` |
| [camera.md](camera.md) | What exactly does the camera do? | `Camera` member by member, how it follows, a scroll, a fade, and a seam in numbers, `Step`, `Shown`, `AreaSolids` |
| [drawing.md](drawing.md) | How does it reach the screen? | The three ways to draw actors, how the layers stack, what an actor shows, keys, and drawing strikes and flicker; `WorldLayers`, `Actors`, `Fade`, `TopZ`, `Look`, `Sprites` |
| [actors.md](actors.md) | What exactly is an actor? | `Actor`, `Actors`, `Confinement`, `Config`, `tick` step by step |
| [triggers.md](triggers.md) | What starts a script? | ActorKit's five triggers, triggers of your own, each detection's rule |
| [scripts.md](scripts.md) | What can a script read and ask for? | Values of three kinds, scripts on an actor, `spawn`, `remove`, and your commands |
| [movers.md](movers.md) | What moves an actor? | `movedBy`, the three drives, what a mover collides with, a mover of your own |
| [combat-kit.md](combat-kit.md) | How do actors fight? | CombatKit: `Fighter`, `Body`, `Strike`, `Move`, `Start`, `Fighters`, `tick`, `Hit` and `Hurt`, and the level beneath — `Faced`, `Timeline`, `Latches` |
| [troubleshooting.md](troubleshooting.md) | Why does it not work? | Symptoms with their causes and fixes; every compile error and exception of the three header sets |
| [testing.md](testing.md) | How do I test code that uses it? | What each part needs, a test world, the camera tick by tick, the spread, a scene headless, a fight headless, a mover's frame on a device |

## Find it by task

| I want to | Read |
|---|---|
| build a world of rooms joined by doors | [getting-started.md](getting-started.md#4-the-world-with-who-lives-where), [areas.md](areas.md#opening) |
| understand what an area, a layout, and an opening are | [concepts.md](concepts.md#areas-and-layouts) |
| make a door scroll, stairs fade, or two maps join seamlessly | [concepts.md](concepts.md#openings), [how-to.md](how-to.md#join-two-maps-seamlessly) |
| lead a door into another layout | [how-to.md](how-to.md#lead-into-another-layout) |
| make a one-way drop, or a door that is shut | [how-to.md](how-to.md#make-a-one-way-drop), [how-to.md](how-to.md#shut-a-door) |
| know what is solid, and hand it to a movement module | [concepts.md](concepts.md#what-is-solid), [camera.md](camera.md#areasolids), [how-to.md](how-to.md#plug-in-a-movement-module) |
| follow the player with the camera by hand | [camera.md](camera.md#overview), [concepts.md](concepts.md#a-tick-of-following) |
| know what the camera does tick by tick through a door, stairs, or a seam | [camera.md](camera.md#a-scroll-in-numbers) |
| change how the camera follows | [how-to.md](how-to.md#use-a-camera-law-of-your-own), [areas.md](areas.md#cameralaw) |
| change the fade's color or the scroll's pace | [how-to.md](how-to.md#change-the-fades-look-and-the-scrolls-pace), [areas.md](areas.md#layout) |
| draw a canopy over the player, or a path under its feet | [how-to.md](how-to.md#draw-a-layer-over-the-player), [areas.md](areas.md#maplayer) |
| draw things at more than one depth | [how-to.md](how-to.md#draw-things-at-more-than-one-depth), [areas.md](areas.md#actorslot) |
| draw a layer of my own among the world's | [how-to.md](how-to.md#draw-a-layer-of-your-own-among-the-worlds), [areas.md](areas.md#reservedlayer) |
| understand the depths with two areas on screen | [drawing.md](drawing.md#how-the-layers-stack) |
| put a HUD above the whole world | [drawing.md](drawing.md#topz) |
| keep part of the screen for something else | [how-to.md](how-to.md#keep-part-of-the-screen-for-something-else) |
| draw actors: which of the three ways | [drawing.md](drawing.md#three-ways-to-draw-actors) |
| run the world with the scene | [getting-started.md](getting-started.md), [scene.md](scene.md), [how-to.md](how-to.md#run-the-world-with-the-scene) |
| put an actor in the world, and let it roam | [how-to.md](how-to.md#put-an-actor-in-the-world), [areas.md](areas.md#areaactor-layoutactor-worldactor), [scene.md](scene.md#reach) |
| despawn or hide an actor at the edge of its reach | [how-to.md](how-to.md#despawn-or-hide-an-actor-at-the-edge-of-its-reach), [scene.md](scene.md#the-edge-of-a-reach) |
| hide an actor and bring it back | [how-to.md](how-to.md#despawn-or-hide-an-actor-at-the-edge-of-its-reach), [farm.md](farm.md#10-the-tick) |
| freeze actors that are off screen | [how-to.md](how-to.md#freeze-actors-that-are-off-screen), [scene.md](scene.md#awake-or-frozen) |
| change a slot's sprites on their way to the screen | [how-to.md](how-to.md#change-a-slots-sprites-on-their-way-to-the-screen), [scene.md](scene.md#drawing) |
| drive the camera by hand beside the scene | [how-to.md](how-to.md#drive-the-camera-by-hand-beside-the-scene), [scene.md](scene.md#the-level-beneath) |
| react to a new area | [how-to.md](how-to.md#react-to-a-new-area), [camera.md](camera.md#step) |
| save and load the whole world | [how-to.md](how-to.md#save-and-load-by-copying-the-scene), [concepts.md](concepts.md#lifetimes) |
| write an actor: looks, scripts, a mover | [concepts.md](concepts.md#an-actor-is-a-value), [actors.md](actors.md#actor), [movers.md](movers.md) |
| make the player an actor, and follow it by hand | [how-to.md](how-to.md#make-the-player-an-actor), [how-to.md](how-to.md#follow-the-player-with-the-camera) |
| let an actor walk through the player | [actors.md](actors.md#actor), [farm.md](farm.md#5-the-actors) |
| open and shut a gate with Interact, solid while shut | [how-to.md](how-to.md#open-and-shut-something-with-interact), [how-to.md](how-to.md#make-an-actor-solid-while-a-value-holds) |
| start a script on Interact, touch, nearness, or a value | [triggers.md](triggers.md#actorkits-own-triggers) |
| declare a trigger of my own | [triggers.md](triggers.md#triggers-of-your-own) |
| give actors values, and let one react to another | [scripts.md](scripts.md#values), [how-to.md](how-to.md#have-one-actor-react-to-another) |
| use one script on many actors | [scripts.md](scripts.md#share-a-script-with-a-function) |
| count pickups, hits, or kills | [scripts.md](scripts.md#count-with-a-command) |
| spawn or remove an actor from a script | [scripts.md](scripts.md#spawn-and-remove) |
| make an actor walk on its own, or toward the player | [movers.md](movers.md#the-three-drives), [how-to.md](how-to.md#walk-toward-the-player) |
| use a mover of my own | [movers.md](movers.md#a-mover-of-your-own) |
| let an actor walk out through doors, or hold one still, by hand | [actors.md](actors.md#confinement), [actors.md](actors.md#freeze-wake-and-frozen) |
| knock an actor back, against walls, facing kept | [how-to.md](how-to.md#knock-an-actor-back), [actors.md](actors.md#push) |
| hold an actor's walk still while its scripts run | [how-to.md](how-to.md#hold-an-actor-still-while-its-scripts-run) |
| start an actor's script from my own code or another module | [how-to.md](how-to.md#start-an-actors-script-from-your-game), [actors.md](actors.md#raise) |
| carry data of my own, or another module's, on an actor | [how-to.md](how-to.md#ride-a-part-on-an-actor), [actors.md](actors.md#anypart-parts) |
| warp an actor so it appears in place | [how-to.md](how-to.md#warp-an-actor) |
| keep several sets of actors | [how-to.md](how-to.md#keep-several-sets-and-choose-their-layers) |
| wire ActorKit by hand, beside my own camera code | [concepts.md](concepts.md#a-tick-of-actors), [how-to.md](how-to.md#follow-the-player-with-the-camera) |
| understand how actors fight | [concepts.md](concepts.md#combat), [gym.md](gym.md) |
| fight on the scene | [combat-kit.md](combat-kit.md#on-the-scene), [scene.md](scene.md#fighters) |
| give an actor a hurtbox | [combat-kit.md](combat-kit.md#body) |
| swing a weapon | [how-to.md](how-to.md#swing-a-sword), [combat-kit.md](combat-kit.md#move), [combat-kit.md](combat-kit.md#start) |
| make an enemy that hurts to touch, or spikes | [how-to.md](how-to.md#make-an-enemy-that-hurts-to-touch), [how-to.md](how-to.md#lay-spikes) |
| throw a projectile | [how-to.md](how-to.md#throw-a-projectile) |
| knock back, stun, or stop what a hit lands on | [how-to.md](how-to.md#give-a-hit-knockback-and-invincibility), [combat-kit.md](combat-kit.md#strike), [combat-kit.md](combat-kit.md#stopped-and-stunned) |
| make an actor invincible for a while after a hit, and flicker it | [how-to.md](how-to.md#flicker-an-invincible-actor), [combat-kit.md](combat-kit.md#body), [combat-kit.md](combat-kit.md#invincible) |
| draw a weapon while a move runs | [how-to.md](how-to.md#draw-a-weapon-during-a-move), [drawing.md](drawing.md#strikes-and-flicker) |
| react to being hit | [combat-kit.md](combat-kit.md#hit-hurt-on) |
| start a move from a script | [combat-kit.md](combat-kit.md#begin), [gym.md](gym.md#5-the-scripts) |
| read who hit whom | [how-to.md](how-to.md#read-the-hits-of-a-tick), [combat-kit.md](combat-kit.md#contacts) |
| freeze the stopped on ActorKit alone | [how-to.md](how-to.md#freeze-the-stopped-on-actorkit-alone) |
| keep a press through a move | [how-to.md](how-to.md#buffer-a-press-by-hand) |
| find which boxes meet on a stage of my own | [combat-kit.md](combat-kit.md#the-pure-level) |
| test a world, a camera, a scene, or a fight | [testing.md](testing.md) |
| find out why something is off | [troubleshooting.md](troubleshooting.md) |

## Find it by name

| Name | Header | Page |
|---|---|---|
| `Side` | `WorldKit/area.h` | [areas.md](areas.md#side) |
| `Transition` | `WorldKit/area.h` | [areas.md](areas.md#transition) |
| `Span` | `WorldKit/area.h` | [areas.md](areas.md#span) |
| `kNoArea`, `kSameLayout` | `WorldKit/area.h` | [areas.md](areas.md#knoarea-ksamelayout) |
| `Destination` | `WorldKit/area.h` | [areas.md](areas.md#destination) |
| `Opening` | `WorldKit/area.h` | [areas.md](areas.md#opening) |
| `CellValue` | `WorldKit/area.h` | [areas.md](areas.md#cellvalue) |
| `MapLayer` | `WorldKit/area.h` | [areas.md](areas.md#maplayer) |
| `ReservedLayer` | `WorldKit/area.h` | [areas.md](areas.md#reservedlayer) |
| `ActorSlot` | `WorldKit/area.h` | [areas.md](areas.md#actorslot) |
| `Place` | `WorldKit/area.h` | [areas.md](areas.md#place) |
| `Reach` | `WorldKit/area.h` | [areas.md](areas.md#reach) |
| `AtEdge` | `WorldKit/area.h` | [areas.md](areas.md#atedge) |
| `AwakeWhen` | `WorldKit/area.h` | [areas.md](areas.md#awakewhen) |
| `AnyActor` | `WorldKit/area.h` | [areas.md](areas.md#anyactor) |
| `AreaActor`, `LayoutActor`, `WorldActor` | `WorldKit/area.h` | [areas.md](areas.md#areaactor-layoutactor-worldactor) |
| `Area` | `WorldKit/area.h` | [areas.md](areas.md#area) |
| `CameraLaw` | `WorldKit/area.h` | [areas.md](areas.md#cameralaw) |
| `Layout` | `WorldKit/area.h` | [areas.md](areas.md#layout) |
| `World` | `WorldKit/area.h` | [areas.md](areas.md#world) |
| `validate` | `WorldKit/area.h` | [areas.md](areas.md#validate) |
| `ActorZ`, `LayerZ` by `Place` | `WorldKit/area.h` | [areas.md](areas.md#actorz), [areas.md](areas.md#layerz) |
| `placeOf` | `WorldKit/area.h` | [areas.md](areas.md#placeof) |
| `AreaSolids` | `WorldKit/solids.h` | [camera.md](camera.md#areasolids) |
| `Camera` | `WorldKit/camera.h` | [camera.md](camera.md#camera) |
| `Step` | `WorldKit/camera.h` | [camera.md](camera.md#step) |
| `Shown` | `WorldKit/camera.h` | [camera.md](camera.md#shown-1) |
| `ActorZ`, `LayerZ` by `Shown` | `WorldKit/camera.h` | [camera.md](camera.md#actorz-layerz-by-shown) |
| `WorldLayers` | `WorldKit/world_layers.h` | [drawing.md](drawing.md#worldlayers) |
| `Actors` (the sprite layer) | `WorldKit/world_layers.h` | [drawing.md](drawing.md#actors) |
| `Fade` | `WorldKit/world_layers.h` | [drawing.md](drawing.md#fade) |
| `TopZ` | `WorldKit/world_layers.h` | [drawing.md](drawing.md#topz) |
| `AreaLayerKey`, `ActorsKey` | `WorldKit/world_layers.h` | [drawing.md](drawing.md#arealayerkey-actorskey) |
| `ViewStencil` | `WorldKit/world_layers.h` | [drawing.md](drawing.md#viewstencil) |
| `Scene` | `WorldKit/scene.h` | [scene.md](scene.md#scene-1) |
| `Scene::fighters` | `WorldKit/scene.h` | [scene.md](scene.md#fighters) |
| `SceneActor` | `WorldKit/scene.h` | [scene.md](scene.md#sceneactor) |
| `SceneLayerKey` | `WorldKit/scene.h` | [scene.md](scene.md#scenelayerkey) |
| `Actor` | `ActorKit/actor.h` | [actors.md](actors.md#actor) |
| `Id`, `kNoId` | `ActorKit/actor.h` | [actors.md](actors.md#id-knoid) |
| `Side` (ActorKit's) | `ActorKit/actor.h` | [actors.md](actors.md#side) |
| `ScriptRef`, `Scripts` | `ActorKit/actor.h` | [actors.md](actors.md#scriptref-scripts) |
| `ActionRow`, `Actions` | `ActorKit/actor.h` | [actors.md](actors.md#actionrow-actions) |
| `AnyPart`, `Parts` | `ActorKit/actor.h` | [actors.md](actors.md#anypart-parts) |
| `Actors::part`, `push`, `raise` | `ActorKit/actors.h` | [actors.md](actors.md#part), [actors.md](actors.md#push), [actors.md](actors.md#raise) |
| `Confinement` | `ActorKit/actors.h` | [actors.md](actors.md#confinement) |
| `Actors` (the set) | `ActorKit/actors.h` | [actors.md](actors.md#actors) |
| `Config` | `ActorKit/config.h` | [actors.md](actors.md#config) |
| `AnyBindings`, `AnyHandlers` | `ActorKit/config.h` | [actors.md](actors.md#anybindings-anyhandlers) |
| `tick` | `ActorKit/tick.h` | [actors.md](actors.md#tick) |
| `On` | `ActorKit/triggers.h` | [triggers.md](triggers.md#on) |
| `Interact`, `Touch`, `Near`, `Enter`, `Becomes` | `ActorKit/triggers.h` | [triggers.md](triggers.md#interact-touch-near-enter-becomes) |
| `TriggerMap` | `ActorKit/triggers.h` | [triggers.md](triggers.md#triggermap) |
| `actedOn`, `touched`, `near`, `entered`, `becomes` | `ActorKit/triggers.h` | [triggers.md](triggers.md#the-detection-functions) |
| `TriggerKind`, `TriggerKinds` | `ActorKit/triggers.h` | [triggers.md](triggers.md#triggerkind-triggerkinds) |
| `ActionName` | `ActorKit/triggers.h` | [triggers.md](triggers.md#actionname) |
| `DetectionKind`, `Detection` | `ActorKit/triggers.h` | [triggers.md](triggers.md#detectionkind-detection) |
| `OwnValue`, `OwnValues` | `ActorKit/values.h` | [scripts.md](scripts.md#ownvalue-ownvalues) |
| `Touched`, `X`, `Y`, `PlayerHere`, `PlayerX`, `PlayerY` | `ActorKit/values.h` | [scripts.md](scripts.md#the-six-values) |
| `spawn`, `remove` | `ActorKit/commands.h` | [scripts.md](scripts.md#spawn-and-remove) |
| `Handler`, `Handlers` | `ActorKit/commands.h` | [scripts.md](scripts.md#handler-handlers) |
| `movedBy` | `ActorKit/mover.h` | [movers.md](movers.md#movedby) |
| `Mover` | `ActorKit/mover.h` | [movers.md](movers.md#mover) |
| `Solids` | `ActorKit/mover.h` | [movers.md](movers.md#solids) |
| `Look`, `lookOf` | `ActorKit/look.h` | [drawing.md](drawing.md#look-lookof) |
| `LookRule`, `Looks` | `ActorKit/look.h` | [drawing.md](drawing.md#lookrule-looks) |
| `Sprites` | `ActorKit/sprites.h` | [drawing.md](drawing.md#sprites) |
| `Body`, `Start`, `Fighter` | `CombatKit/fighter.h` | [combat-kit.md](combat-kit.md#body), [combat-kit.md](combat-kit.md#start), [combat-kit.md](combat-kit.md#fighter) |
| `Fighters`, `Elapsed` | `CombatKit/fighters.h` | [combat-kit.md](combat-kit.md#fighters), [combat-kit.md](combat-kit.md#elapsed) |
| `tick` (CombatKit's) | `CombatKit/tick.h` | [combat-kit.md](combat-kit.md#tick) |
| `On`, `Hit`, `Hurt` (CombatKit's) | `CombatKit/triggers.h` | [combat-kit.md](combat-kit.md#hit-hurt-on) |
| `Faced`, `faced` | `CombatKit/faced.h` | [combat-kit.md](combat-kit.md#faced-faced) |
| `Ticks` | `CombatKit/move.h` | [combat-kit.md](combat-kit.md#ticks) |
| `Team`, `Teams` | `CombatKit/move.h` | [combat-kit.md](combat-kit.md#team-teams) |
| `Knockback`, `Strike` | `CombatKit/move.h` | [combat-kit.md](combat-kit.md#knockback), [combat-kit.md](combat-kit.md#strike) |
| `Phase`, `Window`, `Move`, `Playing` | `CombatKit/move.h` | [combat-kit.md](combat-kit.md#playing-phase), [combat-kit.md](combat-kit.md#window), [combat-kit.md](combat-kit.md#move) |
| `Timeline` | `CombatKit/move.h` | [combat-kit.md](combat-kit.md#timeline) |
| `PlacedBody`, `PlacedStrike`, `Contact`, `Latches` | `CombatKit/latches.h` | [combat-kit.md](combat-kit.md#placedbody-placedstrike), [combat-kit.md](combat-kit.md#contact), [combat-kit.md](combat-kit.md#latches) |

## The module does, your game does

| Part | The module does | Your game does |
|---|---|---|
| the world | keeps the layouts, areas, layers, slots, openings, and actor entries you write, and checks them once | loads the maps, uploads the art, names the layouts and areas with its enums, and writes the world |
| what is solid | answers whether a rectangle touches a solid cell, off the map included | walks: with a movement module, a mover of its own, or ActorKit's movers |
| the camera | keeps the screen in an area by the layout's law, notices the followed thing going out through an opening, and takes it through by the opening's transition | hands the camera the followed thing's box each tick and applies the move it hands back, or hands the camera to a scene |
| drawing the world | builds a tile layer for each map layer of each area on screen, a sprite layer at a slot, the fade, and the depth above everything | fills the rest of the screen, draws its own layers at the depths the world reserves, and draws over the world above `TopZ` |
| the actors | keeps every live actor, walks each by its mover or its push, detects touch, nearness, Interact, entering, and a value becoming true, sets off the triggers raised, steps the scripts, and reports the sprites | writes each actor as a value, its scripts, its handlers, and its bindings, and the component that draws a slot; pushes and raises from its own code |
| combat | places each fighter's bodies and strikes, finds every contact, applies the hitstop, knockback, stun, and invincibility each declares, writes the payload, and raises `Hit` and `Hurt` | writes each fighter as a part of an actor, its moves and their starts, and the scripts that answer a hit; draws weapons and flicker from what `Fighters` reports; on ActorKit alone, calls `CombatKit::tick` after `ActorKit::tick` and freezes the stopped |
| the scene | spawns the actors written in the world, follows one with the camera, carries every other through the openings its reach allows, runs ActorKit's tick and CombatKit's, wakes and freezes each by its rule and its hitstop, and builds the frame | writes the actors in the world, hands over the camera, names the followed actor, and calls `tick`, `layers`, and `fade` |

## Provided and left to your game

| Feature | Status | Page |
|---|---|---|
| areas with their own maps and art; openings in walls and at spots; one-way and two-way links | provided | [areas.md](areas.md) |
| an area's map layers, each at its own depth, and its actor slots among them; see-through cells through a sheet's transparent index | provided | [areas.md](areas.md#maplayer), [drawing.md](drawing.md) |
| a depth an area reserves for a layer of the game's own, of any kind, found by name | provided | [areas.md](areas.md#reservedlayer) |
| the depths of the areas on screen spread so every lower declared depth is under every higher one | provided | [drawing.md](drawing.md#how-the-layers-stack) |
| layouts and areas named; a place found by the names of its layout and area | provided | [areas.md](areas.md#placeof) |
| several layouts in one world, each with its own cell size, view, and settings; openings leading between them | provided | [areas.md](areas.md#layout) |
| the data checked: names, placement, overlap, destinations, scroll and seam geometry, layers, slots, and actor entries | provided | [areas.md](areas.md#validate) |
| what is solid: the collision map, off the map, the way out through an exit, the next area past a seam | provided | [camera.md](camera.md#areasolids) |
| a scroll, a fade, and a seamless join, each tick by tick | provided | [camera.md](camera.md#follow) |
| areas drawn through chains of seams, as deep as the layout says | provided | [camera.md](camera.md#shown) |
| the camera within an area through `CameraKit::follow` or a law of the game's own | provided | [areas.md](areas.md#cameralaw) |
| the world running as a scene: one actor followed by id or name, the tick, the frame | provided | [scene.md](scene.md) |
| actors written in the world at three levels, each level its reach; spawned at any time | provided | [areas.md](areas.md#areaactor-layoutactor-worldactor), [scene.md](scene.md#spawn) |
| an actor through an opening inside its reach by the opening's transition; `Stop`, `Despawn`, or `Hide` at the edge | provided | [scene.md](scene.md#the-edge-of-a-reach) |
| every actor awake or frozen by its rule, or by hand | provided | [scene.md](scene.md#awake-or-frozen) |
| actors as values; a set; one tick that walks, detects, and steps scripts; five triggers and your own; movers of any type; sprites reported per place and slot | provided | [actors.md](actors.md), [triggers.md](triggers.md), [movers.md](movers.md), [drawing.md](drawing.md#sprites) |
| an actor pushed against what is solid to it in place of its walk; a trigger raised on an actor by your code; parts of any type carried on an actor for other modules | provided | [actors.md](actors.md#push), [actors.md](actors.md#raise), [actors.md](actors.md#anypart-parts) |
| bodies and strikes for each facing; moves of startup, active, and recovery ticks with cancel windows, each strike out through ticks of its own, and one hit a body each time a move plays; starts from your input or a script; contacts reported once a meeting; hitstop, knockback, stun, and invincibility; `Hit` and `Hurt` with the side; a payload value | provided | [combat-kit.md](combat-kit.md) |
| contact between boxes you place yourself, on a stage of your own | provided | [combat-kit.md](combat-kit.md#the-pure-level) |
| health, damage, death, and drops | left to your game: a `Hurt` script over the payload value and an own value | [concepts.md](concepts.md#combat), [combat-kit.md](combat-kit.md#hit-hurt-on) |
| combat run by the scene: CombatKit's tick after ActorKit's, the actors in hitstop frozen | provided | [combat-kit.md](combat-kit.md#on-the-scene), [scene.md](scene.md#awake-or-frozen) |
| a weapon drawn during a move, and an actor flickering while invincible | left to your game: draw from `active` and `invincible` through the scene's `dress` | [drawing.md](drawing.md#strikes-and-flicker), [how-to.md](how-to.md#draw-a-weapon-during-a-move) |
| hit sounds and effects | left to your game: read `contacts` each tick | [how-to.md](how-to.md#read-the-hits-of-a-tick) |
| a hitstop that holds the actor's walk and scripts on ActorKit alone | left to your game: freeze each stopped fighter | [how-to.md](how-to.md#freeze-the-stopped-on-actorkit-alone) |
| a press kept through a move, and motion inputs | left to your game: your input code sets a start's member | [how-to.md](how-to.md#buffer-a-press-by-hand) |
| openings that open and shut (a locked door, a shutter) | left to your game: a solid query of your own over the module's | [how-to.md](how-to.md#shut-a-door) |
| a scroll or a seam from a spot | left to your game: a spot fades; for a scroll from inside an area, a wall opening whose doorway cells reach the spot | [areas.md](areas.md#transition) |
| more than one thing followed by the camera | left to your game: follow one, and drive the camera by hand for the rest | [how-to.md](how-to.md#drive-the-camera-by-hand-beside-the-scene) |
| touch, nearness, and Interact between two sets | left to your game: put the actors in one set, or let scripts exchange through your values | [concepts.md](concepts.md#several-sets) |
| several things counted on one tick | left to your game: a command, done once for each script that asks | [scripts.md](scripts.md#count-with-a-command) |
| random behavior | left to your game: a value your code rolls, or a command whose handler rolls | [how-to.md](how-to.md#give-a-script-something-random) |
| saving and loading | left to your game: copy your state, which carries the scene or the camera and the actors | [how-to.md](how-to.md#save-and-load-by-copying-the-scene) |
