// ActorKit's parts, push, and raise. A part is a value of any type an actor carries, read back by type
// with Actors::part. A push moves an actor by a vector in its next walk, in place of its drive, against
// what is solid to it, with its facing kept. A raise sets a trigger off on an actor, starting its scripts
// of that kind in the next tick's triggers step. The world is one walled room built in code, the walkers
// are TopDownMovement's and a mover of the test's own, and the tests run headless.

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <functional>
#include <stdexcept>
#include <string>
#include <vector>

#include "retropp/animation.h"
#include "retropp/engine_config.h"
#include "retropp/geometry.h"
#include "retropp/input_actions.h"
#include "retropp/palette.h"
#include "retropp/tilemap.h"
#include "retropp/timing.h"

#include "ScriptKit/command.h"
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
#include "ActorKit/triggers.h"

namespace {

using ActorKit::Actor;
using ActorKit::Id;
using retropp::Dir;
using retropp::IntRect;
using retropp::Vec2i;
using ScriptKit::wait;
using WorldKit::Place;

retropp::EngineConfig configAt60() {
    retropp::EngineConfig config;
    config.timing = retropp::TimingProfile{.tickPeriodNs = retropp::TickPeriodNs::Hz60};
    return config;
}
const retropp::EngineConfig kConfig = configAt60();

// ── The world: one walled room ─────────────────────────────────────────────────────────────────────

enum class Cell : std::uint16_t { Wall = 0, Open = 1 };

constexpr int kCell = 8;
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

WorldKit::World worldOver(const retropp::IndexGrid& map) {
    return WorldKit::World{.layouts = {WorldKit::Layout{
        .name = "keep",
        .areas = {WorldKit::Area{.name = "court",
                                 .layers = {{.name = "ground", .tiles = &map,
                                             .art = retropp::TileCatalog{.entries = {
                                                 {.id = 0, .sheet = retropp::AtlasId{7}, .slot = 1, .palette = retropp::PaletteId{4}},
                                                 {.id = 1, .sheet = retropp::AtlasId{7}, .slot = 0, .palette = retropp::PaletteId{4}},
                                             }}}},
                                 .actorSlots = {{.name = "actors", .z = 5}},
                                 .collision = &map}},
        .cellSize = kCell,
        .open = Cell::Open,
        .view = kView,
    }}};
}

constexpr Place kCourt{.layout = 0, .area = 0};

// ── A mover of the test's own, with a walk alone ───────────────────────────────────────────────────

struct Way {
    bool up = false;
    bool down = false;
    bool left = false;
    bool right = false;
};

struct SliderConfig {
    IntRect collision{.x = 0, .y = 0, .width = 8, .height = 8};
    retropp::AnimationFrame frame{};
};

struct SliderShape {
    IntRect box;
    [[nodiscard]] IntRect bounds() const { return box; }
};

// Moves a pixel a tick on each axis of its heading, stopping where its box would meet a solid.
class Slider {
public:
    explicit Slider(Vec2i& at) : at_(&at) {}
    void bind(Vec2i& at) { at_ = &at; }

    template <class Solids>
    void walk(const SliderConfig& config, Way way, const Solids& solids) {
        const int dx = (way.right ? 1 : 0) - (way.left ? 1 : 0);
        const int dy = (way.down ? 1 : 0) - (way.up ? 1 : 0);
        for (const Vec2i unit : {Vec2i{.x = dx, .y = 0}, Vec2i{.x = 0, .y = dy}}) {
            const IntRect next{.x = at_->x + unit.x + config.collision.x, .y = at_->y + unit.y + config.collision.y,
                               .width = config.collision.width, .height = config.collision.height};
            if ((unit.x != 0 || unit.y != 0) && !solids.solidBox(next)) {
                at_->x += unit.x;
                at_->y += unit.y;
            }
        }
    }

