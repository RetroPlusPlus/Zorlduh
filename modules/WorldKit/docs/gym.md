# The gym

This page walks through the module's third program, a boxing gym run by the [scene](scene.md), as the
[castle](getting-started.md) and the [farm](farm.md) are. It shows CombatKit on the scene: two punches with
a cancel window between them, hitstop, knockback, stun, and invincibility, a body whose `on` follows a
value, a fighter that is a body alone, a hazard that moves, a thrown ball, a move started by a script, and the
program reading the fighters to count hits and to draw gloves and flicker.

| Actor | Where | What it does |
|---|---|---|
| the boxer | the left of the ring | walks by the arrow keys, WASD, or a d-pad; jabs with Z or a pad's B button, hooks with X or A, and tosses a medicine ball with C or Y; the camera follows it |
| the sparring partner | the right of the ring | closes in on the boxer and jabs when it is near; leans away from a hit, by the side it came from |
| the heavy bag | the top-left corner | swings on its chain when hit, and scores what hit it |
| the sandbag | the bottom of the ring | crosses the floor and back, and knocks the boxer back when it runs into it |
| a medicine ball | spawned by the boxer's toss | rolls the way the boxer faced until it hits the partner or the bag, or stops |

The source is [`examples/gym/gym.cpp`](../examples/gym/gym.cpp), with the gym's names in
[`examples/gym/gym.h`](../examples/gym/gym.h), its scripts in
[`examples/gym/scripts/`](../examples/gym/scripts/), and its art and maps in
[`examples/gym/assets/`](../examples/gym/assets/). It builds as the `WorldKit-example-gym` target, and the
code on this page is taken from those files.

## Contents

