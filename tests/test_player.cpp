// The hero the player moves: its walker config, where it starts, walking the real world map through the
// tick, the depths it is drawn at among the world's layers, the controls read into Input, and its sprite
// in the scene's layers. The walk animations and the sprite use the game's real assets, loaded through a
// renderer on a GPU device.

#include <gtest/gtest.h>

#include <SDL3/SDL.h>

#include <chrono>
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <variant>

#include "retropp/animation.h"
#include "retropp/clock.h"
#include "retropp/draw_state.h"
#include "retropp/engine_config.h"
#include "retropp/geometry.h"
#include "retropp/image.h"
#include "retropp/input.h"
#include "retropp/input_actions.h"
#include "retropp/renderer.h"
#include "retropp/run_loop.h"
#include "retropp/timing.h"

#include "assets/assets.h"
#include "config/config.h"
#include "game/areas.h"
#include "game/player.h"
#include "game/sim.h"
#include "input/input.h"
#include "TopDownMovement/walker.h"
#include "WorldKit/area.h"
#include "WorldKit/scene.h"
#include "WorldKit/world_layers.h"
#include "render/layers.h"
#include "render/layout.h"

#include "gate_sheets.h"

namespace {

using retropp::Dir;
using retropp::Vec2i;

constexpr retropp::TimingProfile kHz60{.tickPeriodNs = retropp::TickPeriodNs::Hz60};

// The real maps, with the sheets and palettes as handles the test makes up. The config's world points
// at the maps, so the assets outlive it.
zorlduh::Assets headlessAssets() {
    zorlduh::Assets assets;
    assets.terrain = retropp::AtlasManifest{
        .atlasId = retropp::AtlasId{7},
        .slots = retropp::sliceLayout({.width = 56, .height = 8}, {.width = 8, .height = 8},
                                      retropp::ContentKind::Tileset, retropp::ReadOrder::LeftRightThenDown),
        .kind = retropp::ContentKind::Tileset,
    };
    assets.forest = retropp::AtlasManifest{
        .atlasId = retropp::AtlasId{9},
        .slots = retropp::sliceLayout({.width = 32, .height = 8}, {.width = 8, .height = 8},
                                      retropp::ContentKind::Tileset, retropp::ReadOrder::LeftRightThenDown),
        .kind = retropp::ContentKind::Tileset,
    };
    assets.overlay = retropp::AtlasManifest{
        .atlasId = retropp::AtlasId{11},
        .slots = retropp::sliceLayout({.width = 32, .height = 8}, {.width = 8, .height = 8},
                                      retropp::ContentKind::Tileset, retropp::ReadOrder::LeftRightThenDown),
        .kind = retropp::ContentKind::Tileset,
    };
    zorlduh::OverworldMaps& overworld = assets.areas.overworld;
    overworld.meadow.tiles = retropp::loadMapPng("assets/maps/overworld/meadow/tiles.png");
    overworld.meadow.collision = retropp::loadMapPng("assets/maps/overworld/meadow/collision.png");
    overworld.meadowOverhang = retropp::loadMapPng("assets/maps/overworld/meadow/overhang.png");
    overworld.lake.tiles = retropp::loadMapPng("assets/maps/overworld/lake/tiles.png");
    overworld.lake.collision = retropp::loadMapPng("assets/maps/overworld/lake/collision.png");
    overworld.field.tiles = retropp::loadMapPng("assets/maps/overworld/field/tiles.png");
    overworld.field.collision = retropp::loadMapPng("assets/maps/overworld/field/collision.png");
    overworld.shrine.tiles = retropp::loadMapPng("assets/maps/overworld/shrine/tiles.png");
    overworld.shrine.collision = retropp::loadMapPng("assets/maps/overworld/shrine/collision.png");
    overworld.cave.tiles = retropp::loadMapPng("assets/maps/overworld/cave/tiles.png");
    overworld.cave.collision = retropp::loadMapPng("assets/maps/overworld/cave/collision.png");
    zorlduh::DungeonOneMaps& dungeon = assets.areas.dungeonOne;
    dungeon.entrance.tiles = retropp::loadMapPng("assets/maps/dungeon-one/entrance/tiles.png");
    dungeon.entrance.collision = retropp::loadMapPng("assets/maps/dungeon-one/entrance/collision.png");
    dungeon.hall.tiles = retropp::loadMapPng("assets/maps/dungeon-one/hall/tiles.png");
    dungeon.hall.collision = retropp::loadMapPng("assets/maps/dungeon-one/hall/collision.png");
    dungeon.westWing.tiles = retropp::loadMapPng("assets/maps/dungeon-one/west-wing/tiles.png");
    dungeon.westWing.collision = retropp::loadMapPng("assets/maps/dungeon-one/west-wing/collision.png");
    dungeon.eastWing.tiles = retropp::loadMapPng("assets/maps/dungeon-one/east-wing/tiles.png");
    dungeon.eastWing.collision = retropp::loadMapPng("assets/maps/dungeon-one/east-wing/collision.png");
    dungeon.treasury.tiles = retropp::loadMapPng("assets/maps/dungeon-one/treasury/tiles.png");
    dungeon.treasury.collision = retropp::loadMapPng("assets/maps/dungeon-one/treasury/collision.png");
    zorlduh::SeamlessForestMaps& forest = assets.areas.seamlessForest;
    forest.edge.tiles = retropp::loadMapPng("assets/maps/seamless-forest/edge/tiles.png");
    forest.edge.collision = retropp::loadMapPng("assets/maps/seamless-forest/edge/collision.png");
    forest.edgePath = retropp::loadMapPng("assets/maps/seamless-forest/edge/path.png");
    forest.glade.tiles = retropp::loadMapPng("assets/maps/seamless-forest/glade/tiles.png");
    forest.glade.collision = retropp::loadMapPng("assets/maps/seamless-forest/glade/collision.png");
    forest.gladeCanopy = retropp::loadMapPng("assets/maps/seamless-forest/glade/canopy.png");
    forest.thicket.tiles = retropp::loadMapPng("assets/maps/seamless-forest/thicket/tiles.png");
    forest.thicket.collision = retropp::loadMapPng("assets/maps/seamless-forest/thicket/collision.png");
    forest.bower.tiles = retropp::loadMapPng("assets/maps/seamless-forest/bower/tiles.png");
    forest.bower.collision = retropp::loadMapPng("assets/maps/seamless-forest/bower/collision.png");
    forest.hollow.tiles = retropp::loadMapPng("assets/maps/seamless-forest/hollow/tiles.png");
    forest.hollow.collision = retropp::loadMapPng("assets/maps/seamless-forest/hollow/collision.png");
    forest.brook.tiles = retropp::loadMapPng("assets/maps/seamless-forest/brook/tiles.png");
    forest.brook.collision = retropp::loadMapPng("assets/maps/seamless-forest/brook/collision.png");
    forest.clearing.tiles = retropp::loadMapPng("assets/maps/seamless-forest/clearing/tiles.png");
    forest.clearing.collision = retropp::loadMapPng("assets/maps/seamless-forest/clearing/collision.png");
    addGateSheets(assets);
    return assets;
}

// The game as main makes it: the game's engine config active, the view and the depths from the render
// side.
zorlduh::Config gameConfigOver(const zorlduh::Assets& assets) {
    retropp::EngineConfig::setActive(zorlduh::engineConfig());
    return zorlduh::gameConfig(assets, zorlduh::kView, zorlduh::kAreaDepths, zorlduh::kDialogBox, zorlduh::kMenuBoxes);
}

zorlduh::Config headlessConfig(const zorlduh::Assets& assets) {
    return gameConfigOver(assets);
}

zorlduh::GameState start(const zorlduh::Config& config) {
    return zorlduh::newGame(config);
}

TopDownMovement::DirectionalInput Hold(TopDownMovement::Directions held) {
    return TopDownMovement::DirectionalInput{.held = held, .pressed = held};
}

Vec2i heroAt(const zorlduh::GameState& state) {
    return state.scene.actors().position(state.hero);
}

// ── Where it starts and how it walks the world ───────────────────────────────────────────────

TEST(Player, StartsCenteredInTheMeadowClearOfEverySolidCell) {
    const zorlduh::Assets assets = headlessAssets();
    const zorlduh::Config config = headlessConfig(assets);
    const zorlduh::GameState state = start(config);
    EXPECT_EQ(zorlduh::kPlayerStart, (Vec2i{72, 56}));
    EXPECT_EQ(heroAt(state), zorlduh::kPlayerStart);
    EXPECT_EQ(state.scene.following(), state.hero);
    EXPECT_EQ(state.scene.camera().layout(), zorlduh::Layout::Overworld);
    EXPECT_EQ(state.scene.camera().area(), zorlduh::Area::Meadow);
    EXPECT_FALSE(config.player.collision.hits(state.scene.camera().solids(config.world), zorlduh::kPlayerStart));
}

TEST(Player, CollidesWithTheBottomHalfOfItsFrame) {
    const zorlduh::Assets assets = headlessAssets();
    const zorlduh::Config config = headlessConfig(assets);
    EXPECT_EQ(config.player.speed, 1);
    EXPECT_EQ(config.player.collision.bounds(), (retropp::IntRect{.x = 3, .y = 8, .width = 10, .height = 8}));
}

TEST(Player, TheTickWalksItUntilItsCollisionBoxMeetsTheWall) {
    const zorlduh::Assets assets = headlessAssets();
    const zorlduh::Config config = headlessConfig(assets);
    zorlduh::GameState state = start(config);
    for (int i = 0; i < 100; ++i) {
        zorlduh::tick(state, zorlduh::Input{.move = Hold({.left = true})}, config);
    }
    // The meadow's west wall is column 0, pixels 0–7; the box starts 3 px into the frame.
    EXPECT_EQ(heroAt(state), (Vec2i{5, 56}));
    EXPECT_EQ(state.scene.actors().facing(state.hero), Dir::Left);
    for (int i = 0; i < 100; ++i) {
        zorlduh::tick(state, zorlduh::Input{.move = Hold({.up = true})}, config);
    }
    // Its north wall is row 0; the box starts 8 px down the frame.
    EXPECT_EQ(heroAt(state), (Vec2i{5, 0}));
    EXPECT_TRUE(state.events.empty());
}

// The scene moves the hero where the camera says every tick, a move of zero while it walks inside its
// area; the walk goes on a pixel a tick. The frame it shows through those ticks is checked on a GPU device
// below, where the walk animations resolve.
TEST(Player, KeepsWalkingThroughTicksThatMoveItNowhereElse) {
    const zorlduh::Assets assets = headlessAssets();
    const zorlduh::Config config = headlessConfig(assets);
    zorlduh::GameState state = start(config);
    for (int i = 0; i < 12; ++i) {
        zorlduh::tick(state, zorlduh::Input{.move = Hold({.down = true})}, config);
    }
    EXPECT_EQ(heroAt(state), (Vec2i{72, 68}));
}

// ── Its depth among the world's layers ──────────────────────────────────────────────────────

// The depth table is the one the world is built at: the actors between what lies underfoot and what
// hangs overhead in every area, the underfoot actor slot between the underfoot layers and the actors, and
// the effects and the HUD over the world's top.
TEST(Player, IsDrawnAtTheActorsDepthInEveryAreaBetweenUnderfootAndOverhead) {
    EXPECT_LT(zorlduh::kGroundZ, zorlduh::kUnderfootZ);
    EXPECT_LT(zorlduh::kUnderfootZ, zorlduh::kUnderfootSlotZ);
    EXPECT_LT(zorlduh::kUnderfootSlotZ, zorlduh::kActorsZ);
    EXPECT_LT(zorlduh::kActorsZ, zorlduh::kOverheadZ);
    EXPECT_EQ(zorlduh::kAreaDepths.ground, zorlduh::kGroundZ);
    EXPECT_EQ(zorlduh::kAreaDepths.underfoot, zorlduh::kUnderfootZ);
    EXPECT_EQ(zorlduh::kAreaDepths.underfootSlot, zorlduh::kUnderfootSlotZ);
    EXPECT_EQ(zorlduh::kAreaDepths.actors, zorlduh::kActorsZ);
    EXPECT_EQ(zorlduh::kAreaDepths.overhead, zorlduh::kOverheadZ);

    const zorlduh::Assets assets = headlessAssets();
    const zorlduh::Config config = headlessConfig(assets);
    for (std::size_t l = 0; l < config.world.layouts.size(); ++l) {
        for (std::size_t a = 0; a < config.world.layouts[l].areas.size(); ++a) {
            const WorldKit::Place place{.layout = static_cast<int>(l), .area = static_cast<int>(a)};
            EXPECT_EQ(WorldKit::ActorZ(config.world, place, zorlduh::kActorSlot), zorlduh::kActorsZ) << l << ":" << a;
        }
    }
    // The overhead layer drawn at most at kOverheadZ × N + N − 1, N = the world's 17 areas.
    EXPECT_EQ(WorldKit::TopZ(config.world), zorlduh::kOverheadZ * 17 + 16);
    EXPECT_GT(zorlduh::EffectsZ(config.world), zorlduh::kOverheadZ);
    EXPECT_GT(zorlduh::HudZ(config.world), zorlduh::EffectsZ(config.world));
    EXPECT_GT(zorlduh::DialogZ(config.world), zorlduh::HudZ(config.world));
    EXPECT_GT(zorlduh::MenuZ(config.world), zorlduh::DialogZ(config.world));
}

// ── The controls ─────────────────────────────────────────────────────────────────────────────

class ManualClock final : public retropp::Clock {
public:
    [[nodiscard]] std::chrono::nanoseconds now() const noexcept override { return now_; }
    void advance(std::chrono::nanoseconds by) noexcept { now_ += by; }

private:
    std::chrono::nanoseconds now_{};
};

TEST(Controls, TheDirectionActionsMoveThePlayer) {
    ManualClock clock;
    retropp::RunLoop loop{clock, kHz60};
    std::optional<zorlduh::Input> read;
    loop.simTick([&](const retropp::InputState& input) { read = zorlduh::readInput(input); });
    loop.renderLoop([] {});
    loop.advance();

    retropp::InputSample sample;
    sample.players[0].held.set(retropp::actionId(zorlduh::Action::Down), true);
    sample.players[0].held.set(retropp::actionId(zorlduh::Action::Right), true);
    sample.players[0].held.set(retropp::actionId(zorlduh::Action::Attack), true);
    loop.setRawInput(sample);
    clock.advance(loop.tickPeriod());
    loop.advance();

    ASSERT_TRUE(read.has_value());
    EXPECT_EQ(read->move, (TopDownMovement::DirectionalInput{.held = {.down = true, .right = true},
                                                      .pressed = {.down = true, .right = true}}));
}

TEST(Controls, EveryActionIsBound) {
    const retropp::ActionMap map = zorlduh::actionMap();
    for (const zorlduh::Action action :
         {zorlduh::Action::Up, zorlduh::Action::Down, zorlduh::Action::Left, zorlduh::Action::Right,
          zorlduh::Action::Attack, zorlduh::Action::Interact, zorlduh::Action::Start}) {
        bool bound = false;
        for (const retropp::ActionBinding& row : map.rows()) {
            bound = bound || row.action == retropp::actionId(action);
        }
        EXPECT_TRUE(bound) << static_cast<int>(action);
    }
}

// ── The player's art and component (through a renderer on a GPU device) ──────────────────────

// Windows on ARM has no production-representative GPU backend in CI; its production path (D3D12 + DXIL)
// is covered by the Windows x64 job, so a missing device there is a skip. Everywhere else it fails.
#if defined(_WIN32) && (defined(_M_ARM64) || defined(__aarch64__))
inline constexpr bool kDeviceOptional = true;
#else
inline constexpr bool kDeviceOptional = false;
#endif

class PlayerOnDevice : public ::testing::Test {
protected:
    static inline SDL_GPUDevice* device_ = nullptr;
    static inline std::string error_;