    [[nodiscard]] Dir facing() const { return Dir::Down; }
    [[nodiscard]] SliderShape collision(const SliderConfig& config) const {
        return {{.x = at_->x + config.collision.x, .y = at_->y + config.collision.y,
                 .width = config.collision.width, .height = config.collision.height}};
    }
    [[nodiscard]] const retropp::AnimationFrame& frame(const SliderConfig& config) const { return config.frame; }

private:
    Vec2i* at_;
};

// ── The game's names ───────────────────────────────────────────────────────────────────────────────

struct Input {
    Way way;
};

enum class Game : std::uint8_t { Startled, Ignored };
constexpr ScriptKit::Trigger Startled{Game::Startled};   // the game's own trigger, set off by raise alone
constexpr ScriptKit::Trigger Ignored{Game::Ignored};     // a trigger the scripts leave unused

const ScriptKit::Value<Dir> Heading;    // a walker's own: where it heads
const ScriptKit::Value<int> FromLeft;   // a startled actor's own counts, one per script
const ScriptKit::Value<int> FromRight;
const ScriptKit::Value<int> FromAny;
const ScriptKit::Value<int> Count;      // an actor's own count of what its scripts did
const ScriptKit::Value<bool> Armed;     // an actor's own: its script's `when`

const ScriptKit::Command Alarm{"alarm"};   // the game's command: its handler pushes and raises the target

struct State {
    ActorKit::Actors actors{kConfig};
    WorldKit::Camera camera{kCourt.layout, kCourt.area};
    Id target = ActorKit::kNoId;   // the actor the alarm pushes and startles
};

const ActorKit::Handlers<State> kHandlers{
    {Alarm,
     [](State& state, Id, const ScriptKit::Arguments&) {
         state.actors.push(state.target, {3, 0});
         state.actors.raise(state.target, Startled, ActorKit::Right);
     }},
};

std::string thrown(const std::function<void()>& run) {
    try {
        run();
    } catch (const std::exception& error) {
        return error.what();
    }
    return {};
}

// TopDownMovement's walker, 8 × 8, a pixel a tick.
TopDownMovement::WalkerConfig walkerConfig() {
    return {.speed = 1, .collision = IntRect{.x = 0, .y = 0, .width = 8, .height = 8}};
}

// A walker steered by its own Heading, which starts at `heading`.
Actor walker(Dir heading = Dir::None) {
    return {.slot = "actors",
            .ownValues = {{Heading, heading}},
            .mover = ActorKit::movedBy<TopDownMovement::Walker>(walkerConfig(), Heading)};
}

// An 8 × 8 actor with an empty mover, solid as handed.
Actor block(bool solid = false, ActorKit::Scripts scripts = {}, ActorKit::OwnValues own = {}) {
    return {.slot = "actors", .box = {.x = 0, .y = 0, .width = 8, .height = 8}, .solid = solid,
            .ownValues = std::move(own), .scripts = std::move(scripts)};
}

class PartsPushRaise : public ::testing::Test {
protected:
    retropp::IndexGrid map = room(20, 16);
    WorldKit::World world = worldOver(map);
    State state;
    ActorKit::Config config{.world = &world, .handlers = &kHandlers};

    void SetUp() override { WorldKit::validate(world); }

    void tick(const Input& input = {}) { ActorKit::tick(state.actors, config, state.camera, input, state); }

