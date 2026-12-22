// CombatKit. The pure level first — Faced, Ticks, the Timeline, and the Latches — over boxes placed by
// hand; then the actor level over a world built in code, with TopDownMovement's walkers, run as a game on
// ActorKit runs it: ActorKit's tick, then CombatKit's. Headless.

#include <gtest/gtest.h>

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <span>
#include <stdexcept>
#include <string>
#include <vector>

#include "retropp/engine_config.h"
#include "retropp/geometry.h"
#include "retropp/input_actions.h"
#include "retropp/palette.h"
#include "retropp/tilemap.h"
#include "retropp/timing.h"

#include "ScriptKit/bindings.h"
#include "ScriptKit/entry.h"
#include "ScriptKit/expression.h"
#include "ScriptKit/script.h"
#include "ScriptKit/trigger.h"
#include "ScriptKit/value.h"

#include "CameraKit/camera.h"

#include "TopDownMovement/walker.h"

#include "WorldKit/area.h"
#include "WorldKit/camera.h"

#include "ActorKit/actor.h"
#include "ActorKit/actors.h"
#include "ActorKit/commands.h"
#include "ActorKit/config.h"
#include "ActorKit/mover.h"
#include "ActorKit/tick.h"

#include "CombatKit/faced.h"
#include "CombatKit/fighter.h"
#include "CombatKit/fighters.h"
#include "CombatKit/latches.h"
#include "CombatKit/move.h"
#include "CombatKit/tick.h"
#include "CombatKit/triggers.h"

