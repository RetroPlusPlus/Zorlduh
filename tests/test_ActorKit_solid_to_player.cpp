// ActorKit's solidToPlayer: whether an actor's own walk stops against its set's player. True, the default,
// stops it there as against any solid actor; false lets it walk through the player, while the player still
// stops against it if it is solid. It is an expression over the actor's values, worked out each tick, read
// through the game's bindings, and the same in a copy of the set. The world is built in code, the actors
// are moved by a mover of the test's own, and the tests run headless.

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

#include "ScriptKit/bindings.h"
#include "ScriptKit/expression.h"
#include "ScriptKit/value.h"

#include "CameraKit/camera.h"

#include "WorldKit/area.h"
#include "WorldKit/camera.h"

#include "ActorKit/actor.h"
#include "ActorKit/actors.h"
#include "ActorKit/config.h"
#include "ActorKit/mover.h"
#include "ActorKit/tick.h"
#include "ActorKit/values.h"

namespace {

using ActorKit::Actor;
using ActorKit::Id;
using retropp::Dir;
using retropp::IntRect;
using retropp::Vec2i;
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

// ── A mover of the test's own ──────────────────────────────────────────────────────────────────────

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
            if (unit.x == 0 && unit.y == 0) {
                continue;
            }
            const IntRect next{.x = at_->x + unit.x + config.collision.x, .y = at_->y + unit.y + config.collision.y,
                               .width = config.collision.width, .height = config.collision.height};
            if (!solids.solidBox(next)) {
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

const ScriptKit::Value<Dir> Heading;   // each walker's own: where it heads
const ScriptKit::Value<bool> Ghost;    // a walker's own: it walks through the player while this holds
const ScriptKit::Value<bool> Haunted;  // the game's: bound to State::haunted
const ScriptKit::Value<bool> Stray;    // a value the bindings leave out

struct State {
    ActorKit::Actors actors{kConfig};
    WorldKit::Camera camera{kCourt.layout, kCourt.area};
    bool haunted = false;
};

const ScriptKit::Bindings<State> kBindings{{Haunted, &State::haunted}};

std::string thrown(const std::function<void()>& run) {
    try {
        run();
    } catch (const std::exception& error) {
        return error.what();
    }
    return {};
}

// The player: solid, 8 × 8, steered by the input.
Actor hero() {
    return {.slot = "actors", .solid = true, .mover = ActorKit::movedBy<Slider>(SliderConfig{}, &Input::way)};
}

// A walker, 8 × 8, steered by its own Heading, with the solidity and the solidToPlayer it is handed.
Actor walker(ScriptKit::Expr<bool> solid, ScriptKit::Expr<bool> solidToPlayer, ActorKit::OwnValues extra = {}) {
    ActorKit::OwnValues own{{Heading, Dir::Left}};
    own.insert(own.end(), extra.begin(), extra.end());
    return {.slot = "actors",
            .solid = std::move(solid),
            .solidToPlayer = std::move(solidToPlayer),
            .ownValues = std::move(own),
            .mover = ActorKit::movedBy<Slider>(SliderConfig{}, Heading)};
}

// A solid 8 × 8 block with an empty mover.
Actor block() { return {.slot = "actors", .box = {.x = 0, .y = 0, .width = 8, .height = 8}, .solid = true}; }

class SolidToPlayer : public ::testing::Test {
protected:
    retropp::IndexGrid map = room(20, 16);
    WorldKit::World world = worldOver(map);
    State state;
    ActorKit::Config config{.world = &world, .bindings = &kBindings};
    Id player = ActorKit::kNoId;

    void SetUp() override {
        WorldKit::validate(world);
        player = state.actors.spawn(hero(), kCourt, {60, 40});
        state.actors.player(player);
    }

    void ticks(int count, const Input& input = {}) {
        for (int n = 0; n < count; ++n) {
            ActorKit::tick(state.actors, config, state.camera, input, state);
        }
    }
};

TEST_F(SolidToPlayer, ItIsTrueByDefaultSoAWalkerStopsAgainstThePlayer) {
    EXPECT_TRUE(ScriptKit::evaluate(Actor{}.solidToPlayer, ScriptKit::Values{}));
    const Id ghost = state.actors.spawn(walker(false, true), kCourt, {80, 40});
    ticks(30);
    EXPECT_EQ(state.actors.position(ghost), (Vec2i{68, 40}));   // its left edge against the player's right
}

TEST_F(SolidToPlayer, FalseLetsAWalkerWalkThroughThePlayer) {
    const Id ghost = state.actors.spawn(walker(false, false), kCourt, {80, 40});
    ticks(30);
    EXPECT_EQ(state.actors.position(ghost), (Vec2i{50, 40}));
}

TEST_F(SolidToPlayer, ThePlayerStillStopsAgainstASolidActorThatWalksThroughIt) {
    const Id hen = state.actors.spawn(walker(true, false), kCourt, {80, 40});
    state.actors.set(hen, Heading, Dir::None);
    ticks(30, Input{.way = {.right = true}});
    EXPECT_EQ(state.actors.position(player), (Vec2i{72, 40}));   // the player's right edge against the hen
    EXPECT_EQ(state.actors.position(hen), (Vec2i{80, 40}));
}

TEST_F(SolidToPlayer, AnyOtherSolidActorStillStopsTheWalker) {
    state.actors.moveTo(player, kCourt, {60, 80});   // out of the way
    state.actors.spawn(block(), kCourt, {60, 40});
    const Id ghost = state.actors.spawn(walker(false, false), kCourt, {80, 40});
    ticks(30);
    EXPECT_EQ(state.actors.position(ghost), (Vec2i{68, 40}));
}

TEST_F(SolidToPlayer, AnExpressionOverTheActorsOwnValueIsWorkedOutEachTick) {
    const Id ghost = state.actors.spawn(walker(false, !Ghost, {{Ghost, false}}), kCourt, {80, 40});
    ticks(30);
    EXPECT_EQ(state.actors.position(ghost), (Vec2i{68, 40}));
    state.actors.set(ghost, Ghost, true);
    ticks(30);
    EXPECT_EQ(state.actors.position(ghost), (Vec2i{38, 40}));
}

TEST_F(SolidToPlayer, AGameValueItReadsGoesThroughTheBindingsAndAnUnboundOneThrowsNamingIt) {
    const Id ghost = state.actors.spawn(walker(false, !Haunted), kCourt, {80, 40});
    ticks(30);
    EXPECT_EQ(state.actors.position(ghost), (Vec2i{68, 40}));
    state.haunted = true;
    ticks(30);
    EXPECT_EQ(state.actors.position(ghost), (Vec2i{38, 40}));

    const Id stray = state.actors.spawn(walker(false, Stray), kCourt, {80, 80});
    const std::string message = thrown([&] { ticks(1); });
    EXPECT_NE(message.find("actor " + std::to_string(stray)), std::string::npos) << message;
    EXPECT_NE(message.find(std::to_string(Stray.id())), std::string::npos) << message;
}

TEST_F(SolidToPlayer, ACopyOfTheSetWalksThroughThePlayerAsTheOriginalDoes) {
    const Id ghost = state.actors.spawn(walker(false, false), kCourt, {80, 40});
    ticks(1);
    State copy = state;
    for (int n = 0; n < 30; ++n) {
        ActorKit::tick(copy.actors, config, copy.camera, Input{}, copy);
    }
    EXPECT_EQ(copy.actors.position(ghost), (Vec2i{49, 40}));
    EXPECT_EQ(state.actors.position(ghost), (Vec2i{79, 40}));
}

}  // namespace
