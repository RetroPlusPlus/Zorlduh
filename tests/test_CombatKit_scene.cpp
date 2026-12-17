// CombatKit run by WorldKit's scene: the scene finds a hit by itself; a hit's stop freezes
// both actors through the scene's rule for the stop's length; a fighter frozen off screen holds its move; a
// fighter spawned by a script fights from its next tick; a scroll holds a knockback; the followed actor
// knocked through a door is carried by the camera as a walk carries it; a copied scene fights on alone.
// The world is built in code, the actors walk with TopDownMovement's walkers, and the tests run headless.

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <optional>
#include <utility>
#include <vector>

#include "retropp/engine_config.h"
#include "retropp/geometry.h"
#include "retropp/input_actions.h"
#include "retropp/palette.h"
#include "retropp/tilemap.h"
#include "retropp/timing.h"

#include "ScriptKit/entry.h"
#include "ScriptKit/script.h"
#include "ScriptKit/value.h"

#include "CameraKit/camera.h"

#include "TopDownMovement/walker.h"

#include "WorldKit/area.h"
#include "WorldKit/camera.h"
#include "WorldKit/scene.h"

#include "ActorKit/actor.h"
#include "ActorKit/actors.h"
#include "ActorKit/commands.h"
#include "ActorKit/config.h"
#include "ActorKit/mover.h"
#include "ActorKit/triggers.h"

#include "CombatKit/faced.h"
#include "CombatKit/fighter.h"
#include "CombatKit/fighters.h"
#include "CombatKit/move.h"

namespace {

using ActorKit::Actor;
using ActorKit::Id;
using retropp::Dir;
using retropp::IntRect;
using retropp::Vec2i;
using WorldKit::Place;

// ── The world: a ring and a yard, joined by a door ─────────────────────────────────────────────────

enum class Cell : std::uint16_t { Wall = 0, Open = 1 };

constexpr CameraKit::View kView{.size = {.width = 160, .height = 128}, .origin = {.x = 0, .y = 16}};

// A room of 8 px cells, ringed by wall but its doorways.
retropp::IndexGrid room(int width, int height, const std::vector<Vec2i>& doorways) {
    retropp::IndexGrid map{.width = width, .height = height};
    map.values.resize(static_cast<std::size_t>(width) * static_cast<std::size_t>(height));
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            const bool edge = x == 0 || y == 0 || x == width - 1 || y == height - 1;
            map.values[static_cast<std::size_t>(y) * static_cast<std::size_t>(width) + static_cast<std::size_t>(x)] =
                static_cast<std::uint16_t>(edge ? Cell::Wall : Cell::Open);
        }
    }
    for (const Vec2i door : doorways) {
        map.values[static_cast<std::size_t>(door.y) * static_cast<std::size_t>(width) + static_cast<std::size_t>(door.x)] =
            static_cast<std::uint16_t>(Cell::Open);
    }
    return map;
}

std::vector<Vec2i> column(int x) {
    std::vector<Vec2i> cells;
    for (int y = 6; y <= 9; ++y) {
        cells.push_back({.x = x, .y = y});
    }
    return cells;
}

enum Gym : std::uint8_t { Ring, Yard };

constexpr Place kRing{.layout = 0, .area = Gym::Ring};
constexpr Place kYard{.layout = 0, .area = Gym::Yard};

WorldKit::Area area(const char* name, const retropp::IndexGrid& map, std::vector<WorldKit::Opening> openings) {
    return WorldKit::Area{.name = name,
                          .layers = {{.name = "ground", .tiles = &map,
                                      .art = retropp::TileCatalog{.entries = {
                                          {.id = 0, .sheet = retropp::AtlasId{7}, .slot = 1, .palette = retropp::PaletteId{4}},
                                          {.id = 1, .sheet = retropp::AtlasId{7}, .slot = 0, .palette = retropp::PaletteId{4}},
                                      }}}},
                          .actorSlots = {{.name = "actors", .z = 5}},
                          .collision = &map,
                          .openings = std::move(openings)};
}

// ── The game's names, input, and state ──────────────────────────────────────────────────────────────

enum class Team : std::uint8_t { Hero, Enemy };

struct Input {
    bool jab = false;
    bool hook = false;
    bool shove = false;
};

const ScriptKit::Value<Dir> Heading;   // a walker's own: where it heads

struct State {
    WorldKit::Scene scene;
};

constexpr IntRect kFrame{.x = 0, .y = 0, .width = 16, .height = 16};

// A strike in the 16 × 8 box below a 16 × 16 frame, turned the way its owner faces.
CombatKit::Strike ahead(Team hits) {
    return {.box = CombatKit::Faced::turned({.x = 0, .y = 16, .width = 16, .height = 8}, kFrame), .hits = {hits}};
}