    void ticks(int count, const Input& input = {}) {
        for (int n = 0; n < count; ++n) {
            tick(input);
        }
    }
};

// ── Parts ──────────────────────────────────────────────────────────────────────────────────────────

struct Reach {
    int pixels = 0;
};

struct Banner {
    std::string text;
};

TEST_F(PartsPushRaise, APartIsReadBackByTypeTheFirstOfATypeAndATypeTheActorLacksIsNull) {
    const Id knight = state.actors.spawn(Actor{.parts = {Reach{.pixels = 12}, Banner{.text = "red"}, Reach{.pixels = 4}}},
                                         kCourt, {40, 40});
    const Id post = state.actors.spawn(block(), kCourt, {80, 40});

    ASSERT_NE(state.actors.part<Reach>(knight), nullptr);
    EXPECT_EQ(state.actors.part<Reach>(knight)->pixels, 12);
    ASSERT_NE(state.actors.part<Banner>(knight), nullptr);
    EXPECT_EQ(state.actors.part<Banner>(knight)->text, "red");
    EXPECT_EQ(state.actors.part<int>(knight), nullptr);
    EXPECT_EQ(state.actors.part<Reach>(post), nullptr);
    EXPECT_NE(thrown([&] { (void)state.actors.part<Reach>(99); }).find("99"), std::string::npos);
    EXPECT_THROW((void)state.actors.part<Reach>(99), std::out_of_range);
}

TEST_F(PartsPushRaise, EveryActorFromOneValueAndACopiedSetReadTheOnePart) {
    const Actor knight{.parts = {Reach{.pixels = 12}}};
    const Id first = state.actors.spawn(knight, kCourt, {40, 40});
    const Id second = state.actors.spawn(knight, kCourt, {80, 40});
    EXPECT_EQ(state.actors.part<Reach>(first), state.actors.part<Reach>(second));

    const ActorKit::Actors copy = state.actors;
    EXPECT_EQ(copy.part<Reach>(first), state.actors.part<Reach>(first));
    EXPECT_EQ(copy.part<Reach>(first)->pixels, 12);
}

// ── Push ───────────────────────────────────────────────────────────────────────────────────────────

TEST_F(PartsPushRaise, APushMovesAWalkerInItsNextWalkAndStopsItAtTheWall) {
    const Id hen = state.actors.spawn(walker(), kCourt, {12, 40});
    state.actors.push(hen, {-10, 3});
    EXPECT_EQ(state.actors.position(hen), (Vec2i{12, 40}));   // it stays put until the walk
    tick();
    EXPECT_EQ(state.actors.position(hen), (Vec2i{8, 43}));   // the left wall covers pixels 0–7
    tick();
    EXPECT_EQ(state.actors.position(hen), (Vec2i{8, 43}));   // the push is used up
}

TEST_F(PartsPushRaise, APushStopsAgainstAnotherSolidActor) {
    state.actors.spawn(block(true), kCourt, {40, 40});
    const Id hen = state.actors.spawn(walker(), kCourt, {20, 40});
    state.actors.push(hen, {30, 0});
    tick();
    EXPECT_EQ(state.actors.position(hen), (Vec2i{32, 40}));   // its right edge against the block
}

TEST_F(PartsPushRaise, APushTakesThePlaceOfTheDriveForOneWalkAndKeepsTheFacing) {
    const Id hen = state.actors.spawn(walker(Dir::Left), kCourt, {40, 40});
    tick();
    EXPECT_EQ(state.actors.position(hen), (Vec2i{39, 40}));
    EXPECT_EQ(state.actors.facing(hen), Dir::Left);

    state.actors.push(hen, {3, 0});
    tick();
    EXPECT_EQ(state.actors.position(hen), (Vec2i{42, 40}));
    EXPECT_EQ(state.actors.facing(hen), Dir::Left);

    tick();
    EXPECT_EQ(state.actors.position(hen), (Vec2i{41, 40}));   // walked by its drive again
}

TEST_F(PartsPushRaise, APushOfNothingStandsTheActorAndASecondPushBeforeTheWalkReplacesTheFirst) {
    const Id hen = state.actors.spawn(walker(Dir::Right), kCourt, {40, 40});
    for (int n = 0; n < 5; ++n) {
        state.actors.push(hen, {0, 0});
        tick();
    }
    EXPECT_EQ(state.actors.position(hen), (Vec2i{40, 40}));
    EXPECT_EQ(state.actors.facing(hen), Dir::Down);   // as spawned: a push keeps the facing

    state.actors.push(hen, {5, 0});
    state.actors.push(hen, {-2, 0});
    tick();
    EXPECT_EQ(state.actors.position(hen), (Vec2i{38, 40}));
}

TEST_F(PartsPushRaise, AFrozenActorsPushWaitsForItsFirstWalkAwake) {
    const Id hen = state.actors.spawn(walker(), kCourt, {40, 40});
    state.actors.freeze(hen);
    state.actors.push(hen, {4, 0});
    ticks(3);
    EXPECT_EQ(state.actors.position(hen), (Vec2i{40, 40}));
    state.actors.wake(hen);
    tick();
    EXPECT_EQ(state.actors.position(hen), (Vec2i{44, 40}));
}

TEST_F(PartsPushRaise, PushingAnActorWhoseMoverHasNoPushThrowsNamingTheActor) {
    const Id slider = state.actors.spawn(Actor{.slot = "actors", .mover = ActorKit::movedBy<Slider>(SliderConfig{}, &Input::way)},
                                         kCourt, {40, 40});
    const std::string message = thrown([&] { state.actors.push(slider, {2, 0}); });
    EXPECT_NE(message.find("actor " + std::to_string(slider)), std::string::npos) << message;
    EXPECT_THROW(state.actors.push(slider, {2, 0}), std::logic_error);
    EXPECT_THROW(state.actors.push(99, {2, 0}), std::out_of_range);
}

TEST_F(PartsPushRaise, AnActorWithAnEmptyMoverIsPushedOutrightWallsIncluded) {
    const Id crate = state.actors.spawn(block(true), kCourt, {12, 40});
    state.actors.push(crate, {-10, 0});
    tick();
    EXPECT_EQ(state.actors.position(crate), (Vec2i{2, 40}));
}

// ── Raise ──────────────────────────────────────────────────────────────────────────────────────────

const ScriptKit::Script startledLeft{.name = "left", .on = Startled, .from = ActorKit::Left,
                                     .body = {set(FromLeft, FromLeft + 1)}};
const ScriptKit::Script startledRight{.name = "right", .on = Startled, .from = ActorKit::Right,
                                      .body = {set(FromRight, FromRight + 1)}};
const ScriptKit::Script startledAny{.name = "any", .on = Startled, .body = {set(FromAny, FromAny + 1)}};

Actor startledBlock() {
    return block(false, {&startledLeft, &startledRight, &startledAny}, {{FromLeft, 0}, {FromRight, 0}, {FromAny, 0}});
}

TEST_F(PartsPushRaise, ARaiseStartsTheScriptsOfItsKindOnTheNextTickByTheirFromOnTheActorsFirstTick) {
    const Id hen = state.actors.spawn(startledBlock(), kCourt, {40, 40});
    state.actors.raise(hen, Startled, ActorKit::Left);
    EXPECT_TRUE(state.actors.processor(hen).idle());
    tick();   // the scripts start, and ask for their sets
    EXPECT_TRUE(state.actors.processor(hen).requests().size() == 2);
    EXPECT_EQ(state.actors.get(hen, FromLeft), 0);
    tick();   // the sets are written
    EXPECT_EQ(state.actors.get(hen, FromLeft), 1);
    EXPECT_EQ(state.actors.get(hen, FromRight), 0);
    EXPECT_EQ(state.actors.get(hen, FromAny), 1);
    ticks(10);
    EXPECT_EQ(state.actors.get(hen, FromLeft), 1);   // a raise sets its trigger off once
}

const ScriptKit::Script startledWhenArmed{.name = "armed", .on = Startled, .when = Armed,
                                          .body = {set(Count, Count + 1), wait(10)}};

TEST_F(PartsPushRaise, ARaiseStartsNothingWhileWhenIsFalseAndLeavesARunningScriptAsItIs) {
    const Id hen = state.actors.spawn(block(false, {&startledWhenArmed}, {{Count, 0}, {Armed, false}}), kCourt, {40, 40});
    state.actors.raise(hen, Startled);
    ticks(3);
    EXPECT_EQ(state.actors.get(hen, Count), 0);

    state.actors.set(hen, Armed, true);
    state.actors.raise(hen, Startled);
    tick();
    state.actors.raise(hen, Startled);
    state.actors.raise(hen, Startled, ActorKit::Above);
    ticks(5);
    EXPECT_EQ(state.actors.get(hen, Count), 1);
    ticks(20);
    EXPECT_EQ(state.actors.get(hen, Count), 1);
}

TEST_F(PartsPushRaise, AFrozenActorsRaiseWaitsForItsFirstTickAwake) {
    const Id hen = state.actors.spawn(startledBlock(), kCourt, {40, 40});
    tick();
    state.actors.freeze(hen);
    state.actors.raise(hen, Startled, ActorKit::Right);
    ticks(5);
    EXPECT_EQ(state.actors.get(hen, FromRight), 0);
    state.actors.wake(hen);
    ticks(2);
    EXPECT_EQ(state.actors.get(hen, FromRight), 1);
}

const ScriptKit::Script quiet{.name = "quiet", .body = {set(Count, Count + 1)}};

TEST_F(PartsPushRaise, ATriggerNoScriptIsOnAndTheDefaultTriggerStartNothing) {
    const Id hen = state.actors.spawn(block(false, {&startledAny, &quiet}, {{FromAny, 0}, {Count, 0}}), kCourt, {40, 40});
    state.actors.raise(hen, Ignored);
    state.actors.raise(hen, ScriptKit::Trigger{});
    ticks(3);
    EXPECT_EQ(state.actors.get(hen, FromAny), 0);
    EXPECT_EQ(state.actors.get(hen, Count), 0);   // the script with an empty `on` stays off
}

const ScriptKit::Script touched{.name = "touched", .on = ActorKit::Touch, .body = {set(Count, Count + 1)}};

TEST_F(PartsPushRaise, ActorKitsOwnTouchRaisedByHandStartsTheTouchScriptsWithNothingTouching) {
    const Id plate = state.actors.spawn(block(false, {&touched}, {{Count, 0}}), kCourt, {40, 40});
    state.actors.raise(plate, ActorKit::Touch);
    ticks(2);
    EXPECT_EQ(state.actors.get(plate, Count), 1);
}

const ScriptKit::Script sounding{.name = "sounding", .on = ActorKit::Enter, .body = {Alarm()}};
const ScriptKit::Script startledSlowly{.name = "slowly", .on = Startled, .from = ActorKit::Right,
                                       .body = {wait(5), set(Count, Count + 1)}};

TEST_F(PartsPushRaise, FromAHandlerAPushMovesTheActorAndARaiseStartsItsScriptsInThatSameTick) {
    state.actors.spawn(block(false, {&sounding}), kCourt, {80, 40});
    state.target = state.actors.spawn(
        Actor{.slot = "actors", .ownValues = {{Heading, Dir::None}, {Count, 0}}, .scripts = {&startledSlowly},
              .mover = ActorKit::movedBy<TopDownMovement::Walker>(walkerConfig(), Heading)},
        kCourt, {40, 40});
    tick();   // the alarm's script starts on entering, and asks for the alarm
    EXPECT_EQ(state.actors.position(state.target), (Vec2i{40, 40}));
    EXPECT_FALSE(state.actors.processor(state.target).running(startledSlowly));
    tick();   // the handler pushes and raises; the walk and the triggers of this same tick take them
    EXPECT_EQ(state.actors.position(state.target), (Vec2i{43, 40}));
    EXPECT_TRUE(state.actors.processor(state.target).running(startledSlowly));
}

}  // namespace