- [1. Build it](#1-build-it)
- [2. Run it](#2-run-it)
- [3. The art and the map](#3-the-art-and-the-map)
- [4. The fighters](#4-the-fighters)
- [5. The scripts](#5-the-scripts)
- [6. The actors](#6-the-actors)
- [7. The world](#7-the-world)
- [8. The input, the state, and the config](#8-the-input-the-state-and-the-config)
- [9. The tick](#9-the-tick)
- [10. Drawing it](#10-drawing-it)
- [11. Where to go next](#11-where-to-go-next)

## 1. Build it

The program needs the engine as the CMake target `retropp::engine`; LayerKit, CameraKit, and ScriptKit, so
that WorldKit defines `ActorKit::ActorKit` and `CombatKit::CombatKit`; TopDownMovement, whose walkers move
its fighters; and TextKit, which draws the count. Add ScriptKit, TopDownMovement, and TextKit before
WorldKit, and turn the examples on:

```cmake
add_subdirectory(engine)
add_subdirectory(modules/ScriptKit)
add_subdirectory(modules/LayerKit)
add_subdirectory(modules/TopDownMovement)
add_subdirectory(modules/TextKit)
add_subdirectory(modules/CameraKit)
set(WORLDKIT_BUILD_EXAMPLES ON CACHE BOOL "" FORCE)
add_subdirectory(modules/WorldKit)
```

```sh
cmake -S . -B build
cmake --build build --target WorldKit-example-gym
```

The executable lands in the build tree under `modules/WorldKit/`. It reads its art and maps from
`examples/gym/assets/` in the module's directory, the path the build hands it as `WORLDKIT_GYM_ASSETS`.

## 2. Run it

The window shows a ring of red ropes with gray posts at its corners, the count along the top, the boxer in
red on the left, the partner in blue on the right, the heavy bag hanging in the top-left corner, and the
sandbag at the bottom.

| Do this | What you see |
|---|---|
| Hold a direction | The boxer walks, and stops at the ropes, the bag, and the partner. The sandbag passes through it. |
| Press Z | A jab: the glove is out ahead of the boxer for four ticks, and the boxer stands through the punch. |
| Press Z, then X quickly | The hook starts in the jab's last ticks, its cancel window, in place of waiting for the jab to end. |
| Press X with the partner ahead | A slow hook. When it lands, both fighters freeze for a moment; the partner is knocked well back, leans away from the punch, and flickers; POINTS goes up by 3 and HITS by 1. |
| Hook the partner again while it flickers | The glove passes through: its body is out of play for three quarters of a second. |
| Punch the bag | The bag swings on its chain and stays where it hangs; POINTS goes up by the punch's payload. Punches pass through it while it swings. |
| Stand still near the partner | It closes in at half the boxer's pace, onto the boxer's row and then along it, turns to face the boxer, and jabs. When the jab lands, the boxer is knocked back and flickers for a second, out of reach, and TAKEN goes up by 1. |
| Walk into the sandbag's path | The sandbag knocks the boxer back, and the boxer flickers. |
| Face a way and press C | A medicine ball rolls that way. It is gone when it hits the partner or the bag, which then scores 2, or when it stops against the ropes. |

Close the window to quit.

## 3. The art and the map

`examples/gym/assets/` holds three sheets, the font, ten palette images, and the ring's two maps.

| File | Size | Contents |
|---|---|---|
| `tiles.png` | 24 × 8 | three 8 × 8 cells: canvas, ropes, a corner post |
| `sprites.png` | 128 × 32 | 16 × 16 frames, eight to a row. The first row is a fighter walking: two frames facing down, two up, two left, two right. The second row is the partner's four flinches, the bag hanging still and swinging, and the sandbag's two frames. |
| `small.png` | 16 × 8 | two 8 × 8 cells: the glove and the ball |
| `font.png` | 128 × 24 | the glyphs of the count, one per 8 × 8 cell |
| `palettes/*.png` | 4 × 1 each | the colors of the canvas, the ropes, the posts, the boxer, the partner, the bag, the sandbag, the ball, and the text |
| `maps/ring/tiles.png` | 20 × 16 | the ring's tile map: one 8-bit gray pixel per cell, the posts 32, the ropes 64, the canvas 255 |
| `maps/ring/collision.png` | 20 × 16 | the ring's collision map: the posts and the ropes 0, solid; the canvas 255, open |

The boxer and the partner share the fighter's frames through two palettes, and each glove is drawn through
its puncher's palette. The program reads each file's bytes and hands them to the engine:

```cpp
.sprites = renderer.loadAtlasFromMemory(readAsset("sprites.png"), retropp::AssetDimensions{.width = 16, .height = 16},
                                        retropp::ContentKind::Tileset, retropp::ReadOrder::LeftRightThenDown,
                                        /*count=*/16, retropp::TransparentIndices::of({0})),
```

```cpp
Maps loadMaps() {
    return Maps{.tiles = retropp::loadMapPngFromMemory(readAsset("maps/ring/tiles.png")),
                .collision = retropp::loadMapPngFromMemory(readAsset("maps/ring/collision.png"))};
}
```

The map values name what a cell is:

```cpp
enum class RingCell : std::uint16_t { Post = 32, Ropes = 64, Canvas = 255 };
```

```cpp
enum class CollisionCell : std::uint16_t { Solid = 0, Open = 255 };
```

## 4. The fighters

Each fighter is a `CombatKit::Fighter`, a part its actor carries ([combat-kit.md](combat-kit.md#fighter)).
Every fighter's body is its 16 × 16 frame, and every punch lands on one box, an 8 × 8 box against the
frame on the side the fighter faces. `gym.h` declares both:

```cpp
inline constexpr retropp::IntRect kFrame{.x = 0, .y = 0, .width = 16, .height = 16};
```

```cpp
inline const CombatKit::Faced kPunch = CombatKit::Faced::turned({.x = 4, .y = 16, .width = 8, .height = 8}, kFrame);
```

`Faced::turned` takes the box below the frame and turns it about the frame's middle for the other three
facings: above, at the left, and at the right ([combat-kit.md](combat-kit.md#faced-faced)).

The boxer has a jab and a hook:

```cpp
CombatKit::Fighter BoxerFighter() {
    CombatKit::Strike hook = Blow({Team::Partner, Team::Bag}, 3);
    hook.hitstop = 8;
    hook.knockback = {.pixels = 24, .ticks = 12};
    hook.stun = 500ms;
    return {
        .bodies = {{.box = kFrame, .team = Team::Boxer, .invincible = 1s}},
        .moves = {
            {.name = "jab", .startup = 3, .active = 4, .recovery = 8,
             .strikes = {Blow({Team::Partner, Team::Bag}, 1)}, .holds = true, .cancel = {.from = 7, .to = 15}},
            {.name = "hook", .startup = 10, .active = 4, .recovery = 14, .strikes = {hook}, .holds = true},
        },
        .starts = {{&Input::jab, "jab"}, {&Input::hook, "hook"}},
    };
}
```

`Blow(hits, payload)` is the program's own: a strike on `kPunch` that hits `hits` and carries `payload`.

| Move | Startup, active, recovery | Its strike | Notes |
|---|---|---|---|
| jab | 3, 4, 8: 15 ticks | carries 1 | its ticks 7 to 14 are its cancel window, so a hook pressed then starts over it |
| hook | 10, 4, 14: 28 ticks | carries 3; hitstop 8 ticks, knockback 24 pixels over 12 ticks, stun 500 ms | — |

Both punches `hold`: the boxer stands from the walk after the press until the punch ends. The boxer's body
is out of play for a second after a hit, `invincible = 1s`. A `Ticks` takes a count or a time, and the
scene turns a time into ticks through the engine's active config ([combat-kit.md](combat-kit.md#ticks)).

The partner jabs back, and writes what hit it to its own `Payload`:

```cpp
CombatKit::Fighter PartnerFighter() {
    CombatKit::Strike jab = Blow({Team::Boxer}, 1);
    jab.knockback = {.pixels = 8, .ticks = 8};
    return {
        .bodies = {{.box = kFrame, .team = Team::Partner, .invincible = 750ms}},
        .moves = {{.name = "jab", .startup = 6, .active = 4, .recovery = 10, .strikes = {jab}, .holds = true}},
        .payload = Payload,
    };
}
```

Its jab starts from its script ([5. The scripts](#5-the-scripts)), so its fighter lists the move alone.

The bag is a body and a payload value alone. Its body is in play while it hangs still:

```cpp
CombatKit::Fighter BagFighter() {
    return {.bodies = {{.box = kFrame, .team = Team::Bag, .on = !Swinging}}, .payload = Payload};
}
```

The sandbag and the ball are a strike alone: each is a hazard, a strike out on every tick
([combat-kit.md](combat-kit.md#fighter)).

```cpp
CombatKit::Fighter SandbagFighter() {
    return {.strikes = {{.box = retropp::IntRect{.x = 2, .y = 4, .width = 12, .height = 12}, .hits = {Team::Boxer},
                         .knockback = {.pixels = 16, .ticks = 8}}}};
}
```

```cpp
CombatKit::Fighter BallFighter() {
    return {.strikes = {{.box = retropp::IntRect{.x = 0, .y = 0, .width = 8, .height = 8},
                         .hits = {Team::Partner, Team::Bag}, .payload = 2, .knockback = {.pixels = 8, .ticks = 4}}}};
}
```

| Team | Its bodies | Hit by |
|---|---|---|
| `Team::Boxer` | the boxer's | the partner's jab and the sandbag |
| `Team::Partner` | the partner's | the boxer's punches and the ball |
| `Team::Bag` | the bag's | the boxer's punches and the ball |

`Team` is the gym's enum, declared in `gym.h`; a body's team and a strike's `hits` take its enumerators
([combat-kit.md](combat-kit.md#team-teams)).

## 5. The scripts

Each script is a file in `examples/gym/scripts/`, and every one of them includes `gym.h`.

| Script | Whose | On | What it does |
|---|---|---|---|
| `spar` | the partner's | `Enter` | after a second, closes in on the boxer at half its pace and asks for a jab once near, then waits a second |
| `flinch(name, side, away)` | the partner's, four of them | `Hurt` from `side` | leans the partner `away` for 300 ms |
| `score` | the partner's and the bag's | `Hurt` | adds the strike's payload to `Points` |
| `swing` | the bag's | `Hurt` | sets `Swinging` for half a second |
| `sway` | the sandbag's | `Enter` | heads it right for a second and left for a second, round after round |
| `toss(name, side, ball, offset)` | the boxer's, four of them | `Toss` from `side` | spawns `ball` at `offset` from the boxer |
| `roll` | each ball's | `Enter` | removes the ball on a tick it stands where it stood the tick before |
| `spent` | each ball's | `Hit` | removes the ball |

`Hit` and `Hurt` are CombatKit's triggers, and `Enter` is ActorKit's; the ball's `Enter` starts its script
on its first tick, since it is spawned in the area the camera shows ([triggers.md](triggers.md)).

**A move started by a script.** The partner's jab starts through the gym's command, `punch`, whose handler
calls the scene's `Fighters::begin` ([8. The input, the state, and the config](#8-the-input-the-state-and-the-config)).
`spar` steers the partner's walker through its own `Heading`:

```cpp
inline const ScriptKit::Script spar{
    .name = "spar",
    .on = Enter,
    .body = {
        wait(1s),
        loop({
            when(max(ActorKit::PlayerY - ActorKit::Y, ActorKit::Y - ActorKit::PlayerY) > kLevel,
                 halfStep(ActorKit::PlayerY > ActorKit::Y, retropp::Dir::Down, retropp::Dir::Up))
                .orWhen(max(ActorKit::PlayerX - ActorKit::X, ActorKit::X - ActorKit::PlayerX) > kReach,
                        halfStep(ActorKit::PlayerX > ActorKit::X, retropp::Dir::Right, retropp::Dir::Left))
                .otherwise({
                    // Face the boxer: a tick's heading turns the walker, though the boxer stops the step.
                    when(ActorKit::PlayerX > ActorKit::X, {set(Heading, retropp::Dir::Right)})
                        .otherwise({set(Heading, retropp::Dir::Left)}),
                    wait(1),
                    set(Heading, retropp::Dir::None),
                    punch("jab"),
                    wait(1s),
                }),
        }),
    },
};
```

`PlayerX` and `PlayerY` are the followed actor's position, the boxer's ([scripts.md](scripts.md#the-six-values)).
`max(a, b)` is ScriptKit's, so `max(a − b, b − a)` is the distance along one axis. `halfStep(forward, ahead,
back)` heads the walker one tick and stands it the next. `kLevel` is 4 and `kReach` 16, in pixels.

| The partner is | It |
|---|---|
| more than 4 pixels above or below the boxer's row | steps toward the row |
| on the row, more than 16 pixels across | steps toward the boxer |
| on the row and within 16 pixels | faces the boxer, asks for its jab, and waits a second |

While a stun or a knockback holds the partner, its walker is pushed or stands whatever its `Heading` says,
and a jab it asks for then is refused by `begin`.

**A hit by its side.** Each flinch is one call of a script function, so the four differ by their name,
their side, and their lean:

```cpp
inline ScriptKit::Script flinch(std::string_view name, ActorKit::Side side, retropp::Dir away) {
    return {
        .name = name,
        .on = Hurt,
        .from = side,
        .body = {set(Flinch, away), wait(300ms), set(Flinch, retropp::Dir::None)},
    };
}

inline const ScriptKit::Script flinchFromLeft = flinch("flinch from left", ActorKit::Left, retropp::Dir::Right);
inline const ScriptKit::Script flinchFromRight = flinch("flinch from right", ActorKit::Right, retropp::Dir::Left);
inline const ScriptKit::Script flinchFromAbove = flinch("flinch from above", ActorKit::Above, retropp::Dir::Down);
inline const ScriptKit::Script flinchFromBelow = flinch("flinch from below", ActorKit::Below, retropp::Dir::Up);
```

CombatKit raises `Hurt` with the side the striker lies on, so a hook from the left starts
`flinchFromLeft` alone ([combat-kit.md](combat-kit.md#hit-hurt-on)).

**The payload.** CombatKit writes a strike's payload to the struck fighter's `payload` value before it
raises `Hurt`, so `score` reads it on the tick it starts:

```cpp
inline const ScriptKit::Script score{
    .name = "score",
    .on = Hurt,
    .body = {set(Points, Points + Payload)},
};
```

`Points` is the gym's value, bound to its state; `Payload` is the partner's and the bag's own.

**A body turned off by a value.** The bag's `swing` sets `Swinging` for half a second, and the bag's body
is in play while `!Swinging` holds:

```cpp
inline const ScriptKit::Script swing{
    .name = "swing",
    .on = Hurt,
    .body = {set(Swinging, true), wait(500ms), set(Swinging, false)},
};
```

**A projectile.** The boxer's tosses are four calls of one function, one for each side, each spawning a
ball value that rolls that way ([6. The actors](#6-the-actors)):

```cpp
inline ScriptKit::Script toss(std::string_view name, ActorKit::Side side, const ActorKit::Actor& ball,
                              retropp::Vec2i offset) {
    return {.name = name, .on = Toss, .from = side, .body = {ActorKit::spawn(ball, offset)}};
}
```

`Toss` is the gym's own trigger. The program raises it on the boxer with the side the boxer faces
([9. The tick](#9-the-tick)), so the toss whose `from` is that side starts. A ball removes itself through
two scripts:

```cpp
inline const ScriptKit::Script roll{
    .name = "roll",
    .on = Enter,
    .body = {
        loop({
            set(WasX, ActorKit::X),
            set(WasY, ActorKit::Y),
            wait(1),
            when(ActorKit::X == WasX && ActorKit::Y == WasY, {ActorKit::remove()}),
        }),
    },
};

inline const ScriptKit::Script spent{
    .name = "spent",
    .on = Hit,
    .body = {ActorKit::remove()},
};
```

`roll` notes where the ball is, and a tick later removes it if it stands there still: a ball against the
ropes or something solid. `spent` removes it on the tick after its strike lands.

## 6. The actors

Each actor is a value made by a function from the loaded art, and carries its fighter in `parts`
([actors.md](actors.md#anypart-parts)).

The boxer is an `InputWalker` the pad steers, with its four tosses:

```cpp
ActorKit::Actor Boxer(const Art& art) {
    return {.slot = "actors",
            .solid = true,
            .scripts = {toss("toss left", ActorKit::Left, Ball(art, retropp::Dir::Left), {.x = -8, .y = 6}),
                        toss("toss right", ActorKit::Right, Ball(art, retropp::Dir::Right), {.x = 16, .y = 6}),
                        toss("toss up", ActorKit::Above, Ball(art, retropp::Dir::Up), {.x = 4, .y = -8}),
                        toss("toss down", ActorKit::Below, Ball(art, retropp::Dir::Down), {.x = 4, .y = 16})},
            .mover = ActorKit::movedBy<TopDownMovement::InputWalker>(FighterWalk(art, art.boxer), &Input::move),
            .parts = {BoxerFighter()}};
}
```

`FighterWalk(art, palette)` builds the `WalkerConfig` both fighters walk by: a pixel a tick, the fighter's
frames through `palette`, and `kFeet`, a 10 × 6 collision box at the fighter's feet.

The partner shows its walker's frames, and a flinch frame while `Flinch` holds a direction:

```cpp
ActorKit::Actor Partner(const Art& art) {
    const auto flinching = [&](retropp::Dir lean, Sprite slot) {
        return ActorKit::LookRule{Flinch == lean, ActorKit::lookOf(art.sprites, slot, art.partner)};
    };
    return {.slot = "actors",
            .solid = true,
            .ownValues = {{Heading, retropp::Dir::None}, {Payload, 0}, {Flinch, retropp::Dir::None}},
            .look = {flinching(retropp::Dir::Up, kFlinchUp), flinching(retropp::Dir::Down, kFlinchDown),
                     flinching(retropp::Dir::Left, kFlinchLeft), flinching(retropp::Dir::Right, kFlinchRight)},
            .scripts = {&spar, &score, &flinchFromLeft, &flinchFromRight, &flinchFromAbove, &flinchFromBelow},
            .mover = ActorKit::movedBy<TopDownMovement::Walker>(FighterWalk(art, art.partner), Heading),
            .parts = {PartnerFighter()}};
}
```

A look whose rules all fail shows the mover's frame, so the partner walks with its walker's frames between
flinches ([drawing.md](drawing.md#lookrule-looks)).

**The bag hangs on a mover of its own.** A knockback is a push, and an actor whose mover is empty is pushed
outright ([actors.md](actors.md#push)). The bag's mover, `Chain`, has a `walk` and a `push` that leave it
where it is, so the hook's knockback swings the bag in place:

```cpp
class Chain {
public:
    explicit Chain(retropp::Vec2i& at) : at_(&at) {}
    void bind(retropp::Vec2i& at) { at_ = &at; }

    template <class Heading, class Solids>
    void walk(const ChainConfig&, Heading, const Solids&) {}

    template <class Solids>
    void push(const ChainConfig&, retropp::Vec2i, const Solids&) {}

    [[nodiscard]] retropp::Dir facing() const { return retropp::Dir::Down; }
    [[nodiscard]] ChainShape collision(const ChainConfig& config) const {
        return {{.x = at_->x + config.box.x, .y = at_->y + config.box.y, .width = config.box.width,
                 .height = config.box.height}};
    }
    [[nodiscard]] const retropp::AnimationFrame& frame(const ChainConfig& config) const { return config.frame; }

private:
    retropp::Vec2i* at_;
};
```

```cpp
ActorKit::Actor Bag(const Art& art) {
    return {.slot = "actors",
            .solid = true,
            .ownValues = {{Heading, retropp::Dir::None}, {Swinging, false}, {Payload, 0}},
            .look = {{Swinging, ActorKit::lookOf(art.sprites, kBagSwinging, art.bag)},
                     {ActorKit::lookOf(art.sprites, kBagStill, art.bag)}},
            .scripts = {&score, &swing},
            .mover = ActorKit::movedBy<Chain>(ChainConfig{.box = {.x = 4, .y = 10, .width = 8, .height = 4}}, Heading),
            .parts = {BagFighter()}};
}
```

`ChainConfig` holds the bag's solid box, from its top-left, and an empty frame; the bag shows its look.
[movers.md](movers.md#a-mover-of-your-own) lists what a mover of your own has.

**The sandbag walks through the boxer.** Its `solidToPlayer` is false, so its walk goes through the
followed actor, and it is passable, so the boxer walks through it:

```cpp
ActorKit::Actor Sandbag(const Art& art) {
    const retropp::Animation rolling = Steps(art.sprites, kSandbag, art.sandbag);
    return {.slot = "actors",
            .solidToPlayer = false,
            .ownValues = {{Heading, retropp::Dir::None}},
            .scripts = {&sway},
            .mover = ActorKit::movedBy<TopDownMovement::Walker>(
                TopDownMovement::WalkerConfig{.speed = 1,
                                              .collision = retropp::IntRect{.x = 2, .y = 10, .width = 12, .height = 6},
                                              .walk = {.up = rolling, .down = rolling, .left = rolling, .right = rolling}},
                Heading),
            .parts = {SandbagFighter()}};
}
```

Its strike meets the boxer's body as the two overlap.

**A ball is one of four values**, one per way it rolls, each rolling two pixels a tick by its own
`Heading`:

```cpp
ActorKit::Actor Ball(const Art& art, retropp::Dir way) {
    const retropp::Animation ball = Still(art.small, kBall, art.ball);
    return {.slot = "actors",
            .ownValues = {{Heading, way}, {WasX, 0}, {WasY, 0}},
            .scripts = {&roll, &spent},
            .mover = ActorKit::movedBy<TopDownMovement::Walker>(
                TopDownMovement::WalkerConfig{.speed = 2,
                                              .collision = retropp::IntRect{.x = 2, .y = 2, .width = 4, .height = 4},
                                              .walk = {.up = ball, .down = ball, .left = ball, .right = ball}},
                Heading),
            .parts = {BallFighter()}};
}
```

Its collision box is the middle 4 × 4 of its 8 × 8 art, and its strike the whole 8 × 8, so a ball rolling
at the partner's feet meets the partner's body before the partner's feet stop it.

## 7. The world

One layout of one area, the ring, drawn from its tile map and solid where its collision map says, with
every actor written on it:

```cpp
WorldKit::World GymWorld(const Maps& maps, const Art& art) {
    return WorldKit::World{
        .layouts = {WorldKit::Layout{
            .name = "gym",
            .areas = {WorldKit::Area{
                .name = "ring",
                .layers = {{.name = "ground", .tiles = &maps.tiles, .art = Ground(art), .z = kGroundZ}},
                .actorSlots = {{.name = "actors", .z = kActorsZ}},
                .collision = &maps.collision,
                .actors = {{.name = "boxer", .actor = Boxer(art), .at = kBoxerStart},
                           {.name = "partner", .actor = Partner(art), .at = {.x = 112, .y = 56}},
                           {.name = "bag", .actor = Bag(art), .at = {.x = 16, .y = 12}},
                           {.name = "sandbag", .actor = Sandbag(art), .at = {.x = 48, .y = 100}}},
            }},
            .cellSize = kCell,
            .open = CollisionCell::Open,
            .view = kView,
        }},
    };
}
```

`Ground(art)` draws each tile map value through its tile and palette. The ring is one screen, 160 × 128
pixels under the 16-pixel strip of the count, so the camera holds still. Each actor is named, so the
program finds the boxer and the partner in the scene.

## 8. The input, the state, and the config

The input holds the walk and the three buttons, each true on the tick it is pressed:

```cpp
struct Input {
    TopDownMovement::DirectionalInput move;
    bool jab = false;
    bool hook = false;
    bool toss = false;
};
```

The state is the scene, the two ids the program draws by, and the three counts:

```cpp
struct State {
    WorldKit::Scene scene;
    ActorKit::Id boxer = ActorKit::kNoId;     // the boxer's and the partner's ids in the scene
    ActorKit::Id partner = ActorKit::kNoId;
    int points = 0;   // Points: what the targets' score scripts add up
    int hits = 0;     // the boxer's strikes that met a body
    int taken = 0;    // strikes that met the boxer's body
};
```

The config binds `Points` and handles `punch` by starting the asker's move:

```cpp
const ScriptKit::Bindings<State> bindings{{Points, &State::points}};
const ActorKit::Handlers<State> handlers{
    {gym::Punch, [](State& state, ActorKit::Id asker, const ScriptKit::Arguments& arguments) {
         (void)state.scene.fighters().begin(asker, arguments.text(0));
     }},
};
const ActorKit::Config config{.bindings = &bindings, .handlers = &handlers};
```

`begin` returns false for a fighter in a move outside its cancel window, stunned, or stopped, and the
handler lets that refusal stand ([combat-kit.md](combat-kit.md#begin)).

```cpp
State state{.scene = WorldKit::Scene{world, WorldKit::Camera{kRing.layout, kRing.area}, config}};
state.boxer = state.scene.actor("boxer").id();
state.partner = state.scene.actor("partner").id();
state.scene.follow(state.boxer);
```

## 9. The tick

```cpp
loop.simTick([&](const retropp::InputState& in) {
    const Input input = readInput(in);
    if (input.toss) {
        state.scene.actors().raise(state.boxer, Toss, SideFacing(state.scene.actors().facing(state.boxer)));
    }
    (void)state.scene.tick(input, state);
    CountHits(state);
});
```

| Line | What it does |
|---|---|
| `raise(state.boxer, Toss, SideFacing(…))` | sets `Toss` off on the boxer with the side it faces, so the matching toss spawns a ball in this tick's triggers step ([actors.md](actors.md#raise)) |
| `state.scene.tick(input, state)` | ActorKit's tick, then CombatKit's: the punches start from `input`, every contact is found, and the actors in hitstop are frozen from the next tick ([scene.md](scene.md#what-the-scene-does-in-a-tick)) |
| `CountHits(state)` | reads the tick's contacts |

`SideFacing` maps a `retropp::Dir` to ActorKit's side, `Dir::Left` to `ActorKit::Left` and so on. The
count reads the contacts the scene's fighters report:

```cpp
void CountHits(State& state) {
    for (const CombatKit::Contact& contact : state.scene.fighters().contacts()) {
        if (contact.striker == state.boxer) {
            ++state.hits;
        }
        if (contact.struck == state.boxer) {
            ++state.taken;
        }
    }
}
```

A contact is reported once a meeting, on the tick the boxes first overlap, so a hook counts once however
long its strike stays on the partner ([combat-kit.md](combat-kit.md#contacts)).

When things land, counted from the tick of the press, for the boxer's hook on the partner standing in
reach:

| Tick | What happens |
|---|---|
| 0 | the hook starts, in its startup |
| 10 | its first active tick: the strike meets the partner's body; one contact; the partner's `Payload` is 3, and `Hurt` is raised on it |
| 11 to 18 | both fighters are frozen by the scene for the 8 ticks of hitstop; the raised `Hurt` waits with the partner |
| 19 | both wake; the partner's `score` and its flinch start, and it is pushed its first step back |
| 19 to 30 | the partner is pushed 24 pixels back, 2 a tick |
| 19 to 48 | its stun runs, 30 ticks: its moves wait, and it stands once the push ends |

## 10. Drawing it

The frame is the scene's layers, with the gloves and the flicker added through `dress`, and the count above
the whole world:

```cpp
const auto dress = [&](WorldKit::Place, std::string_view, LayerKit::Sprites sprites) {
    return Dressed(state, art, std::move(sprites));
};

retropp::FrameDrawState frame;
loop.renderLoop([&] {
    frame.layers = state.scene.layers(state, dress);
    frame.layers.push_back(LayerKit::SpriteLayer("hud:count", hudZ, {Count(state, art)}));
    frame.regions = state.scene.fade();
    renderer.renderFrame(frame);
});
```

`hudZ` is `WorldKit::TopZ(world) + 1`, over every layer of the world ([drawing.md](drawing.md#topz)).
`Dressed` is the program's component over the actors' sprites:

| For the boxer and the partner | `Dressed` |
|---|---|
| its body is in the off half of its flicker: `invincible(id)` on ticks 4–7, 12–15, … | drops its sprite, found by the actor's key |
| its move is in its active ticks | adds a glove on `kPunch` for the way it faces, through its palette, one depth over its sprite, or one under facing up |

```cpp
bool FlickeredOff(const CombatKit::Fighters& fighters, ActorKit::Id id) {
    const std::optional<CombatKit::Elapsed> out = fighters.invincible(id);
    return out && (out->elapsed / 4) % 2 == 1;
}
```

`Dressed` checks `fighters.has(id)` first: a frame drawn before the first tick finds the fighters'
rows still to be made. [drawing.md](drawing.md#strikes-and-flicker) covers the pattern; `Count` is two
lines of `TextKit::Text`.

## 11. Where to go next

| To | Read |
|---|---|
| look up any combat type or call | [combat-kit.md](combat-kit.md) |
| see how the scene runs combat and freezes the stopped | [scene.md](scene.md#awake-or-frozen) |
| build a sword, a touch that hurts, spikes, or a projectile | [how-to.md](how-to.md#swing-a-sword) |
| draw a weapon or a flicker of your own | [drawing.md](drawing.md#strikes-and-flicker) |
| find why a strike lands on nothing, or twice | [troubleshooting.md](troubleshooting.md#a-strike-lands-on-nothing) |
| test a fight headless | [testing.md](testing.md#test-a-fight) |