namespace {

using CombatKit::Contact;
using CombatKit::Faced;
using CombatKit::Latches;
using CombatKit::Phase;
using CombatKit::PlacedBody;
using CombatKit::PlacedStrike;
using CombatKit::Playing;
using CombatKit::Ticks;
using CombatKit::Timeline;
using retropp::Dir;
using retropp::IntRect;

using namespace std::chrono_literals;

const retropp::TimingProfile kAt60{.tickPeriodNs = retropp::TickPeriodNs::Hz60};

enum class Side : std::uint8_t { Red, Blue, Green };

// ── Faced ──────────────────────────────────────────────────────────────────────────────────────────

TEST(CombatKitFaced, OneBoxServesEveryFacingAndFourKeepTheirOrder) {
    const Faced frame = IntRect{.x = 0, .y = 0, .width = 16, .height = 16};
    for (const Dir facing : {Dir::Up, Dir::Down, Dir::Left, Dir::Right, Dir::None}) {
        EXPECT_EQ(CombatKit::faced(frame, facing), (IntRect{.x = 0, .y = 0, .width = 16, .height = 16}));
    }

    const Faced four{IntRect{.x = 1, .y = 0, .width = 1, .height = 1}, IntRect{.x = 2, .y = 0, .width = 1, .height = 1},
                     IntRect{.x = 3, .y = 0, .width = 1, .height = 1}, IntRect{.x = 4, .y = 0, .width = 1, .height = 1}};
    EXPECT_EQ(CombatKit::faced(four, Dir::Down).x, 1);
    EXPECT_EQ(CombatKit::faced(four, Dir::Up).x, 2);
    EXPECT_EQ(CombatKit::faced(four, Dir::Left).x, 3);
    EXPECT_EQ(CombatKit::faced(four, Dir::Right).x, 4);
    EXPECT_EQ(CombatKit::faced(four, Dir::None).x, 1);   // None reads down
}

TEST(CombatKitFaced, TurnedTurnsTheBoxBelowAboutTheFrame) {
    const IntRect frame{.x = 0, .y = 0, .width = 16, .height = 16};
    const Faced sword = Faced::turned({.x = 0, .y = 16, .width = 16, .height = 8}, frame);
    EXPECT_EQ(sword.down, (IntRect{.x = 0, .y = 16, .width = 16, .height = 8}));
    EXPECT_EQ(sword.up, (IntRect{.x = 0, .y = -8, .width = 16, .height = 8}));
    EXPECT_EQ(sword.left, (IntRect{.x = -8, .y = 0, .width = 8, .height = 16}));
    EXPECT_EQ(sword.right, (IntRect{.x = 16, .y = 0, .width = 8, .height = 16}));

    // A box on the owner's right facing down — the screen's left — stays on its right every way.
    const Faced dagger = Faced::turned({.x = 0, .y = 16, .width = 4, .height = 8}, frame);
    EXPECT_EQ(dagger.up, (IntRect{.x = 12, .y = -8, .width = 4, .height = 8}));     // the screen's right
    EXPECT_EQ(dagger.left, (IntRect{.x = -8, .y = 0, .width = 8, .height = 4}));    // above
    EXPECT_EQ(dagger.right, (IntRect{.x = 16, .y = 12, .width = 8, .height = 4}));  // below

    // A frame of an odd side and an even one: the half pixel goes up and left.
    const Faced odd = Faced::turned({.x = 0, .y = 16, .width = 16, .height = 8}, {.x = 0, .y = 0, .width = 16, .height = 15});
    EXPECT_EQ(odd.left, (IntRect{.x = -9, .y = -1, .width = 8, .height = 16}));
}

// ── Ticks ──────────────────────────────────────────────────────────────────────────────────────────

TEST(CombatKitTicks, ACountOrATimeAt60Hz) {
    EXPECT_EQ(Ticks(12).resolve(kAt60), 12);
    EXPECT_EQ(Ticks(-3).resolve(kAt60), 0);
    EXPECT_EQ(Ticks().resolve(kAt60), 0);
    EXPECT_EQ(Ticks(800ms).resolve(kAt60), 48);
    EXPECT_EQ(Ticks(1s).resolve(kAt60), 60);
    EXPECT_EQ(Ticks(30ms).resolve(kAt60), 2);   // 1.8 ticks rounds to the nearest
    EXPECT_EQ(Ticks(20ms).resolve(kAt60), 1);   // 1.2 ticks
    const retropp::TimingProfile at50{.tickPeriodNs = static_cast<retropp::TickPeriodNs>(20'000'000)};
    EXPECT_EQ(Ticks(1s).resolve(at50), 50);
}

// ── Timeline ───────────────────────────────────────────────────────────────────────────────────────

std::vector<CombatKit::Move> twoPunches() {
    return {
        {.name = "jab", .startup = 2, .active = 3, .recovery = 4, .cancel = {.from = 5, .to = 9}},
        {.name = "hook", .startup = 5, .active = 2, .recovery = 10},
    };
}

TEST(CombatKitTimeline, AMoveRunsThroughItsThreePhasesAndEnds) {
    const std::vector<CombatKit::Move> moves = twoPunches();
    Timeline timeline(moves, kAt60);
    EXPECT_FALSE(timeline.playing().has_value());
    ASSERT_TRUE(timeline.start(0));

    std::vector<Phase> phases;
    while (timeline.playing()) {
        EXPECT_EQ(timeline.playing()->move, 0u);
        EXPECT_EQ(timeline.playing()->tick, static_cast<int>(phases.size()));
        phases.push_back(timeline.playing()->phase);
        timeline.advance();
    }
    const std::vector<Phase> expected{Phase::Startup, Phase::Startup, Phase::Active,   Phase::Active,  Phase::Active,
                                      Phase::Recovery, Phase::Recovery, Phase::Recovery, Phase::Recovery};
    EXPECT_EQ(phases, expected);
    EXPECT_EQ(timeline.length(0), 9);
    EXPECT_EQ(timeline.activeFrom(1), 5);
}

TEST(CombatKitTimeline, AnotherMoveStartsOnlyInTheCancelWindow) {
    const std::vector<CombatKit::Move> moves = twoPunches();
    Timeline timeline(moves, kAt60);
    ASSERT_TRUE(timeline.start(0));
    for (int tick = 0; tick < 5; ++tick) {
        EXPECT_FALSE(timeline.cancelable()) << tick;
        EXPECT_FALSE(timeline.start(1)) << tick;
        timeline.advance();
    }
    EXPECT_TRUE(timeline.cancelable());   // tick 5
    ASSERT_TRUE(timeline.start(1));
    EXPECT_EQ(timeline.playing(), (Playing{.move = 1, .tick = 0, .phase = Phase::Startup}));

    // The hook plays on to its end over another start, and clear ends it.
    EXPECT_FALSE(timeline.start(0));
    timeline.clear();
    EXPECT_FALSE(timeline.playing().has_value());
    EXPECT_TRUE(timeline.start(0));
}

TEST(CombatKitTimeline, RefusesACancelWindowPastTheMoveAndStartsNothingOfNoTicks) {
    const std::vector<CombatKit::Move> late{{.name = "lunge", .startup = 2, .active = 2, .recovery = 2,
                                             .cancel = {.from = 4, .to = 7}}};
    try {
        Timeline timeline(late, kAt60);
        FAIL() << "a cancel window past the move built";
    } catch (const std::out_of_range& error) {
        EXPECT_NE(std::string(error.what()).find("'lunge'"), std::string::npos) << error.what();
    }

    const std::vector<CombatKit::Move> empty{{.name = "nothing"}};
    Timeline timeline(empty, kAt60);
    EXPECT_FALSE(timeline.start(0));
    EXPECT_THROW((void)timeline.start(1), std::out_of_range);
}

// ── Latches ────────────────────────────────────────────────────────────────────────────────────────

PlacedStrike strikeAt(IntRect box, int again = 0) {
    return {.owner = 1, .index = 0, .box = box, .hits = {Side::Blue}, .payload = 3, .again = again};
}

PlacedBody bodyAt(IntRect box, std::uint32_t owner = 2) {
    return {.owner = owner, .index = 0, .box = box, .team = Side::Blue};
}

constexpr IntRect kHere{.x = 0, .y = 0, .width = 8, .height = 8};
constexpr IntRect kApart{.x = 40, .y = 0, .width = 8, .height = 8};

std::size_t count(Latches& latches, const PlacedStrike& strike, const PlacedBody& body) {
    return latches.read(std::span(&strike, 1), std::span(&body, 1)).size();
}

TEST(CombatKitLatches, AContactOnTheFirstTickAndNoneWhileTheyStayOverlapping) {
    Latches latches;
    const PlacedStrike strike = strikeAt(kHere);
    const PlacedBody body = bodyAt({.x = 4, .y = 4, .width = 8, .height = 8});
    const std::span<const Contact> first = latches.read(std::span(&strike, 1), std::span(&body, 1));
    ASSERT_EQ(first.size(), 1u);
    EXPECT_EQ(first[0], (Contact{.striker = 1, .struck = 2, .strike = 0, .body = 0, .from = Dir::Left, .payload = 3}));
    for (int tick = 0; tick < 10; ++tick) {
        EXPECT_EQ(count(latches, strike, body), 0u) << tick;
    }
}

TEST(CombatKitLatches, AgainHitsEveryNTicksWhileOverlapping) {
    Latches latches;
    const PlacedStrike strike = strikeAt(kHere, 4);
    const PlacedBody body = bodyAt(kHere);
    std::vector<int> hits;
    for (int tick = 0; tick < 13; ++tick) {
        if (count(latches, strike, body) == 1) {
            hits.push_back(tick);
        }
    }
    EXPECT_EQ(hits, (std::vector<int>{0, 4, 8, 12}));
}

TEST(CombatKitLatches, TheyMeetAnewAfterPartingOrAnAbsentBodyOrAReset) {
    Latches latches;
    const PlacedStrike strike = strikeAt(kHere);
    EXPECT_EQ(count(latches, strike, bodyAt(kHere)), 1u);
    EXPECT_EQ(count(latches, strike, bodyAt(kApart)), 0u);   // parted
    EXPECT_EQ(count(latches, strike, bodyAt(kHere)), 1u);    // met anew

    EXPECT_EQ(latches.read(std::span(&strike, 1), {}).size(), 0u);   // the body absent for a tick
    EXPECT_EQ(count(latches, strike, bodyAt(kHere)), 1u);

    EXPECT_EQ(count(latches, strike, bodyAt(kHere)), 0u);
    latches.reset(1, 0);
    EXPECT_EQ(count(latches, strike, bodyAt(kHere)), 1u);   // the strike's meetings ended
    latches.reset(1, 1);                                     // another strike of the same owner
    EXPECT_EQ(count(latches, strike, bodyAt(kHere)), 0u);

    Latches copy = latches;
    EXPECT_EQ(count(copy, strike, bodyAt(kHere)), 0u);   // a copy carries the meetings
    latches.clear();
    EXPECT_EQ(count(latches, strike, bodyAt(kHere)), 1u);
}

TEST(CombatKitLatches, TeamsAndOwnersDecideWhatAStrikeMeets) {
    Latches latches;
    const PlacedStrike strike = strikeAt(kHere);
    PlacedBody red = bodyAt(kHere, 3);
    red.team = Side::Red;
    EXPECT_EQ(count(latches, strike, red), 0u);               // a team it lacks
    EXPECT_EQ(count(latches, strike, bodyAt(kHere, 1)), 0u);  // its own owner's body

    PlacedStrike both = strikeAt(kHere);
    both.hits = {Side::Red, Side::Blue};
    const std::vector<PlacedBody> bodies{red, bodyAt(kHere, 4), bodyAt(kApart, 5)};
    const std::span<const Contact> contacts = latches.read(std::span(&both, 1), bodies);
    ASSERT_EQ(contacts.size(), 2u);
    EXPECT_EQ(contacts[0].struck, 3u);
    EXPECT_EQ(contacts[1].struck, 4u);
}

TEST(CombatKitLatches, FromIsTheWayTowardTheStriker) {
    struct Case {
        IntRect body;
        Dir from;
    };
    // The strike is a 16×16 box at the origin; each body overlaps it.
    const std::vector<Case> cases{
        {{.x = 8, .y = 2, .width = 16, .height = 16}, Dir::Left},
        {{.x = -8, .y = 2, .width = 16, .height = 16}, Dir::Right},
        {{.x = 2, .y = 8, .width = 16, .height = 16}, Dir::Up},
        {{.x = 2, .y = -8, .width = 16, .height = 16}, Dir::Down},
        {{.x = 4, .y = 4, .width = 16, .height = 16}, Dir::Left},    // equal distances: horizontal
        {{.x = 0, .y = 0, .width = 16, .height = 16}, Dir::None},    // one center
    };
    for (const Case& test : cases) {
        Latches latches;
        const PlacedStrike strike = strikeAt({.x = 0, .y = 0, .width = 16, .height = 16});
        const PlacedBody body = bodyAt(test.body);
        const std::span<const Contact> contacts = latches.read(std::span(&strike, 1), std::span(&body, 1));
        ASSERT_EQ(contacts.size(), 1u);
        EXPECT_EQ(contacts[0].from, test.from) << test.body.x << "," << test.body.y;
    }

    // Measured from the origin when one is given: a sword reaching past the body still drives it away
    // from the striker.
    Latches latches;
    PlacedStrike sword = strikeAt({.x = 16, .y = 0, .width = 8, .height = 16});
    sword.origin = {.x = 0, .y = 0, .width = 16, .height = 16};
    const PlacedBody close = bodyAt({.x = 12, .y = 0, .width = 16, .height = 16});
    const std::span<const Contact> contacts = latches.read(std::span(&sword, 1), std::span(&close, 1));
    ASSERT_EQ(contacts.size(), 1u);
    EXPECT_EQ(contacts[0].from, Dir::Left);
}

// ── The actor level: a world of two walled rooms ───────────────────────────────────────────────────

using ActorKit::Actor;
using ActorKit::Id;
using retropp::Vec2i;

std::string thrown(const std::function<void()>& run) {
    try {
        run();
    } catch (const std::exception& error) {
        return error.what();
    }
    return {};
}

retropp::EngineConfig configAt60() {
    retropp::EngineConfig config;
    config.timing = kAt60;
    return config;
}
const retropp::EngineConfig kConfig = configAt60();

enum class Cell : std::uint16_t { Wall = 0, Open = 1 };

constexpr CameraKit::View kView{.size = {.width = 160, .height = 128}, .origin = {.x = 0, .y = 16}};

// A room of 8 px cells, ringed by wall: pixels 0–7 of each edge are solid.
retropp::IndexGrid room(int width, int height) {
    retropp::IndexGrid map{.width = width, .height = height};
    map.values.resize(static_cast<std::size_t>(width) * static_cast<std::size_t>(height));
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            const bool edge = x == 0 || y == 0 || x == width - 1 || y == height - 1;
            map.values[static_cast<std::size_t>(y) * static_cast<std::size_t>(width) + static_cast<std::size_t>(x)] =
                static_cast<std::uint16_t>(edge ? Cell::Wall : Cell::Open);
        }
    }
    return map;
}

