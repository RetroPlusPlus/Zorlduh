# Troubleshooting

Symptoms, their causes, and the fix for each: first the world, the camera, and the scene, then the actors,
then combat. The last sections list every compile error and every exception of the three header sets.

## Contents

The world, the camera, and the scene

- [The camera holds still](#the-camera-holds-still)
- [The next area lands off to one side](#the-next-area-lands-off-to-one-side)
- [The screen past an area's edge shows what is under the world](#the-screen-past-an-areas-edge-shows-what-is-under-the-world)
- [A layer of your own shows in the current area alone](#a-layer-of-your-own-shows-in-the-current-area-alone)
- [validate throws at startup](#validate-throws-at-startup)
- [A sprite snaps or slides as the area changes](#a-sprite-snaps-or-slides-as-the-area-changes)
- [The thing followed walks past a door](#the-thing-followed-walks-past-a-door)
- [A scroll or a fade starts at an unexpected place](#a-scroll-or-a-fade-starts-at-an-unexpected-place)
- [The followed actor goes through every opening](#the-followed-actor-goes-through-every-opening)
- [An actor of a scene is held at a door](#an-actor-of-a-scene-is-held-at-a-door)
- [An actor of a scene stands still](#an-actor-of-a-scene-stands-still)
- [A hidden actor stays away](#a-hidden-actor-stays-away)
- [A scene's lookup throws](#a-scenes-lookup-throws)

The actors

- [A script stays off](#a-script-stays-off)
- [Interact goes unanswered](#interact-goes-unanswered)
- [Touch goes unanswered](#touch-goes-unanswered)
- [Near goes unanswered](#near-goes-unanswered)
- [A script answers its trigger once](#a-script-answers-its-trigger-once)
- [A change shows up a tick later](#a-change-shows-up-a-tick-later)
- [A count comes up short](#a-count-comes-up-short)
- [An actor is missing from the screen](#an-actor-is-missing-from-the-screen)
- [An actor is drawn in the wrong place](#an-actor-is-drawn-in-the-wrong-place)
- [An actor slides across the screen when moved](#an-actor-slides-across-the-screen-when-moved)
- [An actor stands still](#an-actor-stands-still)
- [An actor walks through things](#an-actor-walks-through-things)
- [An actor is held in place](#an-actor-is-held-in-place)
- [An actor stops at a doorway](#an-actor-stops-at-a-doorway)
- [An actor stands beyond its area's edge](#an-actor-stands-beyond-its-areas-edge)
- [The hero walks off the screen](#the-hero-walks-off-the-screen)
- [Actors in two sets pass through each other](#actors-in-two-sets-pass-through-each-other)

Combat

- [A strike lands on nothing](#a-strike-lands-on-nothing)
- [A strike lands more than once](#a-strike-lands-more-than-once)
- [A move starts again while the button is held](#a-move-starts-again-while-the-button-is-held)
- [A press goes unanswered](#a-press-goes-unanswered)
- [A Hurt script stays off](#a-hurt-script-stays-off)
- [An actor dies on its first hit](#an-actor-dies-on-its-first-hit)
- [A stopped actor keeps moving](#a-stopped-actor-keeps-moving)
- [A knocked-back actor goes through a wall](#a-knocked-back-actor-goes-through-a-wall)
- [A knockback goes the wrong way, or nowhere](#a-knockback-goes-the-wrong-way-or-nowhere)
- [A fighter's members throw](#a-fighters-members-throw)

Reference

- [Compile errors](#compile-errors)
- [Exceptions](#exceptions)
- [validate's messages](#validates-messages)

## The camera holds still

| Cause | Fix |
|---|---|
| The area, reaching across its seams, is smaller than the view along that axis. | The camera holds still along an axis smaller than the view until the next transition. Make the area at least a view across to follow along it. |
| A seam or a scroll has left the camera away from the law's place, and the box stands still. | The camera comes to the law's place as the box walks toward it, a step a tick ([camera.md](camera.md#how-it-follows)). |
| The box walks away from the law's place. | The camera moves with the box's own steps toward the law's place alone: walking back from an edge, it waits until the box is centered again. |
| `follow` is left out of the tick, or handed a box from an earlier tick. | Call `camera.follow(world, box)` once every tick, with the box where it is now. |
| On a scene, `scene.following()` is `ActorKit::kNoId`. | Call `scene.follow(id)` or `scene.follow(name)`; the followed actor's removal leaves it at `kNoId`. |
| A camera law of your own returns one place. | Check the law against [`CameraLaw`](areas.md#cameralaw)'s arguments: the area's rectangle, the view's size, the box's center. |

## The next area lands off to one side

A scroll sets the next area against the wall the thing went out through, lined up so its entrance span is
level with the exit span, then shifted by the destination's `offset`. The camera slides along the exit's
axis and stays where it was across it ([camera.md](camera.md#a-scroll-in-numbers)).

| Cause | Fix |
|---|---|
| The two spans sit at different places along their walls, so the next area is attached off to one side. | Set the layout's `scrollAligns`: the camera also moves across, into the next area, when that area is at least a view wide there. |
| The next area is narrower than the view. | It lands where the opening lines it up, whatever `scrollAligns` says: center the spans, or give the next area the view's size. |
| A seam left the camera where the first area had it. | The camera comes into the next area's own place as the box walks toward it ([camera.md](camera.md#a-seam-in-numbers)). |
| A destination's `offset` is set. | The offset shifts the next area, in cells, from where the spans line it up. |

## The screen past an area's edge shows what is under the world

An area is its own map. Where the view reaches past an edge of an area that stands alone there, the layers
below the world show through.

| Cause | Fix |
|---|---|
| The area is smaller than the view. | Make each area at least the view's size, or draw a layer of your own under the world's, such as a backdrop below the ground's depth. |
| The neighbor beyond a seam is more seams away than the layout's `seamDepth` allows. | Raise `seamDepth`, or set it to 0 for any number ([areas.md](areas.md#layout)). |
| The neighbor is joined by a scroll or a fade. | Those draw the next area while they run; a neighbor drawn all the time is a seam. |
| The view is larger than the part of the screen you meant for the world. | Set the layout's `view` to the world's part of the screen ([how-to.md](how-to.md#keep-part-of-the-screen-for-something-else)). |

## A layer of your own shows in the current area alone

| Cause | Fix |
|---|---|
| The layer is built for the current area, and a neighbor across a seam, or the area scrolling in, is on screen. | Build it for every area `camera.shown(world)` lists, each with that area's `Shown` ([how-to.md](how-to.md#draw-a-layer-of-your-own-among-the-worlds)). |
| One key serves every area. | Give each area's layer a key of its own, with the area's numbers in it, so each keeps its own scroll. |
| The layer takes the current area's scroll. | Take `shown.scroll` for each area. |
| The layer's depth is the declared one. | Take `WorldKit::LayerZ(world, shown, name)` or `ActorZ(world, shown, slot)` with that area's `Shown`: with several areas on screen the depths are spread ([drawing.md](drawing.md#how-the-layers-stack)). |

## validate throws at startup

`WorldKit::validate` names the layout and the area by index and by name, and the layer, slot, opening or
actor by name, then says what is wrong: [validate's messages](#validates-messages) has each one.

| What the message says | Fix |
|---|---|
| `… is at the same depth as layer '…'` | Two layers or slots of one area share a depth. Give each its own; areas on screen together are spread by the module. |
| `… is at a depth out of range for a world of N areas` | A depth times the number of areas leaves `std::int32_t`. Use smaller depths: consecutive numbers work. |
| `… has art but no map` | A map layer's `tiles` is null. A layer of your own is a `WorldKit::ReservedLayer`, written with a name and a depth alone. |
| `… must be in one wall or at one spot` | An opening sets exactly one of `side` and `at`: this one sets both, or leaves both empty. |
| `… scrolls, so it and '…' must be in facing walls` | A scroll goes from a wall to the facing wall: east to west, north to south. A spot fades. |
| `… joins seamlessly into '…', which does not lead back to it` | Both ends of a seam lead to each other, both seamless, with opposite offsets. |
| `… leads to '…' in area N of layout M, which has no such opening` | The `opening` name in `leadsTo` is spelled as the far opening's `name`. |
| `actor N '…' is named twice` | Actor names are unique across the whole world, every level together. |

## A sprite snaps or slides as the area changes

The engine matches a sprite by its key across every layer of a frame and eases it from where the key was
on the tick before, and it eases a layer's scroll the same way.

| Cause | Fix |
|---|---|
| The sprite is on a layer for every area, such as `WorldKit::Actors`, whose scroll changes with the current area, so it eases into place over the ticks after. | Give the sprite that jumps with the camera a fresh key on that tick, or draw each area's actors on a layer of that area's own ([drawing.md](drawing.md#three-ways-to-draw-actors)). |
| The actor moved into another area's layer, so its position and its layer both jumped. | Call `actors.fresh(id)` on that tick ([drawing.md](drawing.md#fresh-keys)). A scene does it for its actors. |
| An actor's sprite eases across the screen after a warp. | Call `fresh` on the tick of the `moveTo`. |
| A layer of your own keyed by its place in a list. | Key every layer by the thing it is, so it keeps its key from frame to frame. |

## The thing followed walks past a door

| Cause | Fix |
|---|---|
| The doorway cells of the collision map hold another value than the layout's `open`. | The map says what is walkable: write the doorway cells open. |
| The opening's `span` misses the doorway's cells. | A span counts cells along its wall from the map's top-left, both ends included ([areas.md](areas.md#span)). |
| The opening's `leadsTo` is left at its default. | It is an entrance only, solid past its gap. Give it a destination. |
| By hand, the walk passes a query other than `camera.solids(world)`. | The camera's query is what opens the way out through an exit's span ([camera.md](camera.md#areasolids)). |
| The actor is held by its confinement. | A walker other than the player stops at its area's edge by default ([An actor stops at a doorway](#an-actor-stops-at-a-doorway)). |

## A scroll or a fade starts at an unexpected place

| What you see | Why |
|---|---|
| A thing standing on stairs it was put on stays there. | A spot starts a fade when a center comes into it from outside: step off and back on ([camera.md](camera.md#follow)). |
| The thing walks into the wall beside a door and stops. | The span alone starts a transition; past the wall beside it the solid query holds the box. |
| A transition starts as the thing's edge reaches the wall. | The box's center crossing the wall starts it, within the span. |
| An actor of a scene goes into the next area while the screen holds still. | Every actor but the followed one goes through by itself; the camera follows one ([scene.md](scene.md#where-an-actor-goes-through-an-opening)). |

## The followed actor goes through every opening

While the camera follows an actor, it goes through every opening that leads somewhere, as the player
does, and its reach and `atEdge` wait.

| To | Do |
|---|---|
| keep it in its area | follow another actor: the first takes its own reach and `atEdge` again ([scene.md](scene.md#follow-and-following)) |
| hold the screen at one area | leave the opening's `leadsTo` at its default, or keep the thing out of the doorway with a solid actor |

## An actor of a scene is held at a door

| Cause | Fix |
|---|---|
| Its reach is its area: it is written in an area's `actors`. | Write it in the layout's or the world's `actors`, or set `scene.actor(id).reach(…)` ([how-to.md](how-to.md#let-an-actor-roam-beyond-its-area)). |
| Its reach is its layout, and the door leads into another layout. | Set `Reach::World`. |
| The opening leads nowhere. | Every actor stops there. Give the opening a `leadsTo`. |
| It was spawned by a script or by `actors().spawn`. | Such an actor takes `Reach::Area`. Set its reach through `scene.actor(id)`. |
| Its reach was made smaller while it stood beyond the edge. | A reach governs the next crossing: the actor stays where it is. |

## An actor of a scene stands still

| Cause | Fix |
|---|---|
| Its `awakeWhen` is `OnScreen` or `InLayout`, and its area or layout is off screen. | It wakes when they come on screen ([scene.md](scene.md#awake-or-frozen)). Set `AwakeWhen::Always` for one that runs everywhere. |
| It was frozen by hand. | Call `scene.actor(id).wake()`. |
| It is hidden. | Put it back with `actors().moveTo` ([A hidden actor stays away](#a-hidden-actor-stays-away)). |
| A scroll or a fade is running. | The whole world holds still while one runs, and carries on after it. |
| Its fighter is in hitstop. | The scene freezes it for the stop's length, and it wakes after ([scene.md](scene.md#awake-or-frozen)). |
| Its fighter is stunned, or its move `holds`. | It stands until the stun or the move runs out ([combat-kit.md](combat-kit.md#stopped-and-stunned)). |
| `scene.tick` is left out of the tick. | Call it once a tick. |
| It is held by its drive, a wall, or a solid actor. | See [An actor stands still](#an-actor-stands-still). |

## A hidden actor stays away

`AtEdge::Hide` takes an actor out of the world, outside every area, until your game puts it back.

| Cause | Fix |
|---|---|
| Your game has yet to put it back. | Call `scene.actors().moveTo(id, place, at)`; on the next tick it is in the world again, awake by its rule, shown fresh ([scene.md](scene.md#the-edge-of-a-reach)). |
| It was removed: its `atEdge` is `Despawn`. | A removed actor's id is retired. Spawn it again from its entry with `scene.spawn`. |
| It hides again at once. | Put it back inside its reach, clear of the opening that took it out. |

## A scene's lookup throws

| Cause | Fix |
|---|---|
| `follow(name)` or `actor(name)` names an entry left unnamed. | An unnamed actor is found by its id: keep the id `spawn` returns, or give the entry a `name`. |
| The actor of that name was removed. | A removed actor's name is free again; `actor(name)` throws until another live actor takes it. |
| A `SceneActor` is kept past its actor's removal. | Every member but `id` throws once its actor is removed: ask `scene.actors().has(id)` first. |
| `spawn` is handed a name a live actor has. | Names are unique among live actors. |

## A script stays off

| Cause | Fix |
|---|---|
| Its trigger has yet to happen to this actor. | See the next three sections for Interact, touch, and near. |
| The script's `when` was false at the moment the trigger happened. | `when` is tested once, when the trigger happens. Make the condition true before the trigger, or start the script on `ActorKit::Becomes` of the condition's value. |
| The script has a `from`, and its trigger is touch, near, enter, or becomes. | Leave `from` at `Any`: a side applies to `Interact`, to triggers bound to `actedOn`, and to raised triggers. |
| Its `on` is a trigger of your own that the trigger map leaves out, or the map is missing from the config. | Add the row, and set `.triggers` in your `ActorKit::Config` ([triggers.md](triggers.md#triggers-of-your-own)); or, for a trigger your code sets off, raise it ([actors.md](actors.md#raise)). |
| Its trigger is raised with `Actors::raise` from another side than its `from`. | Raise it with the side the script names, or set the script's `from` to `Any`. |
| Its trigger is raised on another actor, or with the default `ScriptKit::Trigger{}`. | Raise it on the actor whose script it is, with the script's own trigger. |
| Its `on` is `ActorKit::Enter` and the actor is in another area than the camera. | It starts when the camera comes into the actor's area. An actor your code moves into the camera's area with `moveTo` keeps its `Enter` scripts off. |
| Its `on` is `ActorKit::Becomes(value)` and the value was already true on the actor's first tick. | The trigger happens when the value goes from false to true. Start it false. |
| The script is still running from an earlier trigger. | See [A script answers its trigger once](#a-script-answers-its-trigger-once). |
| The actor is frozen. | A frozen actor's triggers hold as they are. Wake it ([actors.md](actors.md#freeze-wake-and-frozen)). |

To see whether a script is running, ask the actor's processor: `actors.processor(id).running(script)`.

## Interact goes unanswered

| Cause | Fix |
|---|---|
| `Config::interactAction` is unset. | Set `.interactAction = Action::Interact`, with your own enumerator. |
| The acting actor's `actions` is empty. | Add `.actions = {{Action::Interact, &Input::interact}}`. |
| The member that drives the row stays false. | Fill it each tick from the engine's input, and bind the action in the `ActionMap` you give the platform. |
| The acting actor faces another way. | Interact acts on the actor one pixel beyond the middle of the side the actor faces ([triggers.md](triggers.md#acted-on)). |
| The acting actor stands off to one side, so the point misses the target's box. | Make the target's box as wide as the place the player stands, or make the target solid so the hero stops squarely against it. |
| A gap separates the two boxes. | Make the target solid, so a walker stops with the boxes meeting. |
| The target's `box` is empty. | Give it a box. |
| The script's `from` names another side. | `ActorKit::Below` is the acting actor standing below the target and facing up. |
| The two actors are in different `Actors` values. | Put them in one set ([concepts.md](concepts.md#several-sets)). |
| The target is frozen. | An action aimed at a frozen actor goes to the next awake actor whose box holds the point. Wake the target. |
| The acting actor is frozen. | Its actions wait for its first tick awake. Wake it. |

## Touch goes unanswered

| Cause | Fix |
|---|---|
| The moving actor's `setsOff` lacks the trigger. | Add `ActorKit::On::Touch`, or your own touch trigger's enumerator, to its `.setsOff`. |
| The touched actor is solid: a walker stops against a solid actor before the boxes overlap. | Make it passable, or use `Interact` or `Near` for a solid actor. |
| One of the two boxes is empty. | Give both a box. An actor with a mover has its mover's. |
| The two actors are in different areas or different sets. | Touch works within one area and one `Actors` value. |
| The two already overlapped. | The trigger happens on the first tick of an overlap. For the whole time it lasts, read `ActorKit::Touched`. |

## Near goes unanswered

| Cause | Fix |
|---|---|
| The moving actor's `setsOff` lacks the trigger. | Add `ActorKit::On::Near`, or your own near trigger's enumerator. |
| The distance is measured between the two boxes, edge to edge, and a box at the actor's feet is farther from things above it than its art is. | Raise the distance, or enlarge the box. |
| A setter was already within the distance. | The trigger happens when the first setter comes within the distance, and again after every setter has left. |
| The two actors are in different areas or different sets. | Near works within one area and one `Actors` value. |

## A script answers its trigger once

A trigger starts a script that is off, and a script still running carries on where it is.

| Cause | Fix |
|---|---|
| The body ends in a loop or a `waitWhile` that lasts. | Let the body end, so the script is off for the next trigger. |
| The body has a long `wait`, and the trigger happens again during it. | Shorten the body, or move the long part into a second script started by a value. |
| The script reads a value after a `set`, which takes a second tick, and the trigger happened on that tick. | This is one tick: out of reach of a player's presses read with `justPressed`. |

## A change shows up a tick later

A script's `set`, command, `ActorKit::spawn`, and `ActorKit::remove` are written at the start of the next
tick ([scripts.md](scripts.md#when-a-request-is-written)).

| What you see | Why |
|---|---|
| A value a script set is unchanged right after `tick` returns. | The request is written in step 1 of the next `tick`. |
| A script's second `set` lands a tick after its first. | After asking for something, a script reads values on the next tick, and a `set` whose new worth reads a value waits for it. |
| An actor a script spawned stands idle for a tick. | It is spawned in step 1 and takes part from the tick after; `Sprites` reports it at once. |
| `Actors::set` from your code shows at once. | Your own call writes directly. |

## A count comes up short

Several scripts each did `set(Count, Count + 1)` on one tick. Each read the same `Count`, and the writes
replaced one another. Count with a command ([scripts.md](scripts.md#count-with-a-command)).

## An actor is missing from the screen

| Cause | Fix |
|---|---|
| Your frame leaves out the `Sprites` call for the actor's `slot`, or the names differ. | Call `Sprites` with the same slot name, and hand the result to a layer. |
| The actor is in another area than the `place` you passed. | `Sprites` returns the actors of one place. Ask for every area `camera.shown(world)` lists. |
| The actor is in the area scrolling in, and appears when the scroll ends. | Your frame draws the camera's area alone. Draw every area `camera.shown(world)` lists, each on its own layer ([drawing.md](drawing.md#three-ways-to-draw-actors)). |
| Every look's condition is false and the actor's `mover` is empty. | End the `look` list with an unconditional look. |
| The mover's frame is a palette-only frame. | Give the walk animations frames with a `tileIndex`. |
| The actor was removed, or is hidden. | Check `actors.has(id)`, and on a scene `scene.actor(id).hidden()`. |
| The slot's depth is under a map layer that covers it. | Raise the slot's `z` in your world. |

## An actor is drawn in the wrong place

| Cause | Fix |
|---|---|
| The sprite layer has a different scroll from the world: sprites are in the area's pixels. | Give each area's layer the scroll `camera.shown(world)` lists for that area. |
| The position is read as the actor's center or feet. It is the top-left of its art. | Offset by the art's size where you set the position. |
| The actor is drawn over something it stands behind, or under something it stands in front of. | Sprites sort by the bottom of the box. Put the box at the actor's feet ([drawing.md](drawing.md#depth-within-a-slot)). |
| Two things must always stack one way. | Give them different slots. |

## An actor slides across the screen when moved

| When | Cause | Fix |
|---|---|---|
| after `moveTo` | The sprite is eased from the old position to the new one. | Call `actors.fresh(id)` on the tick you move it ([drawing.md](drawing.md#fresh-keys)). |
| when the player comes into the next area | Its position jumps to the next area's pixels and its sprite to that area's layer. | Call `fresh` for it on the tick `step.entered` holds a place ([how-to.md](how-to.md#follow-the-player-with-the-camera)). |
| when the camera changes area, every actor slides into place | The actors are on one layer for every area, such as `WorldKit::Actors`, whose scroll jumps at the change. | Draw each area's actors on a layer of that area's own, or run the world as a scene ([drawing.md](drawing.md#three-ways-to-draw-actors)). |

## An actor stands still

| Cause | Fix |
|---|---|
| Its `mover` is empty. | Set `.mover` with `movedBy`. |
| Its drive is a direction value that holds `Dir::None`. | Have a script set the value, or start it at a direction in `ownValues`. |
| Its drive is a member of your input that stays empty. | Fill the member each tick. |
| Its drive function returns an empty heading: with the player in another area, `PlayerX` and `PlayerY` equal the actor's own position. | This is the heading toward the player doing its work. |
| The camera is in a scroll or a fade, and walking waits until it ends. | Keep calling `camera.follow` every tick so the transition finishes. |
| `tick` is skipped for the actor's set. | Call `tick` once per tick for each `Actors` value. |
| It is frozen. | A frozen actor stands. Wake it ([actors.md](actors.md#freeze-wake-and-frozen)). |
| Your code pushes it on every tick. | A push takes the place of the walk it is used in ([actors.md](actors.md#push)). Stop pushing once the knockback or the hold is over. |
| It is held by something solid. | See [An actor is held in place](#an-actor-is-held-in-place). |
| The mover itself stands. | For a `TopDownMovement` walker, see that module's `docs/troubleshooting.md`, "The walker stands still". |

## An actor walks through things

| Cause | Fix |
|---|---|
| The other actor's `solid` is false, or its box is empty. | Set `.solid`, and give it a box. |
| The two actors are in different `Actors` values. | Walking actors stop at the solid actors of their own set. |
| The other actor is the player, and the walker's `solidToPlayer` is false. | Leave `solidToPlayer` at its default, `true` ([actors.md](actors.md#actor)). |
| The walker's own collision shape is empty. | Set the shape in the mover's config. |
| The actor was put there by `spawn` or `moveTo`, which place it exactly, walls included. | Choose a position in open ground. |
| It was pushed with `Actors::push`, and its `mover` is empty: such an actor is moved by its push outright. | Give it a mover with a `push`, or test the solids yourself before you push it. |
| It was pushed, and its own mover's `push` moves it straight through the solids. | Test each step with `solids.solidBox` in the mover's `push` ([movers.md](movers.md#a-mover-of-your-own)). |
| The map's walkable value differs from the layout's `open`. | Set `open` in your `WorldKit::Layout`. |
| The two boxes already overlapped as the walk began: two solid actors that overlap walk apart ([movers.md](movers.md#what-a-mover-collides-with)). | Spawn and move actors apart. For a gate that shuts while a walker stands in it, have its script wait until the box is clear: `waitWhile(ActorKit::Touched)` before the `set`, with `ActorKit::On::Touch` in the walker's `setsOff`. |

## An actor is held in place

A walker whose box overlaps a solid cell of its area's map stays where it is.

| Cause | Fix |
|---|---|
| The actor was spawned or moved into a wall. | Choose a position in open ground. |
| The world's `at` for an entry is inside a wall. | An entry's `at` is exact, walls included. |

## An actor stops at a doorway

Every actor but the player has its walk held inside its [confinement](actors.md#confinement), and the
default, `Area`, holds it inside its area, at an open doorway too.

| Cause | Fix |
|---|---|
| Its confinement is `Area`, the default. | Set `actors.confinement(id, ActorKit::Confinement::Layout)`, or `None` for a doorway into another layout. On a scene, set its reach. |
| Its confinement is `Layout`, and the doorway leads to another layout. | Set `ActorKit::Confinement::None`. |
| The doorway's opening leads nowhere: its `leadsTo.area` is `WorldKit::kNoArea`. | Every actor stops there. Give the opening a `leadsTo` in your world. |
| It is the player's actor and stops anyway. | Call `actors.player(id)` for it ([how-to.md](how-to.md#follow-the-player-with-the-camera)). |

To take an actor through while its walk stays in its area, move it from your code when it reaches the edge
([how-to.md](how-to.md#send-an-actor-to-another-area)).

## An actor stands beyond its area's edge

Its confinement let it walk out through an opening, and ActorKit keeps it in its area, in that area's
pixels, beyond the edge.

| Cause | Fix |
|---|---|
| Your code leaves it in its area once it has walked out. | Move it into the next area with `moveTo` when its box has passed the edge, and call `fresh` on that tick ([how-to.md](how-to.md#send-an-actor-to-another-area)), or run the world as a scene, which does it. |
| It was meant to stay in its area. | Set its confinement back to `ActorKit::Confinement::Area`. |

## The hero walks off the screen

The player walks out through an opening and the screen stays where it was: ActorKit reads the camera, and
your game moves it. After `ActorKit::tick`, call `camera.follow` with the hero's box and apply the step
with `moveTo` ([how-to.md](how-to.md#follow-the-player-with-the-camera)), or hand the camera to a scene
and `follow` the hero.

## Actors in two sets pass through each other

Touch, near, Interact, and solidity work within one `Actors` value.

| To | Do |
|---|---|
| have them touch, block, or act on each other | spawn them into the same `Actors` value |
| have one react to an event in the other | exchange through a value of your game's, with both sets ticked under the same bindings ([how-to.md](how-to.md#keep-several-sets-and-choose-their-layers)) |

## A strike lands on nothing

| Cause | Fix |
|---|---|
| The body's team is missing from the strike's `hits`, or the body's team is `Team{}`. | List the team: `.hits = {Team::Enemy}`, and give every body a `team`. |
| The body is the striker's own. | A strike passes over its own actor's bodies. |
| Both actors are solid and their bodies are their collision boxes, so they stop side by side. | Make the one that hurts to touch passable, `solid = false` and `solidToPlayer = false`, or reach its body and strike past its collision box ([combat-kit.md](combat-kit.md#body)). |
| The body or the strike has an `on` that is false, or the body is invincible. | Read `fighters.invincible(id)`, and the values `on` reads. |
| The strike is a move's, and the move is outside the strike's ticks: its `during`, or the move's active ticks by default. | Give the strike the ticks it is out in, its `during`, or give the move `active` ticks ([combat-kit.md](combat-kit.md#strike)). |
| The strike's box faces the wrong way. | A `Faced` made from one box is that box every way; use `Faced::turned` or four boxes for a reach ahead. |
| The two actors are in different areas. | Contact is read area by area. |
| On ActorKit alone, `CombatKit::tick` is left out of the tick, or called before `ActorKit::tick`. | Call it each tick, right after `ActorKit::tick`. The scene calls it for you. |
| The actor was spawned this tick. | A fighter takes part from the tick after its spawn: `fighters.has(id)` turns true then. |

## A strike lands more than once

| Cause | Fix |
|---|---|
| The strike's `again` is above 0. | `again` hits a body it stays on every `again` ticks; leave it at 0 for one hit. |
| The move started again: each time it plays, it hits each body once. | That is the move's next swing. |
| The body was out of play and came back while the strike lay on it. | A body back in play meets anew: invincibility running out under a hazard hits again. |
| Two of the fighter's hazards, or a hazard and a move's strike, lie on the body. | Each makes its own contact; the strikes of one move hit a body once each time the move plays. |

## A move starts again while the button is held

A start's member is read on every tick the fighter may start a move. Set the member from the press
alone, as `justPressed` reads it, for one move a press ([combat-kit.md](combat-kit.md#start)).

## A press goes unanswered

| Cause | Fix |
|---|---|
| A move plays outside its cancel window. | Presses during it are passed over: give it a `cancel` window, or buffer the press ([combat-kit.md](combat-kit.md#start)). |
| The fighter is stunned, stopped, or its actor frozen. | Presses are read again once it is free. |
| An earlier start in `starts` started its move on that tick. | The first start whose member is true and whose move may start, starts. |
| A move was begun with `begin` for that tick. | A begun move comes first. |
| The move has 0 ticks. | Give it `startup`, `active`, or `recovery` ticks. |

## A Hurt script stays off

| Cause | Fix |
|---|---|
| Its `from` is a side the striker lies off. | `from` is the side the other actor lies on; leave it `Any` for every side ([combat-kit.md](combat-kit.md#hit-hurt-on)). |
| It is running from an earlier hit. | A running script is left running; a second hit starts it once it ends. |
| Its `when` is false. | The raise is used up; check the values `when` reads. |
| It is checked on the tick of the hit. | It starts in the next tick's triggers step. |

## An actor dies on its first hit

A script that sets a value and then reads it stops at the read until the `set` is written, on the next
tick. `set(Health, Health - Damage), when(Health <= Damage, …)` reads the new health there, already
lowered. Test the new value: `when(Health <= 0, …)` ([combat-kit.md](combat-kit.md#hit-hurt-on)).

## A stopped actor keeps moving

CombatKit reports hitstop and holds the fighter's own move, stun, knockback, and invincibility; the
actor's walk and scripts are ActorKit's. The scene freezes each fighter `fighters().stopped(id)` reports.
On ActorKit alone, freeze each one yourself, and wake it when the stop runs out
([combat-kit.md](combat-kit.md#stopped-and-stunned)).

## A knocked-back actor goes through a wall

| Cause | Fix |
|---|---|
| The actor's `mover` is empty. | A push moves an actor whose mover is empty outright, walls included: give it a mover with a `push`. |
| The wall is a solid actor whose box overlaps the pushed one as the walk begins. | Two solid actors that overlap walk apart; place them apart. |

## A knockback goes the wrong way, or nowhere

| Cause | Fix |
|---|---|
| The two actors' boxes share one center. | The direction is `Dir::None`, and the struck stays where it is. |
| The striker lies diagonally, as far to one side as above or below. | The push runs along the horizontal. |
| The struck is in hitstop. | The knockback starts after the stop. |
| The strike's `knockback.pixels` is 0. | Set the pixels. |

## A fighter's members throw

`Fighters::active`, `begin`, `cancel`, `stopped`, `stunned`, and `invincible` throw for an actor whose row is
missing: one spawned since the last `CombatKit::tick`, one removed, or one whose parts lack a `Fighter`.
Check `fighters.has(id)` first.

## Compile errors

| Code that fails to compile | Cause | Fix |
|---|---|---|
| `State state;` for a state with a `WorldKit::Scene` member | A scene is built from the world, a camera, and a config. | Write `State state{.scene = WorldKit::Scene{world, camera, config}};`, or hold it in a `std::optional`. |
| A game state whose `ActorKit::Actors` member is default-constructed | A set is constructed from your `retropp::EngineConfig`. | Write `State state{.actors = ActorKit::Actors{engineConfig}};`, or give the member a default initializer. |
| `#include "WorldKit/scene.h"` fails to find ScriptKit's headers | The target links `WorldKit::WorldKit` alone. | Link `ActorKit::ActorKit`, with ScriptKit added before WorldKit. |
| An `Area`, `Opening`, `Layout`, or `Actor` with designated initializers out of order | C++ takes declaration order: GCC refuses another order, and Clang warns with `-Wreorder-init-list`. | Follow the order in the reference: [areas.md](areas.md), [actors.md](actors.md#actor). |
| `.ownValues = {{Health, true}}` for a `Value<int>` | The starting worth has exactly the value's type. | Write `{Health, 3}`. |
| `.actions = {{Action::Interact, &Input::move}}`, where `move` is another type than `bool` | An action row is driven by a `bool` member. | Add a `bool` member to your input and fill it with `justPressed`. |
| `movedBy<M>(config, drive)` with a drive of another kind | The drive is a member of your input, a `ScriptKit::Value<retropp::Dir>`, or a function of `const ScriptKit::Values&`. | Use one of the three ([movers.md](movers.md#the-three-drives)). |
| `movedBy<M>(…)` with an `M` that lacks one of the mover's members | The mover type has a fixed set of members. | See [movers.md](movers.md#a-mover-of-your-own). |
| A handler written `[](State&, const ScriptKit::Arguments&)` | An ActorKit handler also takes the asking actor's id. | Write `[](State& state, ActorKit::Id asker, const ScriptKit::Arguments& arguments)`. |
| `call(toggle(Open))`, or `stop` or `restart` of a script made by a function | Those three keep the address of a script that outlives the body. | Name a script constant, listed by address. |
| `set(Health, true)`, `when(Health, {…})`, and other mismatched types in a body | ScriptKit checks value types where a script is written. | See ScriptKit's `docs/scripts.md`, "What does not build". |
| `actor.position() + step.move` | A `retropp::Vec2i` adds field by field. | Add the fields: `{.x = at.x + step.move.x, .y = at.y + step.move.y}`. |
| A game state whose `CombatKit::Fighters` member is default-constructed | A `Fighters` is constructed from your `retropp::EngineConfig`. | Write `.fighters = CombatKit::Fighters{engineConfig}`, or give the member a default initializer. |
| `.starts = {{&Input::attack, Move::Slash}}` | A start names its move by its `name`. | Write `{&Input::attack, "slash"}`. |
| `.team = 1` | A team is your own enumerator. | Write `.team = Team::Hero`. |

## Exceptions

| Call | Throws | When |
|---|---|---|
| `WorldKit::validate` | `std::invalid_argument` | the world breaks one of its rules ([validate's messages](#validates-messages)) |
| `WorldKit::placeOf` | `std::out_of_range`, `WorldKit: the world has no layout '…'` | the world lacks a layout by that name |
| `WorldKit::placeOf` | `std::out_of_range`, `WorldKit: layout N '…' has no area '…'` | the layout lacks an area by that name |
| `WorldKit::ActorZ`, by place or by `Shown` | `std::out_of_range`, `WorldKit: layout L '…' area A '…' has no actor slot '…'` | the area lacks the slot |
| `WorldKit::LayerZ`, by place or by `Shown` | `std::out_of_range`, `WorldKit: layout L '…' area A '…' has no layer '…'` | the area lacks the layer |
| `WorldKit::WorldLayers` | `std::out_of_range` | a map holds a value missing from its layer's art |
| `WorldKit::Actors` | `std::out_of_range`, as `ActorZ` | the current area lacks the slot |
| the `Scene` constructors | `std::logic_error`, `WorldKit::Scene: actor '…' is not an ActorKit::Actor` | an entry's `actor` holds another type |
| `Scene::follow(id)`, `actor(id)` | `std::out_of_range`, `WorldKit::Scene: no live actor has id N` | the id is any but a live actor's |
| `Scene::follow(name)`, `actor(name)` | `std::out_of_range`, `WorldKit::Scene: no actor is named '…'` | the name is any but a live actor's |
| `Scene::spawn` | `std::invalid_argument`, `WorldKit::Scene: an actor is already named '…'` | a live actor has the entry's name |
| `Scene::spawn` | `std::logic_error`, as the constructors | the entry's `actor` holds another type |
| every `SceneActor` member but `id` | `std::out_of_range`, naming the id | the actor has been removed |
| `Scene::tick` | what `ActorKit::tick` and `CombatKit::tick` throw | |
| `Scene::layers` | what `WorldLayers` and `ActorKit::Sprites` throw | |
| `ActorKit::Actors::spawn` | `std::invalid_argument`, `ActorKit::Actors::spawn: an actor with a mover takes its box from the mover` | the actor has both a mover and a `box` with a size |
| `ActorKit::Actors::spawn` | `std::invalid_argument`, `…the value with id N is listed twice in ownValues` | a value is listed twice in `ownValues` |
| `ActorKit::Actors::spawn` | `std::invalid_argument`, `…a null script` | a script in `scripts` is a null pointer |
| `ActorKit::Actors::spawn` | `std::logic_error`, ScriptKit's | ScriptKit refuses the actor's scripts: two of one name, a script naming one outside the list, a script that calls itself, an interrupt ring |
| `Actors::place`, `position`, `box`, `facing`, `touching`, `moveTo`, `key`, `fresh`, `get`, `set`, `part`, `act`, `push`, `raise`, `processor`, `confinement`, `freeze`, `wake`, `frozen`, and `player(id)` with an id other than `kNoId` | `std::out_of_range`, `ActorKit::Actors: no live actor has id N` | the id's actor was removed, or the set has yet to hand the id out |
| `Actors::get`, `Actors::set` | `std::out_of_range`, `ActorKit::Actors: actor N owns no value with id V` | the value is outside the actor's `ownValues` |
| `Actors::push` | `std::logic_error`, `ActorKit::Actors::push: actor N has a mover whose type has no push` | the actor's mover is of a type that lacks a `push` member ([movers.md](movers.md#a-mover-of-your-own)) |
| the `TriggerMap` constructor | `std::invalid_argument`, `ActorKit::TriggerMap: trigger N is bound twice` | a trigger is bound twice |
| `ActorKit::lookOf` | `std::out_of_range` | the slot is past the sheet's last |
| `ActorKit::tick` | `std::invalid_argument`, `ActorKit::tick: the config names no world` | `config.world` is null |
| `ActorKit::tick` | `std::out_of_range`, `ActorKit: actor N is in layout L area A, which the world lacks` | an awake actor is in a place outside the world |
| `ActorKit::tick`, `ActorKit::Sprites` | `std::out_of_range`, `ActorKit: actor N reads the value with id V, which is neither its own, ActorKit's, nor bound` | an actor reads a value outside its own, ActorKit's six, and your bindings, on the first tick or frame that reads it |
| `ActorKit::tick` | `std::out_of_range`, `ActorKit: actor N sets a value that is neither its own nor bound` | a script sets a value of your game's and `config.bindings` is empty |
| `ActorKit::tick` | `std::out_of_range`, `ScriptKit::Bindings: no binding for the value with id V` | a script sets a value of your game's that your bindings lack |
| `ActorKit::tick` | `std::out_of_range`, `ActorKit: no handler for command '…'` | a script asks for a command and `config.handlers` is empty |
| `ActorKit::tick`, `Handlers::apply` | `std::out_of_range`, `ActorKit::Handlers: no handler for command '…'` | a script asks for a command your handlers lack |
| `ActorKit::tick`, `ActionRow::performed` | `std::logic_error`, `ActorKit: an action is driven by a member of an input type other than the one handed to tick` | an action row's member belongs to another type than the input |
| `ActorKit::tick` | `std::logic_error`, `ActorKit: a mover is driven by a member of an input type other than the one handed to tick` | a mover's member belongs to another type than the input |
| `ActorKit::tick`, `ActorKit::Sprites`, `AnyBindings`, `AnyHandlers` | `std::logic_error`, `ActorKit: the config's bindings are written for another state type than the one handed to this call` (or `handlers`) | the state is of another type than the bindings or handlers were written for |
| `CombatKit::tick` | `std::out_of_range`, `CombatKit: actor N starts the move '…', which its fighter lacks` | a `Start` names a move missing from the fighter's `moves`, on the first tick the fighter is seen |
| `CombatKit::tick` | `std::out_of_range`, `CombatKit: actor N writes its payload to the value with id V, which is outside its ownValues` | the fighter's `payload` value is missing from the actor's `ownValues` |
| `CombatKit::tick` | `std::out_of_range`, `CombatKit: actor N: CombatKit::Timeline: move '…' has a cancel window ending at tick T, past its L ticks` | a move's `cancel.to` is past its length |
| `CombatKit::tick` | `std::out_of_range`, `CombatKit: actor N: move '…' has a strike out until tick T, past its L ticks` | a strike's `during.to` is past its move's length |
| `CombatKit::tick` | `std::out_of_range`, `CombatKit: actor N's fighter reads the value with id V, which is neither its own, ActorKit's, nor bound` | a body's or a strike's `on` reads a value outside the actor's own, ActorKit's six, and your bindings |
| `CombatKit::tick`, `Start::pressed` | `std::logic_error`, `CombatKit: a start is driven by a member of an input type other than the one handed to tick` | a start's member belongs to another type than the input |
| `CombatKit::tick` | `std::logic_error`, as `Actors::push` | a fighter whose move `holds`, who is stunned, or who is knocked back has a mover of a type that lacks a `push` |
| `CombatKit::tick` | what `ActorKit::AnyBindings` throws | the state is of another type than the bindings were written for |
| `Fighters::active`, `begin`, `cancel`, `stopped`, `stunned`, `invincible` | `std::out_of_range`, `CombatKit::Fighters: actor N has no fighter` | the actor's row is missing ([A fighter's members throw](#a-fighters-members-throw)) |
| `Fighters::begin` | `std::out_of_range`, `CombatKit::Fighters::begin: actor N has no move '…'` | the fighter lacks a move of that name |
| `Fighters::invincible` | `std::out_of_range`, `CombatKit::Fighters::invincible: actor N has B bodies, and body I is past them` | the body index is past the fighter's bodies |
| the `CombatKit::Timeline` constructor | `std::out_of_range`, `CombatKit::Timeline: move '…' has a cancel window ending at tick T, past its L ticks` | a move's `cancel.to` is past its length |
| `Timeline::start` | `std::out_of_range`, `CombatKit::Timeline::start: move I of N` | the index is past the moves |
| `Timeline::activeFrom`, `Timeline::length` | `std::out_of_range` | the index is past the moves |
| `ActorKit::Sprites` | what the mover's `frame` throws | a `TopDownMovement` walker throws `std::logic_error` when the walk animation for its direction is empty |
| a drive function calling `ScriptKit::Values::get` | `std::out_of_range` | the function reads a value of your game's that the actor's scripts, `solid`, `solidToPlayer`, and looks leave unread ([movers.md](movers.md#a-function-of-the-actors-values)) |

`Actors::has`, `remove`, `size`, `ids`, and `player()` are exception-free, and so are the `Camera` members
marked `noexcept`, `Fighters::has` and `contacts`, and every member of `Latches` and `Faced`. An exception thrown by one of your bindings, handlers, movers, or camera laws passes
through.

## validate's messages

Each message starts by naming where: `WorldKit: layout 0 'overworld' area 1 'lake'`, then the layer, slot,
opening, or actor by name. An actor entry is named by its level, its index among that level's `actors` and
its name: `WorldKit: layout 0 'castle' area 0 'hall' actor 0 'guard'`,
`WorldKit: layout 0 'castle' actor 0 ''`, `WorldKit: actor 0 'marker'`.

| Rejected | Message ends |
|---|---|
| a layout whose name is empty | `layout N has no name` |
| two layouts with one name | `is named twice` |
| a cell size of zero or less | `'s cell size must be positive` |
| an area whose name is empty | `area N has no name` |
| two areas of one layout with one name | `is named twice` |
| an area with an empty collision map pointer | `has no collision map` |
| an area with an empty `layers` | `has no layers` |
| a layer whose name is empty | `has a layer with no name` |
| a layer that sets `art` and leaves `tiles` null | `layer '…' has art but no map` |
| a layer whose map is another size than the collision map | `layer '…''s map differs in size from the collision map` |
| two layers or slots in one area with one name | `layer '…' is named twice` |
| two layers or slots in one area at one depth | `layer '…' is at the same depth as layer '…'` |
| a layer or slot at a depth `z` for which `z × N` or `z × N + N − 1` leaves `std::int32_t`, N the number of areas in the world | `layer '…' is at a depth out of range for a world of N areas` |
| an actor slot whose name is empty | `has an actor slot with no name` |
| an opening whose name is empty | `has an opening with no name` |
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

The checks run layout by layout, and within a layout area by area, then the layout's actors; then the
world's actors. The first problem found is the one thrown.
