# Testing

How to test code that uses the module. The world, the camera, the actors, the scene, and combat are
deterministic:
the next state depends on the current state, the world, the config, the input, and your game state alone.
A test builds a small world in code, ticks in a loop, and asserts the result. Everything but a mover's
frame runs headless.

The snippets use `assert`; use your test framework's assertions in their place.

## Contents

- [What each part needs](#what-each-part-needs)
- [A test world](#a-test-world)
- [Test the camera tick by tick](#test-the-camera-tick-by-tick)
- [Test the depths with two areas on screen](#test-the-depths-with-two-areas-on-screen)
- [A test state and config for actors](#a-test-state-and-config-for-actors)
- [Test a script](#test-a-script)
- [Test walking and solidity](#test-walking-and-solidity)
- [Test Interact](#test-interact)
- [Test a command](#test-a-command)
- [Test what an actor shows](#test-what-an-actor-shows)
- [Test a saved state](#test-a-saved-state)
- [Test a scene](#test-a-scene)
- [Test a fight](#test-a-fight)
- [Test contact on a stage of your own](#test-contact-on-a-stage-of-your-own)
- [Test a mover's frame](#test-a-movers-frame)

## What each part needs

| Code under test | Needs |
|---|---|
| `World`, `validate`, `placeOf`, `ActorZ`, `LayerZ` | the engine library alone, and a world built in code |
| `Camera`, `AreaSolids`, `shown`, `fade` | the same: a camera runs headless |
| `WorldLayers`, `Actors`, `Fade`, `TopZ` | the same: the layers are plain values, and a test reads their keys, depths, and scrolls |
| `ActorKit::Actors`, `tick`, triggers, scripts, values, commands, movers, sprite keys | the same, with an engine config whose `timing` you set |
| `Sprites`, for actors shown by a look | the same: a `Look` can be filled in by hand |
| `lookOf` | a `retropp::AtlasManifest`; one filled in by hand works |
| `Scene` | the same as the actors, with the engine's active config set |
| `CombatKit::Fighters`, `CombatKit::tick` | the same as the actors |
| `Faced`, `Timeline`, `Latches` | the engine library alone |
| `Sprites`, for an actor shown by its mover's frame | a `retropp::Renderer` on a GPU device, with the mover's sheet loaded |

Give a test's walkers an unconditional look and every actor test runs headless: a look that holds is
shown in place of the mover's frame.

## A test world

One world serves every section below: a room one screen big, with a door east into a hall, its north wall
joined seamlessly to a garden, and stairs down to a cellar.

```cpp
enum class Cell : std::uint16_t { Wall = 0, Open = 1 };
enum Area : std::uint8_t { Room, Hall, Garden, Cellar };

// A map ringed by wall, open inside and wherever `doorway(x, y)` holds.
retropp::IndexGrid map(int width, int height, const std::function<bool(int, int)>& doorway) {
    retropp::IndexGrid grid{.width = width, .height = height};
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            const bool wall = x == 0 || y == 0 || x == width - 1 || y == height - 1;
            grid.values.push_back(static_cast<std::uint16_t>(wall && !doorway(x, y) ? Cell::Wall : Cell::Open));
        }
    }
    return grid;
}

struct Maps {
    // 20 × 16 cells: the east door at rows 6–9, the north wall open from cell 1 to 18.
    retropp::IndexGrid room = map(20, 16, [](int x, int y) { return (x == 19 && y >= 6 && y <= 9) || (y == 0 && x >= 1 && x <= 18); });
    retropp::IndexGrid hall = map(20, 16, [](int x, int y) { return x == 0 && y >= 6 && y <= 9; });
    retropp::IndexGrid garden = map(20, 12, [](int x, int y) { return y == 11 && x >= 1 && x <= 18; });
    retropp::IndexGrid cellar = map(12, 10, [](int, int) { return false; });
};

// The ground's art: a sheet named by number, which a headless test reads and draws nowhere.
const retropp::TileCatalog ground{.entries = {
    {.id = static_cast<std::uint16_t>(Cell::Wall), .sheet = retropp::AtlasId{1}, .slot = 0},
    {.id = static_cast<std::uint16_t>(Cell::Open), .sheet = retropp::AtlasId{1}, .slot = 1},
}};

WorldKit::Area area(std::string name, const retropp::IndexGrid& grid, std::vector<WorldKit::Opening> openings) {
    return WorldKit::Area{.name = std::move(name),
                          .layers = {{.name = "ground", .tiles = &grid, .art = ground}},
                          .actorSlots = {{.name = "actors", .z = 5}},
                          .collision = &grid,
                          .openings = std::move(openings)};
}

WorldKit::World worldOver(const Maps& maps) {
    using WorldKit::Side;
    using WorldKit::Transition;
    return WorldKit::World{.layouts = {WorldKit::Layout{
        .name = "test",
        .areas = {
            area("room", maps.room,
                 {{.name = "east door", .side = Side::East, .span = {6, 9}, .transition = Transition::Scroll,
                   .leadsTo = {.area = Hall, .opening = "west door"}},
                  {.name = "north wall", .side = Side::North, .span = {1, 18}, .transition = Transition::Seamless,
                   .leadsTo = {.area = Garden, .opening = "south wall"}},
                  {.name = "stairs", .at = {.x = 12, .y = 4, .width = 2, .height = 1}, .transition = Transition::Fade,
                   .leadsTo = {.area = Cellar, .opening = "stairs"}}}),
            area("hall", maps.hall,
                 {{.name = "west door", .side = Side::West, .span = {6, 9}, .transition = Transition::Scroll,
                   .leadsTo = {.area = Room, .opening = "east door"}}}),
            area("garden", maps.garden,
                 {{.name = "south wall", .side = Side::South, .span = {1, 18}, .transition = Transition::Seamless,
                   .leadsTo = {.area = Room, .opening = "north wall"}}}),
            area("cellar", maps.cellar,
                 {{.name = "stairs", .at = {.x = 5, .y = 4, .width = 2, .height = 1}, .transition = Transition::Fade,
                   .leadsTo = {.area = Room, .opening = "stairs"}}}),
        },
        .cellSize = 8,
        .open = Cell::Open,
        .view = {.size = {.width = 160, .height = 128}},
    }}};
}
```

Each test builds it the same way:

```cpp
const Maps maps;
const WorldKit::World world = worldOver(maps);
WorldKit::validate(world);
```

- **The maps outlive the world,** and the world everything that reads it.
- **The art names a sheet by number alone.** A headless test reads the layers' keys, depths, and scrolls
  alone, so any sheet number works; give every map value an entry, since `WorldLayers` throws
  `std::out_of_range` for a value missing from its layer's art.
- **Call `validate` in every test,** so a broken test world fails loudly at its first line.

## Test the camera tick by tick

A box the camera follows, moved by hand as a game's own movement would move it:

```cpp
// The box the camera follows: 10 × 8 from its top-left.
struct Box {
    retropp::Vec2i at;
    retropp::IntRect rect() const { return {.x = at.x, .y = at.y, .width = 10, .height = 8}; }
};

// One tick: `walk` pixels on each axis, then the camera's follow, its move applied to the box.
WorldKit::Step tick(WorldKit::Camera& camera, const WorldKit::World& world, Box& box, retropp::Vec2i walk = {}) {
    if (!camera.transitioning()) {
        box.at.x += walk.x;
        box.at.y += walk.y;
    }
    const WorldKit::Step step = camera.follow(world, box.rect());
    box.at.x += step.move.x;
    box.at.y += step.move.y;
    return step;
}
```

**A scroll.** The box walks east until its center crosses the door's wall, then the camera carries it
for the layout's 32 `scrollTicks`:

```cpp
WorldKit::Camera camera{0, Room};
Box box{.at = {150, 60}};
camera.place(world, box.rect());

while (!camera.transitioning()) {
    tick(camera, world, box, {.x = 1, .y = 0});
}
assert(box.at.x == 155);   // its center at 160: the scroll starts

int ticks = 0;
std::optional<WorldKit::Place> entered;
while (!entered) {
    entered = tick(camera, world, box).entered;
    ++ticks;
}
assert(ticks == 32);
assert(*entered == (WorldKit::Place{.layout = 0, .area = Hall}));
assert(box.at.x == 11);    // carried 16 pixels, and now in the hall's pixels: 155 + 16 − 160
assert(!camera.transitioning());
```

**A fade.** The box walks up onto the stairs, and the camera switches it onto the cellar's stairs on the
fade's 16th tick:

```cpp
WorldKit::Camera camera{0, Room};
Box box{.at = {99, 44}};
camera.place(world, box.rect());

while (!camera.transitioning()) {
    tick(camera, world, box, {.x = 0, .y = -1});
}
int ticks = 0;
std::optional<WorldKit::Place> entered;
while (!entered) {
    entered = tick(camera, world, box).entered;
    ++ticks;
}
assert(ticks == 16);                                  // the layout's fadeTicks
assert(entered->area == Cellar);
assert((box.at == retropp::Vec2i{43, 32}));           // centered on the cellar's stairs, cells 5–6 of row 4
assert(camera.fade(world) == 1.0f);                   // dark at the switch, lightening from the next tick
```

**A seam.** The box walks up across the north wall, and on the crossing tick the camera makes the garden
current and moves by the same change, so the picture holds still:

```cpp
WorldKit::Camera camera{0, Room};
Box box{.at = {70, 10}};
camera.place(world, box.rect());

// Where the box is on the screen: its position less the camera's.
const auto onScreen = [&] { return retropp::Vec2i{box.at.x - camera.position().x, box.at.y - camera.position().y}; };

std::optional<WorldKit::Place> entered;
retropp::Vec2i was{};
WorldKit::Step step;
while (!entered) {
    was = onScreen();
    step = tick(camera, world, box, {.x = 0, .y = -1});
    entered = step.entered;
}
assert(entered->area == Garden);
assert((step.move == retropp::Vec2i{0, 96}));    // into the garden's pixels
assert((box.at == retropp::Vec2i{70, 91}));      // from y = −5 in the room's pixels, 96 down
assert((onScreen() == was));                     // the camera made the same change: the box holds its place
assert(!camera.transitioning());                 // a seam is instant
```

- **Count ticks, and assert the counts.** A scroll is the leaving layout's `scrollTicks`; a fade switches
  at the leaving layout's `fadeTicks` and lightens over the entered layout's.
- **Hand `follow` the box where it is now, every tick,** carried by the moves so far: the scroll's last tick
  and the fade's switch read it.
- **[camera.md](camera.md#a-scroll-in-numbers) has the numbers** of each transition to assert against.

## Test the depths with two areas on screen

With the garden in view across the seam, the areas on screen are spread: a layer declared at `d` is drawn
at `2d` in the room and `2d + 1` in the garden.

```cpp
WorldKit::Camera camera{0, Room};
camera.place(world, {.x = 70, .y = 10, .width = 10, .height = 8});   // near the north wall

const std::vector<WorldKit::Shown> shown = camera.shown(world);
assert(shown.size() == 2);                                            // the room, then the garden above it
assert(shown[1].area == Garden);
assert(WorldKit::ActorZ(world, shown[0], "actors") == 5 * 2 + 0);
assert(WorldKit::ActorZ(world, shown[1], "actors") == 5 * 2 + 1);
assert(WorldKit::ActorZ(world, WorldKit::Place{.layout = 0, .area = Room}, "actors") == 5);   // the declared depth

const LayerKit::Layers layers = WorldKit::WorldLayers(camera, world);
assert(layers.size() == 2);                                           // one ground for each area on screen
assert(layers[1].z == 1);
```

- **A braced place picks the declared depth;** a `Shown` from `camera.shown` picks the drawn one
  ([camera.md](camera.md#actorz-layerz-by-shown)).
- **Assert keys and depths, then scrolls:** `layers[n].key`, `layers[n].z`, and `layers[n].scroll` are plain
  values.

## A test state and config for actors

```cpp
enum class Action : std::uint8_t { Interact };

struct Input {
    TopDownMovement::DirectionalInput move;
    bool interact = false;
};

struct State {
    ActorKit::Actors actors;
    WorldKit::Camera camera{0, Room};
    bool gateOpen = false;
    int coins = 0;
};

const ScriptKit::Value<bool> GateOpen;
const ScriptKit::Command Collect{"collect"};
```

```cpp
retropp::EngineConfig engineConfig;
engineConfig.timing = retropp::TimingProfile{.tickPeriodNs = retropp::TickPeriodNs::Hz60};

const ScriptKit::Bindings<State> bindings{{GateOpen, &State::gateOpen}};
const ActorKit::Handlers<State> handlers{
    {Collect, [](State& state, ActorKit::Id, const ScriptKit::Arguments&) { ++state.coins; }},
};
const ActorKit::Config config{.world = &world, .interactAction = Action::Interact,
                              .bindings = &bindings, .handlers = &handlers};

State state{.actors = ActorKit::Actors{engineConfig}};
```

`GateOpen` and `Collect` stand for the values and commands of the code under test.

- **Set `timing` explicitly.** A script's `wait(1s)` is 60 ticks at this rate, whatever ran before the
  test.
- **Write the input by hand.** `Input{.move = {.held = {.right = true}}}` is a tick of holding right, and
  `Input{.interact = true}` a tick of pressing Interact.
- **A test walker** has a `TopDownMovement::WalkerConfig` with a collision shape and its own `.timing`
  (TopDownMovement's `docs/testing.md`, "A test config").

The tests below use these actors:

```cpp
const ActorKit::Look shutLook{.size = {.width = 8, .height = 16}, .atlas = retropp::AtlasId{1}, .tile = 0};
const ActorKit::Look openLook{.size = {.width = 8, .height = 16}, .atlas = retropp::AtlasId{1}, .tile = 2};
const ActorKit::Look heroLook{.size = {.width = 8, .height = 8}, .atlas = retropp::AtlasId{1}, .tile = 4};

const TopDownMovement::WalkerConfig heroWalk{
    .collision = retropp::IntRect{.x = 0, .y = 0, .width = 8, .height = 8},
    .timing = engineConfig.timing,
};

const ScriptKit::Script open{.name = "open", .on = ActorKit::Interact, .body = {set(GateOpen, true)}};
const ScriptKit::Script pickUp{.name = "pick up", .on = ActorKit::Touch, .body = {Collect(), ActorKit::remove()}};

const ActorKit::Actor gate{.slot = "actors", .box = {.x = 0, .y = 0, .width = 8, .height = 16},
                           .solid = !GateOpen,
                           .look = {{GateOpen, openLook}, {shutLook}},
                           .scripts = {&open}};
const ActorKit::Actor coin{.slot = "actors", .box = {.x = 0, .y = 0, .width = 8, .height = 8},
                           .scripts = {&pickUp}};
const ActorKit::Actor hero{.slot = "actors", .solid = true,
                           .look = heroLook,
                           .mover = ActorKit::movedBy<TopDownMovement::InputWalker>(heroWalk, &Input::move),
                           .actions = {{Action::Interact, &Input::interact}},
                           .setsOff = {ActorKit::On::Touch}};

const WorldKit::Place here{.layout = 0, .area = Room};
```

The tests from here to the saved state run in order, on one `state`.

## Test a script

Spawn the actor, make its trigger happen, and tick twice: once for the script to start and ask, once for
the request to be written.

```cpp
const ActorKit::Id coinId = state.actors.spawn(coin, here, {40, 40});
const ActorKit::Id heroId = state.actors.spawn(hero, here, {100, 40});

ActorKit::tick(state.actors, config, state.camera, Input{}, state);
assert(state.actors.has(coinId));

state.actors.moveTo(heroId, here, {42, 42});                          // onto the coin
ActorKit::tick(state.actors, config, state.camera, Input{}, state);   // the touch starts the script
assert(state.actors.processor(coinId).idle());                        // it ran and ended on that tick
assert(state.coins == 0);

ActorKit::tick(state.actors, config, state.camera, Input{}, state);   // the requests are written
assert(state.coins == 1);
assert(!state.actors.has(coinId));
```

- **Use `moveTo` to set a scene.** It places an actor exactly.
- **`Actors::processor(id)` reports where a script is:** `running(script)`, `waiting(script)`, `idle()`.
- **A script that sets a value and then reads one takes a third tick**
  ([scripts.md](scripts.md#when-a-request-is-written)).

## Test walking and solidity

```cpp
const ActorKit::Id gateId = state.actors.spawn(gate, here, {60, 40});
state.actors.moveTo(heroId, here, {40, 44});

for (int tick = 0; tick < 30; ++tick) {
    ActorKit::tick(state.actors, config, state.camera, Input{.move = {.held = {.right = true}}}, state);
}
assert((state.actors.position(heroId) == retropp::Vec2i{52, 44}));   // its 8-pixel box stops at the gate's x = 60
assert(state.actors.facing(heroId) == retropp::Dir::Right);
```

Assert on `position`, `box`, and `facing`. For a wall, walk into the edge of the room: its first open pixel
is 8.

## Test Interact

Face the actor, press, and allow the two ticks:

```cpp
ActorKit::tick(state.actors, config, state.camera, Input{.interact = true}, state);   // the press
assert(!state.gateOpen);
ActorKit::tick(state.actors, config, state.camera, Input{.move = {.held = {.right = true}}}, state);
assert(state.gateOpen);                                                               // written
assert((state.actors.position(heroId) == retropp::Vec2i{53, 44}));                    // and the gate lets it through
(void)gateId;
```

The hero already faces right, from walking into the gate: a walker turns to face what it walks into, so a
tick of walking into something solid sets the facing and leaves the position as it is.

## Test a command

A handler changes your state, so assert on the state. To test that a command is carried out once for
every actor that asks:

```cpp
State many{.actors = ActorKit::Actors{engineConfig}};
for (int n = 0; n < 3; ++n) {
    many.actors.spawn(coin, here, {40 + n * 8, 40});
}
many.actors.spawn(ActorKit::Actor{.box = {.x = 0, .y = 0, .width = 24, .height = 8},
                                  .setsOff = {ActorKit::On::Touch}},
                  here, {40, 40});   // one wide actor touching all three coins

for (int tick = 0; tick < 3; ++tick) {
    ActorKit::tick(many.actors, config, many.camera, Input{}, many);
}
assert(many.coins == 3);
assert(many.actors.size() == 1);
```

## Test what an actor shows

`Sprites` returns plain `retropp::Sprite` values. For an actor shown by a look, it runs headless:

```cpp
state.gateOpen = false;
LayerKit::Sprites sprites = ActorKit::Sprites(state.actors, config, here, "actors", state);
assert(sprites.size() == 2);   // the hero and the gate, in spawn order

const retropp::Sprite& heroSprite = sprites[0];
const retropp::Sprite& gateSprite = sprites[1];
assert(heroSprite.key.value == state.actors.key(heroId));
assert(heroSprite.tile == heroLook.tile);
assert(heroSprite.z == 44 + 8);   // its y plus the bottom of its box
assert(gateSprite.tile == shutLook.tile);

state.gateOpen = true;
sprites = ActorKit::Sprites(state.actors, config, here, "actors", state);
assert(sprites[1].tile == openLook.tile);
```

- **A `Look` filled in by hand takes any `atlas` and `tile`.** The test compares the fields.
- **Find an actor's sprite by its key,** `Actors::key(id)`, when the order is unknown.
- **The hero's `heroLook` is unconditional,** so `Sprites` shows it and leaves the walker's frame unread.

## Test a saved state

An `Actors` value copies whole, so a test can run a copy forward and compare:

```cpp
State saved = state;

for (int tick = 0; tick < 5; ++tick) {
    ActorKit::tick(state.actors, config, state.camera, Input{.move = {.held = {.down = true}}}, state);
}
assert((state.actors.position(heroId) == retropp::Vec2i{53, 49}));
assert((saved.actors.position(heroId) == retropp::Vec2i{53, 44}));   // the copy stayed

for (int tick = 0; tick < 5; ++tick) {
    ActorKit::tick(saved.actors, config, saved.camera, Input{.move = {.held = {.down = true}}}, saved);
}
assert((saved.actors.position(heroId) == state.actors.position(heroId)));   // the same input, the same result
```

## Test a scene

A scene runs headless over the same world, with its actors written in it. A hero the camera follows, and
two hounds in the room walking east by their own `Heading`: one held at the door, one hidden there.

```cpp
const ScriptKit::Value<retropp::Dir> Heading;

const ActorKit::Actor hound{.slot = "actors",
                            .ownValues = {{Heading, retropp::Dir::Right}},
                            .look = heroLook,
                            .mover = ActorKit::movedBy<TopDownMovement::Walker>(heroWalk, Heading)};

struct Running {
    WorldKit::Scene scene;
};
```

```cpp
retropp::EngineConfig::active.timing = engineConfig.timing;   // a scene times its scripts by the active config

WorldKit::World keep = worldOver(maps);
keep.layouts[0].areas[Room].actors = {{.name = "held", .actor = hound, .at = {120, 52}},
                                      {.name = "hidden", .actor = hound, .at = {120, 68},
                                       .atEdge = WorldKit::AtEdge::Hide}};
keep.actors = {{.name = "hero", .actor = hero, .in = here, .at = {100, 60}}};
WorldKit::validate(keep);

Running running{.scene = WorldKit::Scene{keep, WorldKit::Camera{0, Room}}};
running.scene.follow("hero");

const Input right{.move = {.held = {.right = true}}};
std::optional<WorldKit::Place> entered;
for (int tick = 0; tick < 200 && !entered; ++tick) {
    entered = running.scene.tick(right, running).entered;
}
assert(entered && entered->area == Hall);
const ActorKit::Actors& actors = running.scene.actors();
assert((actors.position(running.scene.following()) == retropp::Vec2i{12, 60}));   // carried 16 pixels in
assert((actors.position(running.scene.actor("held").id()) == retropp::Vec2i{152, 52}));   // held at the door
assert(running.scene.actor("hidden").hidden());                                     // put away at the door
```

- **`WorldKit::Scene{keep, camera}` runs actors that use the world alone.** Pass a config with your
  bindings and handlers when the actors read your values or ask for your commands.
- **Compare a scene with the calls by hand** to pin down where an actor goes: the followed actor's moves
  match `camera.follow` and `moveTo` tick for tick.
- **A copied scene runs on by itself,** so a test can copy one, run it forward, and compare with the
  original.

## Test a fight

A fight runs headless over the same world: ActorKit's tick, then CombatKit's, and the contacts and the
rows asserted tick by tick. A swordsman with a cut of 1, 2, and 1 ticks whose strike stops both actors for
2 ticks, and a dummy below him with a body alone.

```cpp
enum class Team : std::uint8_t { Hero, Enemy };

struct Swing {
    bool attack = false;
};

struct Fight {
    ActorKit::Actors actors;
    WorldKit::Camera camera{0, Room};
    CombatKit::Fighters fighters;
};

constexpr retropp::IntRect frame{.x = 0, .y = 0, .width = 16, .height = 16};

const CombatKit::Move cut{.name = "cut", .startup = 1, .active = 2, .recovery = 1,
                          .strikes = {{.box = CombatKit::Faced::turned({.x = 0, .y = 16, .width = 16, .height = 8}, frame),
                                       .hits = {Team::Enemy}, .hitstop = 2}}};
```

```cpp
const TopDownMovement::WalkerConfig fighterWalk{.collision = frame, .timing = engineConfig.timing};
const ActorKit::Actor swordsman{
    .slot = "actors",
    .ownValues = {{Heading, retropp::Dir::None}},
    .mover = ActorKit::movedBy<TopDownMovement::Walker>(fighterWalk, Heading),
    .parts = {CombatKit::Fighter{.bodies = {{.box = frame, .team = Team::Hero}},
                                 .moves = {cut},
                                 .starts = {{&Swing::attack, "cut"}}}}};
const ActorKit::Actor dummy{.slot = "actors", .box = frame,
                            .parts = {CombatKit::Fighter{.bodies = {{.box = frame, .team = Team::Enemy}}}}};

const ActorKit::Config bare{.world = &world};
Fight fight{.actors = ActorKit::Actors{engineConfig}, .fighters = CombatKit::Fighters{engineConfig}};
const ActorKit::Id cutter = fight.actors.spawn(swordsman, here, {40, 40});
const ActorKit::Id target = fight.actors.spawn(dummy, here, {40, 58});

const auto tick = [&](Swing swing) {
    ActorKit::tick(fight.actors, bare, fight.camera, swing, fight);
    CombatKit::tick(fight.fighters, fight.actors, bare, swing, fight);
};

tick({});                                                     // both take part from here
tick({.attack = true});                                       // tick 0 of the cut, its startup
assert(fight.fighters.contacts().empty());
tick({});                                                     // tick 1: the strike is out
assert(fight.fighters.contacts().size() == 1);
assert(fight.fighters.contacts()[0].struck == target);
assert(fight.fighters.stopped(cutter) && fight.fighters.stopped(target));

fight.actors.freeze(cutter);                                  // as your game freezes the stopped
tick({});
tick({});
assert(fight.fighters.active(cutter)->tick == 1);             // its cut held while frozen
assert(!fight.fighters.stopped(cutter));                      // its stop ran out
fight.actors.wake(cutter);
tick({});
assert(fight.fighters.active(cutter)->tick == 2);
```

`world`, `here`, `engineConfig`, and `Heading` are the ones above.

- **Tick both, in order, in one helper.** A test of CombatKit alone still runs ActorKit's tick first:
  that is where the actors walk, and where pushes and raises land.
- **A fighter takes part from the tick after its spawn.** Tick once before the first press, or assert
  `fighters.has(id)` first.
- **Assert the tick a thing lands on.** Contacts are the last tick's; a knockback shows in the positions
  from the next tick; a `Hurt` script's request is written two ticks after the hit
  ([combat-kit.md](combat-kit.md#tick)).
- **A copied `Fighters`, with its `Actors`, fights on by itself,** so a test can run a copy ahead.
- **On the scene, `scene.tick` is the helper.** Write the two actors in the world, tick the scene, and read
  `scene.fighters()`; the scene freezes the stopped for you, so assert `scene.actor(cutter).frozen()`
  through the stop in place of freezing it by hand ([Test a scene](#test-a-scene)).

## Test contact on a stage of your own

The pure level runs on the engine alone: place boxes, read, and assert.

```cpp
CombatKit::Latches latches;
const std::vector<CombatKit::PlacedStrike> flame{
    {.owner = 1, .index = 0, .box = {.x = 0, .y = 0, .width = 8, .height = 8}, .hits = {Team::Hero}, .again = 4}};
const std::vector<CombatKit::PlacedBody> heroBody{
    {.owner = 2, .index = 0, .box = {.x = 4, .y = 4, .width = 8, .height = 8}, .team = Team::Hero}};

std::vector<int> hits;
for (int tick = 0; tick < 9; ++tick) {
    if (!latches.read(flame, heroBody).empty()) {
        hits.push_back(tick);
    }
}
assert((hits == std::vector<int>{0, 4, 8}));
```

## Test a mover's frame

An actor whose `look` is empty shows its mover's frame, and the frame's art is resolved through the
renderer that loaded the sheet. That test needs a GPU device and a loaded sheet; a renderer constructed
with a null window is enough:

```cpp
// `device` is an SDL_GPUDevice* from SDL_CreateGPUDevice.
retropp::Renderer renderer{device, nullptr};

// A sheet of 4 rows × 2 frames of 16 × 16, every pixel index 1.
const std::vector<std::uint8_t> pixels(32 * 64, 1);
const retropp::AtlasManifest sheet = renderer.uploadAtlas(
    pixels.data(), 32, 64, retropp::AssetDimensions{.width = 16, .height = 16},
    retropp::ContentKind::AnimationSeries, retropp::ReadOrder::LeftRightThenDown, 0,
    retropp::TransparentIndices::of({0}), 2);

const auto row = [&](std::size_t n) {
    return retropp::Animation{{
        {.sheet = sheet.atlasId, .tileIndex = n * 2, .palette = retropp::PaletteId{1}, .duration = 8 * kTick},
        {.sheet = sheet.atlasId, .tileIndex = n * 2 + 1, .palette = retropp::PaletteId{1}, .duration = 8 * kTick},
    }};
};
const TopDownMovement::WalkerConfig walk{
    .collision = retropp::IntRect{.x = 3, .y = 8, .width = 10, .height = 8},
    .walk = {.up = row(0), .down = row(1), .left = row(2), .right = row(3)},
    .timing = engineConfig.timing,
};

State drawn{.actors = ActorKit::Actors{engineConfig}};
const ActorKit::Id walker = drawn.actors.spawn(
    ActorKit::Actor{.slot = "actors", .mover = ActorKit::movedBy<TopDownMovement::InputWalker>(walk, &Input::move)},
    here, {40, 30});

const LayerKit::Sprites frames = ActorKit::Sprites(drawn.actors, config, here, "actors", drawn);
assert(frames.size() == 1);
assert(frames[0].key.value == drawn.actors.key(walker));
assert(frames[0].tile == sheet[2].tile);   // row 1 (down), frame 0: a new walker faces down and stands
assert(frames[0].z == 30 + 16);            // y plus the bottom edge of the collision box
```

`kTick` is the tick period, `engineConfig.timing.tickPeriod()`. Keep this test in a target of its own,
apart from the headless tests, since it needs a device.