WorldKit::Area areaOver(const char* name, const retropp::IndexGrid& map) {
    return WorldKit::Area{.name = name,
                          .layers = {{.name = "ground", .tiles = &map,
                                      .art = retropp::TileCatalog{.entries = {
                                          {.id = 0, .sheet = retropp::AtlasId{7}, .slot = 1, .palette = retropp::PaletteId{4}},
                                          {.id = 1, .sheet = retropp::AtlasId{7}, .slot = 0, .palette = retropp::PaletteId{4}},
                                      }}}},
                          .actorSlots = {{.name = "actors", .z = 5}},
                          .collision = &map};
}

constexpr WorldKit::Place kRing{.layout = 0, .area = 0};
constexpr WorldKit::Place kYard{.layout = 0, .area = 1};

// ── The game's names ───────────────────────────────────────────────────────────────────────────────

enum class Team : std::uint8_t { Hero, Enemy };
enum class Cue : std::uint8_t { Drop };
constexpr ScriptKit::Trigger Drop{Cue::Drop};   // raised by the test on a dropper

struct Input {
    bool jab = false;
    bool hook = false;
    bool plant = false;
    bool shove = false;
    bool daze = false;
};

struct OtherInput {
    bool jab = false;
};

const ScriptKit::Value<Dir> Heading;       // a walker's own: where it heads
const ScriptKit::Value<int> Payload;       // a fighter's own: the payload of the last strike that hurt it
const ScriptKit::Value<int> Taken;         // a target's own: the payloads its Hurt script has added up
const ScriptKit::Value<int> FromAbove;     // a target's own counts of hurts by side
const ScriptKit::Value<int> FromBelow;
const ScriptKit::Value<int> HitsBelow;     // the hero's own count of hits on something below it
const ScriptKit::Value<bool> Shielded;     // a target's own: its body is out of play while it is true
const ScriptKit::Value<bool> Armed;        // the game's: the spikes are out while it is true