    static void SetUpTestSuite() {
        if (!SDL_Init(SDL_INIT_VIDEO)) {
            error_ = std::string("SDL_Init failed: ") + SDL_GetError();
            return;
        }
        device_ = SDL_CreateGPUDevice(
            SDL_GPU_SHADERFORMAT_SPIRV | SDL_GPU_SHADERFORMAT_DXIL | SDL_GPU_SHADERFORMAT_METALLIB,
            /*debug_mode=*/false, /*name=*/nullptr);
        if (device_ == nullptr) {
            error_ = std::string("SDL_CreateGPUDevice failed: ") + SDL_GetError();
        }
    }

    static void TearDownTestSuite() {
        if (device_ != nullptr) {
            SDL_DestroyGPUDevice(device_);
            device_ = nullptr;
        }
        SDL_Quit();
    }

    void SetUp() override {
        if (device_ == nullptr) {
            if (kDeviceOptional) {
                GTEST_SKIP() << "Windows on ARM has no production-representative GPU backend in CI; the "
                                "Windows x64 job covers the D3D12 path. (" << error_ << ")";
            }
            FAIL() << "no GPU device: " << error_
                   << ". The player's art resolves through the renderer, which needs one.";
        }
    }
};

TEST_F(PlayerOnDevice, EachFacingWalksThroughItsOwnRowForEightTicksAFrame) {
    retropp::Renderer renderer{device_, nullptr};
    const zorlduh::Assets assets = zorlduh::loadAssets(renderer);
    const auto expectRow = [&](const retropp::Animation& walk, zorlduh::PlayerWalk row) {
        ASSERT_EQ(walk.count(), 2u);
        const std::size_t first = static_cast<std::size_t>(row) * 2;
        for (std::size_t i = 0; i < 2; ++i) {
            EXPECT_EQ(walk[i].sheet, assets.player.atlasId);
            EXPECT_EQ(walk[i].tileIndex, std::optional<std::size_t>{first + i});
            EXPECT_EQ(walk[i].palette, assets.palettes.player);
            EXPECT_EQ(kHz60.ticksForDuration(walk[i].duration), 8u);
        }
    };
    expectRow(assets.playerWalk.up, zorlduh::PlayerWalk::Up);
    expectRow(assets.playerWalk.down, zorlduh::PlayerWalk::Down);
    expectRow(assets.playerWalk.left, zorlduh::PlayerWalk::Left);
    expectRow(assets.playerWalk.right, zorlduh::PlayerWalk::Right);
}

// The hero's sprite in the scene's layer of the actor slot: its sprites drawn among the actors of every
// area on screen.
const retropp::Sprite* heroSprite(const zorlduh::GameState& state, const LayerKit::Layers& layers) {
    const std::string key = state.scene.actors().key(state.hero);
    for (const retropp::DrawLayer& layer : layers) {
        if (std::string_view(layer.key) != WorldKit::SceneLayerKey(zorlduh::kActorSlot)) {
            continue;
        }
        for (const retropp::Sprite& sprite : std::get<retropp::SpriteContent>(layer.content).sprites) {
            if (std::string_view(sprite.key) == key) {
                return &sprite;
            }
        }
    }
    return nullptr;
}

TEST_F(PlayerOnDevice, TheHeroIsOneSpriteOfTheScenesActorsLayer) {
    retropp::Renderer renderer{device_, nullptr};
    const zorlduh::Assets assets = zorlduh::loadAssets(renderer);
    const zorlduh::Config config = gameConfigOver(assets);
    zorlduh::GameState state = zorlduh::newGame(config);

    const LayerKit::Layers layers = state.scene.layers(state);
    std::size_t actorsLayers = 0;
    for (const retropp::DrawLayer& layer : layers) {
        if (std::string_view(layer.key) == WorldKit::SceneLayerKey(zorlduh::kActorSlot)) {
            ++actorsLayers;
            // The hero alone: the meadow's sign shows on the map, and its actor is unseen.
            EXPECT_EQ(std::get<retropp::SpriteContent>(layer.content).sprites.size(), 1u);
        }
    }
    EXPECT_EQ(actorsLayers, 1u);
    const retropp::Sprite* sprite = heroSprite(state, layers);
    ASSERT_NE(sprite, nullptr);
    EXPECT_EQ(sprite->x, 72);
    EXPECT_EQ(sprite->y, 56);
    EXPECT_EQ(sprite->z, 56 + 16);  // the bottom of its collision box: its feet
    EXPECT_EQ(sprite->atlas, assets.player.atlasId);
    const std::size_t standingDown = static_cast<std::size_t>(zorlduh::PlayerWalk::Down) * 2;
    EXPECT_EQ(sprite->tile, assets.player[standingDown].tile);
    EXPECT_EQ(sprite->size, (retropp::AssetDimensions{.width = 16, .height = 16}));
    EXPECT_EQ(sprite->palette, assets.palettes.player);

    // Twelve ticks walking down, the scene moving it by zero each tick: the stride carries on, and the
    // second walk frame shows.
    for (int i = 0; i < 12; ++i) {
        zorlduh::tick(state, zorlduh::Input{.move = Hold({.down = true})}, config);
    }
    const LayerKit::Layers walking = state.scene.layers(state);
    const retropp::Sprite* stepping = heroSprite(state, walking);
    ASSERT_NE(stepping, nullptr);
    EXPECT_EQ(stepping->y, 68);
    EXPECT_EQ(stepping->tile, assets.player[standingDown + 1].tile);
}

}  // namespace