// Three moves: a jab, a hook that stops both actors for 4 ticks and knocks 12 pixels over 8, and a shove
// out at once that knocks 16 pixels over 16.
CombatKit::Fighter fighter(Team team, Team hits) {
    CombatKit::Strike hook = ahead(hits);
    hook.hitstop = 4;
    hook.knockback = {.pixels = 12, .ticks = 8};
    CombatKit::Strike shove = ahead(hits);
    shove.knockback = {.pixels = 16, .ticks = 16};
    return {.bodies = {{.box = kFrame, .team = team}},
            .moves = {{.name = "jab", .startup = 2, .active = 3, .recovery = 2, .strikes = {ahead(hits)}},
                      {.name = "hook", .startup = 1, .active = 2, .recovery = 6, .strikes = {hook}},
                      {.name = "shove", .active = 1, .strikes = {shove}}},
            .starts = {{&Input::jab, "jab"}, {&Input::hook, "hook"}, {&Input::shove, "shove"}}};
}

// A 16 × 16 walker of `team` driven by its own Heading, whose strikes hit `hits`.
Actor walker(Team team, Team hits) {
    return {.slot = "actors",
            .ownValues = {{Heading, Dir::None}},
            .mover = ActorKit::movedBy<TopDownMovement::Walker>(TopDownMovement::WalkerConfig{.speed = 1, .collision = kFrame},
                                                                Heading),
            .parts = {fighter(team, hits)}};
}

// Spikes: a hazard that hurts the hero.
Actor spikes() {
    return {.slot = "actors", .box = kFrame,
            .parts = {CombatKit::Fighter{.strikes = {{.box = kFrame, .hits = {Team::Hero}}}}}};
}

const Actor kSpikes = spikes();
const ScriptKit::Script kDrop{.name = "drop", .on = ActorKit::Enter, .body = {ActorKit::spawn(kSpikes)}};

class SceneFights : public ::testing::Test {
protected:
    // The ring, 160 × 128, its east door (rows 6–9) scrolling into the yard's west door.
    retropp::IndexGrid ringMap = room(20, 16, column(19));
    retropp::IndexGrid yardMap = room(20, 16, column(0));
    WorldKit::World world{.layouts = {WorldKit::Layout{
        .name = "gym",
        .areas = {area("ring", ringMap,
                       {{.name = "east door", .side = WorldKit::Side::East, .span = {6, 9},
                         .transition = WorldKit::Transition::Scroll, .leadsTo = {.area = Gym::Yard, .opening = "west door"}}}),
                  area("yard", yardMap,
                       {{.name = "west door", .side = WorldKit::Side::West, .span = {6, 9},
                         .transition = WorldKit::Transition::Scroll, .leadsTo = {.area = Gym::Ring, .opening = "east door"}}})},
        .cellSize = 8,
        .open = Cell::Open,
        .view = kView,
    }}};
    std::optional<State> state;

    void SetUp() override {
        retropp::EngineConfig::active.timing = retropp::TimingProfile{.tickPeriodNs = retropp::TickPeriodNs::Hz60};
    }

    // Builds the scene over the world with the camera in the ring.
    void start() {
        WorldKit::validate(world);
        state.emplace(State{.scene = WorldKit::Scene{world, WorldKit::Camera{kRing.layout, kRing.area}}});
    }

    WorldKit::Scene& scene() { return state->scene; }
    ActorKit::Actors& actors() { return state->scene.actors(); }
    CombatKit::Fighters& fighters() { return state->scene.fighters(); }

    Id spawn(const Actor& actor, Place place, Vec2i at, WorldKit::AwakeWhen awakeWhen = WorldKit::AwakeWhen::Always) {
        return scene().spawn(WorldKit::AreaActor{.actor = actor, .at = at, .awakeWhen = awakeWhen}, place);
    }

    WorldKit::Step tick(const Input& input = {}) { return state->scene.tick(input, *state); }

    // Turns the walker `id` to face `way`, a pixel's walk that way.
    void face(Id id, Dir way) {
        actors().set(id, Heading, way);
        (void)tick();
        actors().set(id, Heading, Dir::None);
    }
};

TEST_F(SceneFights, TheSceneFindsAHitWithNoCallOfTheGames) {
    start();
    const Id hero = spawn(walker(Team::Hero, Team::Enemy), kRing, {40, 40});
    const Id bag = spawn(walker(Team::Enemy, Team::Hero), kRing, {40, 58});   // below, in the jab's reach
    scene().follow(hero);
    (void)tick();
    ASSERT_TRUE(fighters().has(hero));
    ASSERT_TRUE(fighters().has(bag));

    (void)tick({.jab = true});
    EXPECT_EQ(fighters().active(hero), (CombatKit::Playing{.move = 0, .tick = 0, .phase = CombatKit::Phase::Startup}));
    (void)tick();
    EXPECT_TRUE(fighters().contacts().empty());
    (void)tick();
    ASSERT_EQ(fighters().contacts().size(), 1u);
    EXPECT_EQ(fighters().contacts()[0],
              (CombatKit::Contact{.striker = hero, .struck = bag, .strike = 0, .body = 0, .from = Dir::Up, .payload = 0}));
}