struct State {
    ActorKit::Actors actors{kConfig};
    WorldKit::Camera camera{kRing.layout, kRing.area};
    CombatKit::Fighters fighters{kConfig};
    bool armed = true;
};

const ScriptKit::Bindings<State> kBindings{{Armed, &State::armed}};

constexpr IntRect kFrame{.x = 0, .y = 0, .width = 16, .height = 16};

// A strike in the 16 × 8 box below a 16 × 16 frame, turned the way its owner faces.
CombatKit::Strike ahead(int payload = 1) {
    return {.box = Faced::turned({.x = 0, .y = 16, .width = 16, .height = 8}, kFrame), .hits = {Team::Enemy},
            .payload = payload};
}

CombatKit::Fighter heroFighter() {
    CombatKit::Strike hook = ahead(3);
    hook.hitstop = 4;
    hook.knockback = {.pixels = 12, .ticks = 8};
    CombatKit::Strike shove = ahead();
    shove.knockback = {.pixels = 12, .ticks = 8};
    CombatKit::Strike daze = ahead();
    daze.stun = 5;
    return {
        .bodies = {{.box = kFrame, .team = Team::Hero, .invincible = 6}},
        .moves = {
            {.name = "jab", .startup = 2, .active = 3, .recovery = 2, .strikes = {ahead()},
             .cancel = {.from = 3, .to = 7}},
            {.name = "hook", .startup = 4, .active = 2, .recovery = 6, .strikes = {hook}},
            {.name = "plant", .startup = 1, .active = 2, .recovery = 3, .holds = true},
            {.name = "shove", .active = 1, .strikes = {shove}},
            {.name = "daze", .active = 1, .strikes = {daze}},
        },
        .starts = {{&Input::jab, "jab"}, {&Input::hook, "hook"}, {&Input::plant, "plant"},
                   {&Input::shove, "shove"}, {&Input::daze, "daze"}},
        .payload = Payload,
    };
}

const ScriptKit::Script kTaking{.name = "taking", .on = CombatKit::Hurt, .body = {ScriptKit::set(Taken, Taken + Payload)}};
const ScriptKit::Script kAbove{.name = "above", .on = CombatKit::Hurt, .from = ActorKit::Above,
                               .body = {ScriptKit::set(FromAbove, FromAbove + 1)}};
const ScriptKit::Script kBelow{.name = "below", .on = CombatKit::Hurt, .from = ActorKit::Below,
                               .body = {ScriptKit::set(FromBelow, FromBelow + 1)}};
const ScriptKit::Script kLanded{.name = "landed", .on = CombatKit::Hit, .from = ActorKit::Below,
                                .body = {ScriptKit::set(HitsBelow, HitsBelow + 1)}};

TopDownMovement::WalkerConfig walkerConfig() { return {.speed = 1, .collision = kFrame}; }

Actor hero() {
    return {.slot = "actors",
            .ownValues = {{Heading, Dir::None}, {Payload, 0}, {HitsBelow, 0}},
            .scripts = {&kLanded},
            .mover = ActorKit::movedBy<TopDownMovement::Walker>(walkerConfig(), Heading),
            .parts = {heroFighter()}};
}

// A walker with a body of the enemy's team, out of play while it is Shielded.
Actor target() {
    return {.slot = "actors",
            .ownValues = {{Heading, Dir::None}, {Payload, 0}, {Taken, 0}, {FromAbove, 0}, {FromBelow, 0},
                          {Shielded, false}},
            .scripts = {&kTaking, &kAbove, &kBelow},
            .mover = ActorKit::movedBy<TopDownMovement::Walker>(walkerConfig(), Heading),
            .parts = {CombatKit::Fighter{.bodies = {{.box = kFrame, .team = Team::Enemy, .on = !Shielded}},
                                         .moves = {{.name = "jab", .active = 2}},
                                         .payload = Payload}}};
}

// Spikes: a hazard that hurts the hero while the game's Armed holds.
Actor spikes() {
    return {.slot = "actors", .box = kFrame,
            .parts = {CombatKit::Fighter{.strikes = {{.box = kFrame, .hits = {Team::Hero}, .payload = 2, .on = Armed}}}}};
}

const Actor kSpike = spikes();
const ScriptKit::Script kDrop{.name = "drop", .on = Drop, .body = {ActorKit::spawn(kSpike)}};

class Fight : public ::testing::Test {
protected:
    retropp::IndexGrid ringMap = room(20, 16);
    retropp::IndexGrid yardMap = room(20, 16);
    WorldKit::World world{.layouts = {WorldKit::Layout{
        .name = "gym",
        .areas = {areaOver("ring", ringMap), areaOver("yard", yardMap)},
        .cellSize = 8,
        .open = Cell::Open,
        .view = kView,
    }}};
    State state;
    ActorKit::Config config{.world = &world, .bindings = &kBindings};

    void SetUp() override { WorldKit::validate(world); }

    // A tick of the game: ActorKit's, then CombatKit's.
    void tick(const Input& input = {}) {
        ActorKit::tick(state.actors, config, state.camera, input, state);
        CombatKit::tick(state.fighters, state.actors, config, input, state);
    }

    // A tick with each fighter frozen while it is stopped, as WorldKit's scene freezes it.
    void tickFreezingStopped(const Input& input = {}) {
        for (const Id id : state.actors.ids()) {
            if (state.fighters.has(id) && state.fighters.stopped(id)) {
                state.actors.freeze(id);
            } else {
                state.actors.wake(id);
            }
        }
        tick(input);
    }

    void ticks(int count, const Input& input = {}) {
        for (int n = 0; n < count; ++n) {
            tick(input);
        }
    }

    std::size_t contactsNow() const { return state.fighters.contacts().size(); }
};

TEST_F(Fight, APressStartsAMoveThatTickAndItsStrikeLandsOnItsFirstActiveTick) {
    const Id boxer = state.actors.spawn(hero(), kRing, {40, 40});
    const Id bag = state.actors.spawn(target(), kRing, {40, 58});   // below, inside the jab's reach
    tick();
    ASSERT_TRUE(state.fighters.has(boxer));
    EXPECT_FALSE(state.fighters.active(boxer).has_value());

    tick({.jab = true});
    EXPECT_EQ(state.fighters.active(boxer), (Playing{.move = 0, .tick = 0, .phase = Phase::Startup}));
    EXPECT_EQ(contactsNow(), 0u);
    tick({.jab = true});   // held: the jab plays on, outside its cancel window
    EXPECT_EQ(state.fighters.active(boxer)->tick, 1);
    EXPECT_EQ(contactsNow(), 0u);
    tick();
    EXPECT_EQ(state.fighters.active(boxer), (Playing{.move = 0, .tick = 2, .phase = Phase::Active}));
    ASSERT_EQ(contactsNow(), 1u);
    EXPECT_EQ(state.fighters.contacts()[0],
              (Contact{.striker = boxer, .struck = bag, .strike = 0, .body = 0, .from = Dir::Up, .payload = 1}));
    for (int tick2 = 3; tick2 < 7; ++tick2) {
        tick();
        EXPECT_EQ(contactsNow(), 0u) << tick2;   // once per activation
    }
    tick();
    EXPECT_FALSE(state.fighters.active(boxer).has_value());
}

TEST_F(Fight, BeginStartsAMoveOnTheNextTickAndCancelEndsIt) {
    const Id boxer = state.actors.spawn(hero(), kRing, {40, 40});
    tick();
    EXPECT_TRUE(state.fighters.begin(boxer, "hook"));
    EXPECT_FALSE(state.fighters.active(boxer).has_value());
    tick();
    EXPECT_EQ(state.fighters.active(boxer), (Playing{.move = 1, .tick = 0, .phase = Phase::Startup}));
    EXPECT_FALSE(state.fighters.begin(boxer, "jab"));   // the hook has no cancel window
    EXPECT_NE(thrown([&] { (void)state.fighters.begin(boxer, "uppercut"); }).find("'uppercut'"), std::string::npos);

    state.fighters.cancel(boxer);
    EXPECT_FALSE(state.fighters.active(boxer).has_value());
    EXPECT_TRUE(state.fighters.begin(boxer, "jab"));
    tick({.hook = true});   // the begun move comes first
    EXPECT_EQ(state.fighters.active(boxer)->move, 0u);
}

TEST_F(Fight, AnotherMoveStartsInTheCancelWindow) {
    const Id boxer = state.actors.spawn(hero(), kRing, {40, 40});
    tick();
    tick({.jab = true});
    std::vector<std::size_t> moves;
    for (int n = 1; n < 6; ++n) {
        tick({.hook = true});
        moves.push_back(state.fighters.active(boxer)->move);
    }
    // Ticks 1 and 2 of the jab hold; on tick 3 its cancel window opens and the hook starts.
    EXPECT_EQ(moves, (std::vector<std::size_t>{0, 0, 1, 1, 1}));
}

TEST_F(Fight, AMoveThatHoldsStandsTheActorThroughItAndItWalksOnAfter) {
    const Id boxer = state.actors.spawn(hero(), kRing, {40, 40});
    state.actors.set(boxer, Heading, Dir::Right);
    tick();
    EXPECT_EQ(state.actors.position(boxer).x, 41);
    tick({.plant = true});   // walks, then plants: six ticks
    std::vector<int> xs;
    for (int n = 0; n < 8; ++n) {
        tick();
        xs.push_back(state.actors.position(boxer).x);
    }
    EXPECT_EQ(xs, (std::vector<int>{42, 42, 42, 42, 42, 42, 43, 44}));
    EXPECT_EQ(state.actors.facing(boxer), Dir::Right);
}