TEST_F(SceneFights, AStopFreezesBothActorsFromTheNextTickForItsLength) {
    start();
    const Id hero = spawn(walker(Team::Hero, Team::Enemy), kRing, {40, 40});
    const Id bag = spawn(walker(Team::Enemy, Team::Hero), kRing, {40, 58});
    scene().follow(hero);
    (void)tick();
    (void)tick({.hook = true});
    (void)tick();
    ASSERT_EQ(fighters().contacts().size(), 1u);   // tick 1 of the hook, its first active tick
    EXPECT_FALSE(scene().actor(hero).frozen());

    std::vector<bool> heroFrozen;
    std::vector<bool> bagFrozen;
    std::vector<int> bagYs;
    for (int n = 0; n < 7; ++n) {
        (void)tick();
        heroFrozen.push_back(scene().actor(hero).frozen());
        bagFrozen.push_back(scene().actor(bag).frozen());
        bagYs.push_back(actors().position(bag).y);
    }
    EXPECT_EQ(heroFrozen, (std::vector<bool>{true, true, true, true, false, false, false}));
    EXPECT_EQ(bagFrozen, (std::vector<bool>{true, true, true, true, false, false, false}));
    // Held through the stop, then knocked away: 12 pixels over 8 ticks, 1, 2, 1, …
    EXPECT_EQ(bagYs, (std::vector<int>{58, 58, 58, 58, 59, 61, 62}));
}

TEST_F(SceneFights, AFighterFrozenOffScreenHoldsItsMove) {
    start();
    const Id boxer = spawn(walker(Team::Enemy, Team::Hero), kRing, {40, 40}, WorldKit::AwakeWhen::OnScreen);
    (void)tick();
    ASSERT_TRUE(fighters().begin(boxer, "hook"));
    (void)tick();
    (void)tick();
    EXPECT_EQ(fighters().active(boxer)->tick, 1);

    scene().camera() = WorldKit::Camera{kYard.layout, kYard.area};   // following() is kNoId: the camera stays here
    for (int n = 0; n < 5; ++n) {
        (void)tick();
        EXPECT_TRUE(scene().actor(boxer).frozen());
        EXPECT_EQ(fighters().active(boxer)->tick, 1) << n;
    }

    scene().camera() = WorldKit::Camera{kRing.layout, kRing.area};
    std::vector<int> moveTicks;
    for (int n = 0; n < 3; ++n) {
        (void)tick();
        moveTicks.push_back(fighters().active(boxer)->tick);
    }
    EXPECT_EQ(moveTicks, (std::vector<int>{2, 3, 4}));
}

TEST_F(SceneFights, AFighterSpawnedByAScriptFightsFromItsNextTick) {
    start();
    const Id hero = spawn(walker(Team::Hero, Team::Enemy), kRing, {40, 40});
    spawn(Actor{.slot = "actors", .box = kFrame, .scripts = {&kDrop}}, kRing, {40, 40});
    scene().follow(hero);

    std::size_t was = actors().size();
    int spawnedOn = -1;
    for (int n = 0; n < 5 && spawnedOn < 0; ++n) {
        (void)tick();
        if (actors().size() > was) {
            spawnedOn = n;
        }
    }
    ASSERT_GE(spawnedOn, 0);
    const Id spikes = actors().ids().back();
    EXPECT_FALSE(fighters().has(spikes));
    EXPECT_TRUE(fighters().contacts().empty());

    (void)tick();
    EXPECT_TRUE(fighters().has(spikes));
    ASSERT_EQ(fighters().contacts().size(), 1u);
    EXPECT_EQ(fighters().contacts()[0].striker, spikes);
    EXPECT_EQ(fighters().contacts()[0].struck, hero);
    EXPECT_EQ(scene().actor(spikes).awakeWhen(), WorldKit::AwakeWhen::Always);   // the scene's defaults
}