TEST_F(Fight, TheStrikeIsTheBoxForTheWayTheActorFaces) {
    struct Case {
        Dir face;
        Vec2i targetAt;
    };
    // The hero stands at (60, 50); each target lies in the jab's reach for one facing only.
    const std::vector<Case> cases{
        {Dir::Down, {60, 68}}, {Dir::Up, {60, 30}}, {Dir::Left, {38, 50}}, {Dir::Right, {82, 50}}};
    for (const Case& test : cases) {
        State fresh;
        const Id boxer = fresh.actors.spawn(hero(), kRing, {60, 50});
        std::vector<Id> targets;
        for (const Case& other : cases) {
            targets.push_back(fresh.actors.spawn(target(), kRing, other.targetAt));
        }
        const auto step = [&](const Input& input) {
            ActorKit::tick(fresh.actors, config, fresh.camera, input, fresh);
            CombatKit::tick(fresh.fighters, fresh.actors, config, input, fresh);
        };
        fresh.actors.set(boxer, Heading, test.face);
        step({});
        fresh.actors.set(boxer, Heading, Dir::None);
        step({.jab = true});
        step({});
        step({});
        ASSERT_EQ(fresh.fighters.contacts().size(), 1u) << static_cast<int>(test.face);
        const std::size_t expected = static_cast<std::size_t>(&test - cases.data());
        EXPECT_EQ(fresh.fighters.contacts()[0].struck, targets[expected]);
    }
}

TEST_F(Fight, AHazardHitsAndHitsAgainOnceTheBodyComesBackIntoPlay) {
    const Id boxer = state.actors.spawn(hero(), kRing, {40, 40});
    state.actors.spawn(spikes(), kRing, {44, 44});
    std::vector<int> hits;
    std::vector<std::optional<CombatKit::Elapsed>> invincible;
    for (int n = 0; n < 15; ++n) {
        tick();
        if (contactsNow() == 1) {
            hits.push_back(n);
        }
        invincible.push_back(state.fighters.invincible(boxer));
    }
    EXPECT_EQ(hits, (std::vector<int>{0, 7, 14}));
    EXPECT_EQ(invincible[0], (CombatKit::Elapsed{.elapsed = 0, .length = 6}));
    EXPECT_EQ(invincible[1], (CombatKit::Elapsed{.elapsed = 1, .length = 6}));
    EXPECT_EQ(invincible[6], (CombatKit::Elapsed{.elapsed = 6, .length = 6}));
    EXPECT_EQ(invincible[7], (CombatKit::Elapsed{.elapsed = 0, .length = 6}));
    EXPECT_EQ(state.actors.get(boxer, Payload), 2);
    EXPECT_THROW((void)state.fighters.invincible(boxer, 1), std::out_of_range);
}

TEST_F(Fight, OnTurnsABodyAndAStrikeOutOfPlayByAnOwnValueAndAGameValue) {
    const Id boxer = state.actors.spawn(hero(), kRing, {40, 40});
    const Id bag = state.actors.spawn(target(), kRing, {40, 58});
    const Id spike = state.actors.spawn(spikes(), kRing, {40, 40});
    state.armed = false;
    state.actors.set(bag, Shielded, true);
    tick();
    tick({.shove = true});
    EXPECT_EQ(contactsNow(), 0u);   // the bag shielded, the spikes unarmed

    state.armed = true;
    tick();
    ASSERT_EQ(contactsNow(), 1u);
    EXPECT_EQ(state.fighters.contacts()[0].striker, spike);

    state.actors.set(bag, Shielded, false);
    state.fighters.cancel(boxer);
    tick({.shove = true});
    ASSERT_EQ(contactsNow(), 1u);
    EXPECT_EQ(state.fighters.contacts()[0].struck, bag);
}

TEST_F(Fight, HitstopStopsBothAndHoldsTheirMovesWhileTheyAreFrozen) {
    const Id boxer = state.actors.spawn(hero(), kRing, {40, 40});
    const Id bag = state.actors.spawn(target(), kRing, {40, 58});
    tickFreezingStopped();
    tickFreezingStopped({.hook = true});
    for (int n = 1; n <= 4; ++n) {
        tickFreezingStopped();
    }
    ASSERT_EQ(contactsNow(), 1u);   // tick 4 of the hook: its first active tick
    EXPECT_TRUE(state.fighters.stopped(boxer));
    EXPECT_TRUE(state.fighters.stopped(bag));

    std::vector<int> moveTicks;
    std::vector<int> bagYs;
    for (int n = 0; n < 7; ++n) {
        tickFreezingStopped();
        moveTicks.push_back(state.fighters.active(boxer)->tick);
        bagYs.push_back(state.actors.position(bag).y);
    }
    // Four ticks frozen, then the hook carries on and the knockback begins.
    EXPECT_EQ(moveTicks, (std::vector<int>{4, 4, 4, 4, 5, 6, 7}));
    EXPECT_EQ(bagYs, (std::vector<int>{58, 58, 58, 58, 59, 61, 62}));
    EXPECT_FALSE(state.fighters.stopped(boxer));
}

TEST_F(Fight, KnockbackPushesTheStruckAwayOverItsTicksAndAWallStopsIt) {
    state.actors.spawn(hero(), kRing, {40, 40});
    const Id bag = state.actors.spawn(target(), kRing, {40, 58});
    tick();
    tick({.shove = true});   // a startup of 0: it lands this tick
    ASSERT_EQ(contactsNow(), 1u);
    std::vector<int> ys;
    for (int n = 0; n < 9; ++n) {
        tick();
        ys.push_back(state.actors.position(bag).y);
    }
    EXPECT_EQ(ys, (std::vector<int>{59, 61, 62, 64, 65, 67, 68, 70, 70}));   // 12 over 8: 1, 2, 1, 2, …

    State walled;
    const Id boxer = walled.actors.spawn(hero(), kRing, {40, 84});
    const Id pressed = walled.actors.spawn(target(), kRing, {40, 100});
    for (const Input& input : {Input{}, Input{.shove = true}}) {
        ActorKit::tick(walled.actors, config, walled.camera, input, walled);
        CombatKit::tick(walled.fighters, walled.actors, config, input, walled);
    }
    for (int n = 0; n < 9; ++n) {
        ActorKit::tick(walled.actors, config, walled.camera, Input{}, walled);
        CombatKit::tick(walled.fighters, walled.actors, config, Input{}, walled);
    }
    EXPECT_EQ(walled.actors.position(pressed).y, 104);   // the wall starts at 120
    EXPECT_EQ(walled.actors.position(boxer).y, 84);
}

TEST_F(Fight, StunStandsTheStruckAndStartsNoMove) {
    state.actors.spawn(hero(), kRing, {40, 40});
    const Id bag = state.actors.spawn(target(), kRing, {40, 58});
    tick();
    state.actors.set(bag, Heading, Dir::Right);
    tick({.daze = true});
    EXPECT_EQ(state.actors.position(bag).x, 41);
    EXPECT_TRUE(state.fighters.stunned(bag));
    EXPECT_FALSE(state.fighters.begin(bag, "jab"));
    std::vector<int> xs;
    std::vector<bool> stunned;
    for (int n = 0; n < 7; ++n) {
        tick();
        xs.push_back(state.actors.position(bag).x);
        stunned.push_back(state.fighters.stunned(bag));
    }
    EXPECT_EQ(xs, (std::vector<int>{41, 41, 41, 41, 41, 42, 43}));
    EXPECT_EQ(stunned, (std::vector<bool>{true, true, true, true, false, false, false}));
    EXPECT_TRUE(state.fighters.begin(bag, "jab"));
}

TEST_F(Fight, ThePayloadIsWrittenAtOnceAndReadByTheHurtScriptOnTheNextTick) {
    const Id boxer = state.actors.spawn(hero(), kRing, {40, 40});
    const Id bag = state.actors.spawn(target(), kRing, {40, 58});
    tick();
    tick({.shove = true});
    EXPECT_EQ(state.actors.get(bag, Payload), 1);
    EXPECT_EQ(state.actors.get(bag, Taken), 0);
    tick();   // the Hurt script starts and asks
    EXPECT_EQ(state.actors.get(bag, Taken), 0);
    tick();   // what it asked is written
    EXPECT_EQ(state.actors.get(bag, Taken), 1);
    EXPECT_EQ(state.actors.get(boxer, Payload), 0);
}

TEST_F(Fight, HurtAndHitAreRaisedWithTheSideTheOtherActorLiesOn) {
    const Id boxer = state.actors.spawn(hero(), kRing, {40, 40});
    const Id bag = state.actors.spawn(target(), kRing, {40, 58});
    tick();
    tick({.shove = true});
    ticks(2);
    EXPECT_EQ(state.actors.get(bag, FromAbove), 1);   // the striker is above it
    EXPECT_EQ(state.actors.get(bag, FromBelow), 0);
    EXPECT_EQ(state.actors.get(boxer, HitsBelow), 1);   // what it hit is below it
}

TEST_F(Fight, AStrikeMeetsBodiesInItsOwnAreaAlone) {
    const Id boxer = state.actors.spawn(hero(), kRing, {40, 40});
    const Id spike = state.actors.spawn(spikes(), kYard, {40, 40});
    tick();
    EXPECT_EQ(contactsNow(), 0u);
    state.actors.moveTo(spike, kRing, {40, 40});
    tick();
    ASSERT_EQ(contactsNow(), 1u);
    EXPECT_EQ(state.fighters.contacts()[0].struck, boxer);
}

TEST_F(Fight, AFighterSpawnedByAScriptFightsFromItsNextTick) {
    const Id boxer = state.actors.spawn(hero(), kRing, {40, 40});
    const Id dropper = state.actors.spawn(Actor{.slot = "actors", .box = kFrame, .scripts = {&kDrop}}, kRing, {40, 40});
    tick();
    state.actors.raise(dropper, Drop);
    tick();   // the drop script starts and asks for the spike
    EXPECT_EQ(state.actors.size(), 2u);
    tick();   // the spike is spawned in this tick's requests
    ASSERT_EQ(state.actors.size(), 3u);
    const Id spike = state.actors.ids().back();
    EXPECT_FALSE(state.fighters.has(spike));
    EXPECT_EQ(contactsNow(), 0u);
    tick();
    EXPECT_TRUE(state.fighters.has(spike));
    ASSERT_EQ(contactsNow(), 1u);
    EXPECT_EQ(state.fighters.contacts()[0].struck, boxer);
}

TEST_F(Fight, ARemovedFightersRowIsGoneAfterTheNextTick) {
    state.actors.spawn(hero(), kRing, {40, 40});
    const Id bag = state.actors.spawn(target(), kRing, {80, 80});
    tick();
    ASSERT_TRUE(state.fighters.has(bag));
    state.actors.remove(bag);
    tick();
    EXPECT_FALSE(state.fighters.has(bag));
    EXPECT_NE(thrown([&] { (void)state.fighters.active(bag); }).find("actor " + std::to_string(bag)),
              std::string::npos);
    EXPECT_THROW((void)state.fighters.stopped(bag), std::out_of_range);
}

TEST_F(Fight, AFrozenFighterHoldsAllButItsHitstop) {
    const Id boxer = state.actors.spawn(hero(), kRing, {40, 40});
    const Id bag = state.actors.spawn(target(), kRing, {40, 58});
    tick();
    tick({.jab = true});
    state.actors.freeze(boxer);
    ticks(3);
    EXPECT_EQ(state.fighters.active(boxer)->tick, 0);
    state.actors.wake(boxer);
    tick();
    EXPECT_EQ(state.fighters.active(boxer)->tick, 1);

    state.fighters.cancel(boxer);
    tick({.hook = true});
    ticks(4);
    ASSERT_TRUE(state.fighters.stopped(bag));
    state.actors.freeze(bag);
    ticks(4);   // the stop runs down while it is frozen
    EXPECT_FALSE(state.fighters.stopped(bag));
    EXPECT_EQ(state.actors.position(bag).y, 58);
}