TEST_F(SceneFights, AScrollHoldsAKnockbackAndItCarriesOnAfter) {
    start();
    const Id hero = spawn(walker(Team::Hero, Team::Enemy), kRing, {142, 56});
    const Id bag = spawn(walker(Team::Enemy, Team::Hero), kRing, {124, 56});
    scene().follow(hero);
    (void)tick();
    face(hero, Dir::Left);
    (void)tick({.shove = true});   // out at once: it lands this tick
    ASSERT_EQ(fighters().contacts().size(), 1u);
    const int struckAt = actors().position(bag).x;

    actors().set(hero, Heading, Dir::Right);
    std::vector<int> heldXs;
    int scrolls = 0;
    int knockedBeforeScroll = 0;
    for (int n = 0; n < 80; ++n) {
        const int before = actors().position(bag).x;
        const bool scrolling = scene().camera().transitioning();   // a tick that begins in a scroll is held
        (void)tick();
        if (scrolling) {
            ++scrolls;
            heldXs.push_back(actors().position(bag).x);
            EXPECT_EQ(actors().position(bag).x, before) << n;   // the bag holds while the scroll runs
        } else if (scrolls == 0) {
            knockedBeforeScroll = struckAt - actors().position(bag).x;
        }
    }
    EXPECT_GT(scrolls, 0);
    EXPECT_GT(knockedBeforeScroll, 0);
    EXPECT_LT(knockedBeforeScroll, 16);              // the scroll began mid-knockback
    EXPECT_EQ(actors().position(bag).x, struckAt - 16);   // and the knockback finished after it
    EXPECT_EQ(actors().place(hero), kYard);
    EXPECT_EQ(actors().place(bag), kRing);
}

TEST_F(SceneFights, TheFollowedActorKnockedThroughADoorIsCarriedAsAWalkCarriesIt) {
    struct Seen {
        Place place;
        Vec2i at;
        Vec2i camera;

        bool operator==(const Seen&) const = default;
    };
    constexpr Vec2i kHeroStart{.x = 140, .y = 56};

    // Knocked: a puncher on the hero's left shoves it 16 pixels over 16 ticks, a pixel a tick, through the
    // east door.
    start();
    const Id hero = spawn(walker(Team::Hero, Team::Enemy), kRing, kHeroStart);
    const Id puncher = spawn(walker(Team::Enemy, Team::Hero), kRing, {122, 56});
    scene().follow(hero);
    (void)tick();
    face(puncher, Dir::Right);
    ASSERT_TRUE(fighters().begin(puncher, "shove"));
    (void)tick();
    ASSERT_EQ(fighters().contacts().size(), 1u);
    ASSERT_EQ(actors().position(hero), kHeroStart);
    std::vector<Seen> knocked;
    for (int n = 0; n < 60; ++n) {
        (void)tick();
        knocked.push_back({actors().place(hero), actors().position(hero), scene().camera().position()});
    }
    // Knocked out of the ring and carried into the yard.
    EXPECT_EQ(knocked.back().place, kYard);

    // Walked: the same hero from the same place, a pixel a tick to the right for the same 16 ticks.
    start();
    const Id walkerId = spawn(walker(Team::Hero, Team::Enemy), kRing, kHeroStart);
    scene().follow(walkerId);
    (void)tick();
    std::vector<Seen> walked;
    int walkedTicks = 0;
    for (int n = 0; n < 60; ++n) {
        const bool scrolling = scene().camera().transitioning();
        actors().set(walkerId, Heading, walkedTicks < 16 ? Dir::Right : Dir::None);
        (void)tick();
        if (!scrolling) {
            ++walkedTicks;
        }
        walked.push_back({actors().place(walkerId), actors().position(walkerId), scene().camera().position()});
    }
    EXPECT_EQ(knocked, walked);
}

TEST_F(SceneFights, ACopiedSceneFightsOnAlone) {
    start();
    const Id hero = spawn(walker(Team::Hero, Team::Enemy), kRing, {40, 40});
    const Id bag = spawn(walker(Team::Enemy, Team::Hero), kRing, {40, 58});
    scene().follow(hero);
    (void)tick();
    (void)tick({.hook = true});

    State copy = *state;
    (void)tick();   // the original lands the hook
    ASSERT_EQ(fighters().contacts().size(), 1u);
    EXPECT_FALSE(copy.scene.fighters().stopped(hero));   // the copy has yet to land it
    EXPECT_EQ(copy.scene.fighters().active(hero)->tick, 0);

    for (int n = 0; n < 8; ++n) {
        (void)tick();
    }
    (void)copy.scene.tick(Input{}, copy);
    ASSERT_EQ(copy.scene.fighters().contacts().size(), 1u);
    for (int n = 0; n < 8; ++n) {
        (void)copy.scene.tick(Input{}, copy);
    }
    EXPECT_EQ(copy.scene.actors().position(bag), actors().position(bag));
    EXPECT_EQ(copy.scene.fighters().active(hero), fighters().active(hero));
    EXPECT_NE(copy.scene.actors().position(bag).y, 58);   // knocked in the copy too
}

}  // namespace