TEST_F(Fight, ACopiedFightersRunsOnAlone) {
    const Id boxer = state.actors.spawn(hero(), kRing, {40, 40});
    state.actors.spawn(target(), kRing, {40, 58});
    tick();
    tick({.jab = true});
    State copy = state;
    tick();
    tick();
    EXPECT_EQ(state.fighters.active(boxer)->tick, 2);
    EXPECT_EQ(contactsNow(), 1u);
    EXPECT_EQ(copy.fighters.active(boxer)->tick, 0);
    EXPECT_EQ(copy.fighters.contacts().size(), 0u);
    copy.fighters.cancel(boxer);
    EXPECT_TRUE(state.fighters.active(boxer).has_value());
}

// A walker started by Input::jab on one move, `move`.
Actor swinger(CombatKit::Move move) {
    const std::string name = move.name;
    return {.slot = "actors",
            .ownValues = {{Heading, Dir::None}},
            .mover = ActorKit::movedBy<TopDownMovement::Walker>(walkerConfig(), Heading),
            .parts = {CombatKit::Fighter{.moves = {std::move(move)}, .starts = {{&Input::jab, name}}}}};
}

// A strike with a window of its own is out through those ticks of its move, whatever the move's phase: here
// from tick 1, in the startup, to tick 3, hitting every tick it is out.
TEST_F(Fight, AStrikeWithAWindowIsOutThroughThoseTicksOfItsMove) {
    CombatKit::Strike early = ahead();
    early.during = {.from = 1, .to = 4};
    early.again = 1;
    state.actors.spawn(swinger({.name = "early", .startup = 4, .active = 1, .recovery = 2, .strikes = {early}}),
                       kRing, {40, 40});
    state.actors.spawn(target(), kRing, {40, 58});
    tick();
    tick({.jab = true});
    EXPECT_EQ(contactsNow(), 0u);
    for (int n = 1; n <= 6; ++n) {
        tick();
        EXPECT_EQ(contactsNow(), n <= 3 ? 1u : 0u) << n;
    }
}

// A move hits each body once each time it plays, with whichever of its strikes meets the body first: the
// second strike, out after the first over the same box, passes the body over. Played again, the move hits
// it again.
TEST_F(Fight, AMoveHitsEachBodyOnceEachTimeItPlaysAcrossItsStrikes) {
    CombatKit::Strike first = ahead(1);
    first.during = {.from = 0, .to = 2};
    CombatKit::Strike second = ahead(2);
    second.during = {.from = 2, .to = 4};
    const Id boxer = state.actors.spawn(
        swinger({.name = "sweep", .active = 4, .recovery = 1, .strikes = {first, second}}), kRing, {40, 40});
    const Id bag = state.actors.spawn(target(), kRing, {40, 58});
    tick();
    for (int play = 0; play < 2; ++play) {
        tick({.jab = true});
        ASSERT_EQ(contactsNow(), 1u) << play;
        EXPECT_EQ(state.fighters.contacts()[0],
                  (Contact{.striker = boxer, .struck = bag, .strike = 0, .body = 0, .from = Dir::Up, .payload = 1}));
        for (int n = 1; n <= 5; ++n) {
            tick();
            EXPECT_EQ(contactsNow(), 0u) << play << " " << n;
        }
        EXPECT_FALSE(state.fighters.active(boxer).has_value()) << play;
    }
}

TEST_F(Fight, AFighterThatCannotBeRunThrowsNamingTheActor) {
    const auto first = [&](const Actor& actor) {
        State fresh;
        const Id id = fresh.actors.spawn(actor, kRing, {40, 40});
        const std::string what = thrown([&] {
            ActorKit::tick(fresh.actors, config, fresh.camera, Input{}, fresh);
            CombatKit::tick(fresh.fighters, fresh.actors, config, Input{}, fresh);
        });
        EXPECT_NE(what.find("actor " + std::to_string(id)), std::string::npos) << what;
        return what;
    };
    EXPECT_NE(first(Actor{.box = kFrame,
                          .parts = {CombatKit::Fighter{.starts = {{&Input::jab, "jab"}}}}})
                  .find("'jab'"),
              std::string::npos);
    EXPECT_NE(first(Actor{.box = kFrame, .parts = {CombatKit::Fighter{.payload = Payload}}}).find("ownValues"),
              std::string::npos);
    EXPECT_NE(first(Actor{.box = kFrame,
                          .parts = {CombatKit::Fighter{.moves = {{.name = "feint", .active = 2,
                                                                  .cancel = {.from = 1, .to = 3}}}}}})
                  .find("'feint'"),
              std::string::npos);
    CombatKit::Strike reach = ahead();
    reach.during = {.from = 0, .to = 5};
    EXPECT_NE(first(Actor{.box = kFrame,
                          .parts = {CombatKit::Fighter{.moves = {{.name = "reach", .active = 2,
                                                                  .strikes = {reach}}}}}})
                  .find("'reach'"),
              std::string::npos);
    const ScriptKit::Value<bool> Unbound;
    EXPECT_NE(first(Actor{.box = kFrame,
                          .parts = {CombatKit::Fighter{.bodies = {{.box = kFrame, .on = Unbound}}}}})
                  .find(std::to_string(Unbound.id())),
              std::string::npos);
}

TEST_F(Fight, AStartForAnotherInputTypeThrows) {
    state.actors.spawn(Actor{.box = kFrame,
                             .parts = {CombatKit::Fighter{.moves = {{.name = "jab", .active = 1}},
                                                          .starts = {{&OtherInput::jab, "jab"}}}}},
                       kRing, {40, 40});
    EXPECT_THROW(tick(), std::logic_error);
}

}  // namespace
