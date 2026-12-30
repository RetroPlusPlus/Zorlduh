// Combat in the game, over the real maps: the lake's two enemies, the sword's swing, its sweep in each
// facing, a hit and its knockback, a kill, a touch on the hero and its time out of reach, the flicker, the
// sword drawn as it sweeps, game over and the new game after it, the enemies' wander, a new game from the
// title, and a copied state; and, on a GPU device, the enemy's walk from the real assets and the sword's
// poses drawn and read back. Headless but the last two: the maps are decoded from the bytes baked into the
// test binary, and the sheets, font, and borders are handles the test makes up.

#include <gtest/gtest.h>

#include <SDL3/SDL.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

#include "retropp/atlas_manifest.h"
#include "retropp/draw_state.h"
#include "retropp/engine_config.h"
#include "retropp/geometry.h"
#include "retropp/image.h"
#include "retropp/input_actions.h"
#include "retropp/palette.h"
#include "retropp/renderer.h"
#include "retropp/viewport.h"

#include "ActorKit/actor.h"
#include "CombatKit/fighters.h"
#include "TextKit/font.h"
#include "WorldKit/area.h"

#include "assets/assets.h"
#include "config/config.h"
#include "game/areas.h"
#include "game/combat.h"
#include "game/player.h"
#include "game/scripting.h"
#include "game/sim.h"
#include "render/combat.h"
#include "render/layers.h"
#include "render/layout.h"

#include "gate_sheets.h"

namespace {

using retropp::Dir;
using retropp::IntRect;
using retropp::Vec2i;
using zorlduh::Area;
using zorlduh::Layout;

constexpr WorldKit::Place kLake{.layout = Layout::Overworld, .area = Area::Lake};
constexpr WorldKit::Place kMeadow{.layout = Layout::Overworld, .area = Area::Meadow};

retropp::AtlasManifest tileset(retropp::AtlasId id, int width, int height, int count = 0) {
    return retropp::AtlasManifest{
        .atlasId = id,
        .slots = retropp::sliceLayout({.width = width, .height = height}, {.width = 8, .height = 8},
                                      retropp::ContentKind::Tileset, retropp::ReadOrder::LeftRightThenDown, count),
        .kind = retropp::ContentKind::Tileset,
    };
}

// The real maps, with the sheets, palettes, font, and borders as handles the test makes up, the sword's two
// sheets and the swish's carved as the real ones are. The config's world points at the maps, so the assets
// outlive it.
zorlduh::Assets headlessAssets() {
    zorlduh::Assets assets;
    assets.terrain = tileset(retropp::AtlasId{7}, 56, 8);
    assets.forest = tileset(retropp::AtlasId{9}, 32, 8);
    assets.overlay = tileset(retropp::AtlasId{11}, 32, 8);
    assets.font = TextKit::Font{.sheet = tileset(retropp::AtlasId{13}, 128, 24, 43),
                                .glyphs = zorlduh::kGlyphOrder,
                                .palette = retropp::PaletteId{2}};
    assets.borders = zorlduh::Borders{
        .wood = {.sheet = tileset(retropp::AtlasId{15}, 24, 32, 10), .palette = retropp::PaletteId{3}},
        .stone = {.sheet = tileset(retropp::AtlasId{17}, 24, 32, 10), .palette = retropp::PaletteId{5}},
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
    assets.sword = madeUpSheet(retropp::AtlasId{51}, {.width = 16, .height = 16}, {.width = 16, .height = 16},
                               retropp::ContentKind::Tileset);
    assets.swordDiagonal = madeUpSheet(retropp::AtlasId{55}, {.width = 24, .height = 24},
                                       {.width = 24, .height = 24}, retropp::ContentKind::Tileset);
    assets.swish = madeUpSheet(retropp::AtlasId{57}, {.width = 72, .height = 24}, {.width = 24, .height = 24},
                               retropp::ContentKind::Tileset);
    assets.palettes.sword = retropp::PaletteId{51};
    assets.palettes.swish = retropp::PaletteId{57};
    return assets;
}

// The game's config, with the game's engine config active: the scene times its scripts' waits by it.
zorlduh::Config headlessConfig(const zorlduh::Assets& assets) {
    retropp::EngineConfig::setActive(zorlduh::engineConfig());
    return zorlduh::gameConfig(assets, zorlduh::kView, zorlduh::kAreaDepths, zorlduh::kDialogBox,
                               zorlduh::kMenuBoxes);
}

// How many of the tick's events are of type E.
template <class E>
int count(const zorlduh::GameState& state) {
    int n = 0;
    for (const zorlduh::GameEvent& event : state.events) {
        n += std::holds_alternative<E>(event) ? 1 : 0;
    }
    return n;
}

// One tick's input holding `way`, pressed on this tick as well.
zorlduh::Input holding(Dir way) {
    const TopDownMovement::Directions held{.up = way == Dir::Up,
                                           .down = way == Dir::Down,
                                           .left = way == Dir::Left,
                                           .right = way == Dir::Right};
    return zorlduh::Input{.move = {.held = held, .pressed = held}};
}

// One pixel the way `way` points.
Vec2i unit(Dir way) {
    switch (way) {
        case Dir::Up: return {0, -1};
        case Dir::Down: return {0, 1};
        case Dir::Left: return {-1, 0};
        case Dir::Right: return {1, 0};
        default: return {0, 0};
    }
}

Vec2i plus(Vec2i a, Vec2i b) { return {a.x + b.x, a.y + b.y}; }

// A new game with the hero put in the lake at `at`. The camera comes into the lake on the first tick, which
// wakes the enemies and starts their wander; after the second, `stand` stands both where they are until the
// wander's second leg, 40 ticks after the lake came into view.
class Lake : public ::testing::Test {
protected:
    const zorlduh::Assets assets = headlessAssets();
    const zorlduh::Config config = headlessConfig(assets);
    zorlduh::GameState state = zorlduh::newGame(config);

    ActorKit::Actors& actors() { return state.scene.actors(); }
    const CombatKit::Fighters& fighters() { return state.scene.fighters(); }
    ActorKit::Id enemy(std::size_t n) { return state.scene.actor(zorlduh::kEnemyNames[n]).id(); }
    Vec2i heroAt() { return actors().position(state.hero); }

    void tick(const zorlduh::Input& input = {}) { zorlduh::tick(state, input, config); }
    void run(int ticks, const zorlduh::Input& input = {}) {
        for (int n = 0; n < ticks; ++n) {
            tick(input);
        }
    }

    void enter(Vec2i at, bool stand = true) {
        actors().moveTo(state.hero, kLake, at);
        run(2);
        if (stand) {
            for (std::size_t n = 0; n < zorlduh::kEnemyNames.size(); ++n) {
                actors().set(enemy(n), zorlduh::Heading, Dir::None);
            }
        }
    }

    // Turns the hero to face `way` with one tick of it held, which also walks it a pixel.
    void face(Dir way) { tick(holding(way)); }
};

// ── The enemies ───────────────────────────────────────────────────────────────────────────────

TEST_F(Lake, TheLakeHoldsTwoEnemiesAtTheirStartsEachWithAHealthOfItsOwn) {
    const std::array<Vec2i, 2> starts{{{80, 32}, {240, 72}}};
    for (std::size_t n = 0; n < 2; ++n) {
        EXPECT_EQ(actors().place(enemy(n)), kLake) << n;
        EXPECT_EQ(actors().position(enemy(n)), starts[n]) << n;
        EXPECT_EQ(actors().get(enemy(n), zorlduh::Health), 2) << n;
        EXPECT_EQ(state.scene.actor(zorlduh::kEnemyNames[n]).awakeWhen(), WorldKit::AwakeWhen::OnScreen) << n;
    }
    actors().set(enemy(0), zorlduh::Health, 1);
    EXPECT_EQ(actors().get(enemy(0), zorlduh::Health), 1);
    EXPECT_EQ(actors().get(enemy(1), zorlduh::Health), 2);
}

// ── The swing ─────────────────────────────────────────────────────────────────────────────────

// The slash starts on the tick of the press. The hero walks on that tick's walk, which comes first, and
// stands from the next through the swing's last, a direction held all the while; it walks again on the
// 13th tick after the press. A press during the swing is passed over.
TEST_F(Lake, AttackSwingsForTwelveTicksWithTheHeroStandingAndAPressDuringItStartsNothing) {
    enter({40, 96});
    face(Dir::Right);
    const Vec2i before = heroAt();

    zorlduh::Input press = holding(Dir::Right);
    press.attack = true;
    tick(press);
    ASSERT_TRUE(fighters().active(state.hero).has_value());
    EXPECT_EQ(fighters().active(state.hero)->tick, 0);
    EXPECT_EQ(count<zorlduh::SwordSwung>(state), 1);
    EXPECT_EQ(heroAt(), plus(before, {1, 0}));
    const Vec2i swinging = heroAt();

    int swung = 0;
    for (int n = 1; n <= 12; ++n) {
        tick(n == 4 ? press : holding(Dir::Right));
        swung += count<zorlduh::SwordSwung>(state);
        EXPECT_EQ(heroAt(), swinging) << n;
        EXPECT_EQ(fighters().active(state.hero).has_value(), n <= 11) << n;
    }
    EXPECT_EQ(swung, 0);
    tick(holding(Dir::Right));
    EXPECT_EQ(heroAt(), plus(swinging, {1, 0}));
    tick(press);
    EXPECT_EQ(count<zorlduh::SwordSwung>(state), 1);
}

// The sweep, facing each way, meets an enemy beside the hero on its right-hand side on the swing's first
// tick, one between there and ahead on its third, and one ahead toward the hero's left-hand side on its
// fifth; it misses one beside the hero on its left-hand side and one past the blade's reach ahead. An enemy
// two of the sweep's positions reach is hit once.
TEST_F(Lake, TheSweepMeetsEnemiesFromTheHerosRightRoundToAheadInEachFacing) {
    enter({40, 72});
    const zorlduh::GameState start = state;
    struct Spot {
        Vec2i at;      // the enemy's frame facing down, in the hero's pixels
        int firstHit;  // the tick of the swing it is hit on; -1 for a miss
    };
    for (const Dir way : {Dir::Up, Dir::Down, Dir::Left, Dir::Right}) {
        for (const Spot& spot : {Spot{{-16, 0}, 0}, Spot{{-14, 18}, 2}, Spot{{8, 16}, 4}, Spot{{16, 0}, -1},
                                 Spot{{0, 24}, -1}}) {
            state = start;
            face(way);
            const ActorKit::Id target = enemy(1);
            const IntRect frame = CombatKit::faced(
                CombatKit::Faced::turned({.x = spot.at.x, .y = spot.at.y, .width = 16, .height = 16}, zorlduh::kFrame),
                way);
            actors().moveTo(target, kLake, plus(heroAt(), {frame.x, frame.y}));
            int hits = 0;
            int firstHit = -1;
            for (int n = 0; n <= 11; ++n) {
                tick(n == 0 ? zorlduh::Input{.attack = true} : zorlduh::Input{});
                for (const zorlduh::GameEvent& event : state.events) {
                    if (const auto* hit = std::get_if<zorlduh::EnemyHit>(&event)) {
                        EXPECT_EQ(hit->enemy, target);
                        firstHit = firstHit < 0 ? n : firstHit;
                        ++hits;
                    }
                }
            }
            const std::string where = std::to_string(static_cast<int>(way)) + " at " + std::to_string(spot.at.x) +
                                      "," + std::to_string(spot.at.y);
            EXPECT_EQ(hits, spot.firstHit < 0 ? 0 : 1) << where;
            EXPECT_EQ(firstHit, spot.firstHit) << where;
            EXPECT_EQ(state.hearts, zorlduh::kFullHearts) << where;
        }
    }
}

// The blade meets an enemy once a swing: one EnemyHit, the health 1 two ticks after, and the enemy pushed
// away from the hero a pixel a tick for 8 ticks from the tick after; a wall stops the push.
TEST_F(Lake, TheBladeHitsAnEnemyOnceASwingTakesOneHealthAndKnocksItBackEightPixels) {
    enter({120, 96});
    face(Dir::Right);
    const ActorKit::Id target = enemy(1);
    const Vec2i at = plus(heroAt(), {16, 0});
    actors().moveTo(target, kLake, at);
    tick(zorlduh::Input{.attack = true});
    tick();
    tick();
    EXPECT_EQ(count<zorlduh::EnemyHit>(state), 1);
    EXPECT_EQ(actors().position(target), at);
    tick();
    EXPECT_EQ(actors().get(target, zorlduh::Health), 2);
    tick();
    EXPECT_EQ(actors().get(target, zorlduh::Health), 1);
    EXPECT_EQ(actors().position(target), plus(at, {2, 0}));
    int hits = 0;
    for (int n = 3; n <= 8; ++n) {
        tick();
        hits += count<zorlduh::EnemyHit>(state);
        EXPECT_EQ(actors().position(target), plus(at, {n, 0})) << n;
    }
    tick();
    EXPECT_EQ(actors().position(target), plus(at, {8, 0}));
    EXPECT_EQ(hits, 0);

    // Against the lake's east wall, whose cells begin at pixel 312: the enemy's collision box, 3 pixels in
    // and 10 wide, stops with its right edge there, at x 299.
    actors().moveTo(state.hero, kLake, {278, 96});
    run(13);
    actors().set(target, zorlduh::Health, 2);
    actors().moveTo(target, kLake, {294, 96});
    tick(zorlduh::Input{.attack = true});
    run(12);
    EXPECT_EQ(actors().position(target), (Vec2i{299, 96}));
}

// Two hits kill an enemy: the second takes its last health two ticks after it lands, and on the tick after
// that the game hears EnemyDied once and the enemy leaves the world; the other enemy is untouched.
TEST_F(Lake, TwoSwingsKillAnEnemyAndTheOtherIsUntouched) {
    enter({120, 96});
    face(Dir::Right);
    const ActorKit::Id target = enemy(1);
    int died = 0;
    for (int swing = 0; swing < 2; ++swing) {
        actors().moveTo(target, kLake, plus(heroAt(), {16, 0}));
        tick(zorlduh::Input{.attack = true});
        for (int n = 1; n <= 12; ++n) {
            tick();
            died += count<zorlduh::EnemyDied>(state);
            if (swing == 1 && n == 4) {
                EXPECT_TRUE(actors().has(target));
                EXPECT_EQ(actors().get(target, zorlduh::Health), 0);
                EXPECT_EQ(died, 0);
            }
            if (swing == 1 && n == 5) {
                EXPECT_FALSE(actors().has(target));
                EXPECT_EQ(died, 1);
            }
        }
        EXPECT_EQ(died, swing);
    }
    EXPECT_FALSE(actors().has(target));
    EXPECT_FALSE(fighters().has(target));
    ASSERT_TRUE(actors().has(enemy(0)));
    EXPECT_EQ(actors().get(enemy(0), zorlduh::Health), 2);
}

// ── A touch ───────────────────────────────────────────────────────────────────────────────────

// The hero against the lake's west wall and an enemy over its right half: the touch hurts on the first tick,
// the hearts go to 5 two ticks after, the wall holds the hero where it is, and the hero is out of reach on
// the touch's tick and the 48 after it; the touch hurts again on the tick after those.
TEST_F(Lake, ATouchTakesHalfAHeartAndTheHeroIsOutOfReachFor48Ticks) {
    enter({5, 24});
    const ActorKit::Id toucher = enemy(0);
    actors().moveTo(toucher, kLake, {13, 24});
    tick();
    EXPECT_EQ(count<zorlduh::PlayerHurt>(state), 1);
    ASSERT_TRUE(fighters().invincible(state.hero).has_value());
    EXPECT_EQ(fighters().invincible(state.hero)->elapsed, 0);
    EXPECT_EQ(state.hearts, 6);
    tick();
    EXPECT_EQ(state.hearts, 6);
    tick();
    EXPECT_EQ(state.hearts, 5);
    int hurt = 0;
    for (int n = 3; n <= 48; ++n) {
        tick();
        hurt += count<zorlduh::PlayerHurt>(state);
        EXPECT_EQ(heroAt(), (Vec2i{5, 24})) << n;
        ASSERT_TRUE(fighters().invincible(state.hero).has_value()) << n;
        EXPECT_EQ(fighters().invincible(state.hero)->elapsed, n) << n;
    }
    EXPECT_EQ(hurt, 0);
    tick();
    EXPECT_EQ(count<zorlduh::PlayerHurt>(state), 1);
    EXPECT_EQ(fighters().invincible(state.hero)->elapsed, 0);
}

// Away from walls the touch pushes the hero 8 pixels away from the enemy, a pixel a tick from the tick after.
TEST_F(Lake, ATouchKnocksTheHeroEightPixelsAwayFromTheEnemy) {
    enter({120, 96});
    const ActorKit::Id toucher = enemy(1);
    actors().moveTo(toucher, kLake, {132, 96});
    tick();
    EXPECT_EQ(count<zorlduh::PlayerHurt>(state), 1);
    EXPECT_EQ(heroAt(), (Vec2i{120, 96}));
    for (int n = 1; n <= 8; ++n) {
        tick();
        EXPECT_EQ(heroAt(), (Vec2i{120 - n, 96})) << n;
    }
    tick();
    EXPECT_EQ(heroAt(), (Vec2i{112, 96}));
}

// While out of reach, the hero is drawn on ticks 0–3, 8–11, … of it and dropped on 4–7, 12–15, …; out of it,
// drawn.
TEST_F(Lake, TheHeroFlickersOnTicksFourToSevenOfEveryEightWhileOutOfReach) {
    enter({120, 96});
    EXPECT_TRUE(zorlduh::HeroShown(state));
    actors().moveTo(enemy(1), kLake, {132, 96});
    for (int elapsed = 0; elapsed <= 48; ++elapsed) {
        tick();
        ASSERT_TRUE(fighters().invincible(state.hero).has_value()) << elapsed;
        ASSERT_EQ(fighters().invincible(state.hero)->elapsed, elapsed);
        EXPECT_EQ(zorlduh::HeroShown(state), elapsed % 8 < 4) << elapsed;
        if (elapsed == 20) {
            actors().moveTo(enemy(1), kLake, {200, 24});
        }
    }
    tick();
    EXPECT_FALSE(fighters().invincible(state.hero).has_value());
    EXPECT_TRUE(zorlduh::HeroShown(state));
}

// ── Drawing ───────────────────────────────────────────────────────────────────────────────────

// While the swing runs the sword is one sprite that sweeps: the upright 16×16 frame beside the hero on its
// right-hand side on ticks 0–1, the turned 24×24 frame at 45° between there and ahead on ticks 2–3, and the
// upright frame ahead from tick 4 to the swing's end, each position its frame turned by quarter turns, at
// the hero's z and one less facing up. DressActors puts the swish and the sword, in that order, beside the
// hero's sprite, dropping that sprite on a flicker's off tick.
TEST_F(Lake, TheSwordSweepsFromTheHerosRightRoundToAheadAndDressActorsPutsItIn) {
    enter({120, 72});
    EXPECT_TRUE(zorlduh::Sword(state, assets).empty());
    const zorlduh::GameState start = state;
    using retropp::Rotation;
    struct Pose {
        int tick;
        Vec2i offset;
        zorlduh::SwordLook look;
        Rotation rotation;
        retropp::AssetDimensions size;
    };
    struct Facing {
        Dir way;
        std::array<Pose, 3> poses;
    };
    const auto Up = zorlduh::SwordLook::Up;
    const auto Diagonal = zorlduh::SwordLook::Diagonal;
    constexpr retropp::AssetDimensions kUpright{.width = 16, .height = 16};
    constexpr retropp::AssetDimensions kTurned{.width = 24, .height = 24};
    for (const Facing& facing : {
             Facing{Dir::Down, {{{0, {-12, 2}, Up, Rotation::Rot270, kUpright},
                                 {2, {-16, 6}, Diagonal, Rotation::Rot180, kTurned},
                                 {4, {0, 8}, Up, Rotation::Rot180, kUpright}}}},
             Facing{Dir::Right, {{{0, {2, 12}, Up, Rotation::Rot180, kUpright},
                                  {2, {6, 8}, Diagonal, Rotation::Rot90, kTurned},
                                  {4, {8, 0}, Up, Rotation::Rot90, kUpright}}}},
             Facing{Dir::Up, {{{0, {12, -2}, Up, Rotation::Rot90, kUpright},
                               {2, {8, -14}, Diagonal, Rotation::None, kTurned},
                               {4, {0, -8}, Up, Rotation::None, kUpright}}}},
             Facing{Dir::Left, {{{0, {-2, -12}, Up, Rotation::None, kUpright},
                                 {2, {-14, -16}, Diagonal, Rotation::Rot270, kTurned},
                                 {4, {-8, 0}, Up, Rotation::Rot270, kUpright}}}},
         }) {
        state = start;
        face(facing.way);
        int tick = 0;
        this->tick(zorlduh::Input{.attack = true});
        for (const Pose& pose : facing.poses) {
            run(pose.tick - tick);
            tick = pose.tick;
            const std::string where = std::to_string(static_cast<int>(facing.way)) + " tick " + std::to_string(tick);
            const LayerKit::Sprites sword = zorlduh::Sword(state, assets);
            ASSERT_EQ(sword.size(), 1u) << where;
            const retropp::Sprite& blade = sword[0];
            EXPECT_EQ(std::string_view(blade.key), "sword");
            EXPECT_EQ(blade.x, heroAt().x + pose.offset.x) << where;
            EXPECT_EQ(blade.y, heroAt().y + pose.offset.y) << where;
            const retropp::AtlasManifest& sheet = pose.look == Diagonal ? assets.swordDiagonal : assets.sword;
            EXPECT_EQ(blade.size, pose.size) << where;
            EXPECT_EQ(blade.tile, sheet.slots.at(0).tile) << where;
            EXPECT_EQ(blade.rotation, pose.rotation) << where;
            EXPECT_EQ(blade.z, heroAt().y + 16 - (facing.way == Dir::Up ? 1 : 0)) << where;
            EXPECT_EQ(blade.atlas, sheet.atlasId) << where;
            EXPECT_EQ(blade.palette, assets.palettes.sword);
        }
        run(11 - tick);
        ASSERT_EQ(zorlduh::Sword(state, assets).size(), 1u);
        EXPECT_EQ(zorlduh::Sword(state, assets)[0].rotation, facing.poses[2].rotation);
        run(1);
        EXPECT_TRUE(zorlduh::Sword(state, assets).empty()) << static_cast<int>(facing.way);
    }

    // DressActors, during a swing and on a flicker's off tick.
    state = start;
    face(Dir::Right);
    actors().moveTo(enemy(1), kLake, plus(heroAt(), {-12, 0}));
    tick(zorlduh::Input{.attack = true});
    run(4);
    ASSERT_FALSE(zorlduh::HeroShown(state));
    const std::string heroKey = actors().key(state.hero);
    const LayerKit::Sprites scene{retropp::Sprite{.key = heroKey}, retropp::Sprite{.key = "other"}};
    const LayerKit::Sprites dressed =
        zorlduh::DressActors(state, assets, kLake, zorlduh::kActorSlot, scene);
    ASSERT_EQ(dressed.size(), 3u);
    EXPECT_EQ(std::string_view(dressed[0].key), "other");
    EXPECT_EQ(std::string_view(dressed[1].key), "swish");
    EXPECT_EQ(std::string_view(dressed[2].key), "sword");
    EXPECT_EQ(zorlduh::DressActors(state, assets, kLake, zorlduh::kUnderfootSlot, scene).size(), 2u);
    EXPECT_EQ(zorlduh::DressActors(state, assets, kMeadow, zorlduh::kActorSlot, scene).size(), 2u);
    run(4);
    ASSERT_TRUE(zorlduh::HeroShown(state));
    const LayerKit::Sprites shown = zorlduh::DressActors(state, assets, kLake, zorlduh::kActorSlot, scene);
    ASSERT_EQ(shown.size(), 3u);
    EXPECT_EQ(std::string_view(shown[0].key), heroKey);
    EXPECT_EQ(std::string_view(shown[1].key), "other");
    EXPECT_EQ(std::string_view(shown[2].key), "sword");
}

// The swish shows on ticks 2–7 of the swing alone: the swish sheet's first frame on ticks 2–3, its
// second on 4–5, and its third on 6–7, one 24×24 sprite at the hero's position plus its box turned with the
// hero, turned by the hero's quarter turns, at the sword's z.
TEST_F(Lake, TheSwishTrailsTheBladeOnTicksTwoToSeven) {
    enter({120, 72});
    const zorlduh::GameState start = state;
    using retropp::Rotation;
    struct Facing {
        Dir way;
        Vec2i at;  // the swish's top-left in the hero's pixels
        Rotation rotation;
    };
    for (const Facing& facing : {Facing{Dir::Down, {-12, 4}, Rotation::None},
                                 Facing{Dir::Right, {4, 4}, Rotation::Rot270},
                                 Facing{Dir::Up, {4, -12}, Rotation::Rot180},
                                 Facing{Dir::Left, {-12, -12}, Rotation::Rot90}}) {
        state = start;
        face(facing.way);
        EXPECT_TRUE(zorlduh::Swish(state, assets).empty()) << static_cast<int>(facing.way);
        tick(zorlduh::Input{.attack = true});
        for (int n = 0; n <= 11; ++n) {
            if (n > 0) {
                tick();
            }
            ASSERT_EQ(fighters().active(state.hero)->tick, n);
            const std::string where = std::to_string(static_cast<int>(facing.way)) + " tick " + std::to_string(n);
            const LayerKit::Sprites swish = zorlduh::Swish(state, assets);
            if (n < 2 || n > 7) {
                EXPECT_TRUE(swish.empty()) << where;
                continue;
            }
            ASSERT_EQ(swish.size(), 1u) << where;
            const retropp::Sprite& arc = swish[0];
            EXPECT_EQ(std::string_view(arc.key), "swish") << where;
            EXPECT_EQ(arc.x, heroAt().x + facing.at.x) << where;
            EXPECT_EQ(arc.y, heroAt().y + facing.at.y) << where;
            EXPECT_EQ(arc.size, (retropp::AssetDimensions{.width = 24, .height = 24})) << where;
            EXPECT_EQ(arc.tile, assets.swish.slots.at(static_cast<std::size_t>((n - 2) / 2)).tile) << where;
            EXPECT_EQ(arc.atlas, assets.swish.atlasId) << where;
            EXPECT_EQ(arc.palette, assets.palettes.swish) << where;
            EXPECT_EQ(arc.rotation, facing.rotation) << where;
            EXPECT_EQ(arc.z, heroAt().y + 16 - (facing.way == Dir::Up ? 1 : 0)) << where;
        }
        tick();
        EXPECT_FALSE(fighters().active(state.hero).has_value());
        EXPECT_TRUE(zorlduh::Swish(state, assets).empty()) << static_cast<int>(facing.way);
    }
}

// ── Game over ─────────────────────────────────────────────────────────────────────────────────

// Six touches take the hero's six half-hearts. The tick that takes the last is PlayerDied and the game-over
// screen: the world holds still for 60 ticks, and on the 60th a new game starts in play with the hero in the
// meadow at its start, full hearts, both enemies back with their health, the chests shut, and the settings
// kept.
TEST_F(Lake, SixTouchesEndTheGameAndANewGameStartsSixtyTicksLater) {
    state.messageTicksPerGlyph = 4;
    state.menuStyle = zorlduh::MessageStyle::Fade;
    state.passChestOpen = true;
    enter({5, 24});
    actors().moveTo(enemy(0), kLake, {13, 24});
    actors().set(enemy(1), zorlduh::Health, 1);
    int hurt = 0;
    int died = 0;
    for (int n = 0; n < 400 && state.screen == zorlduh::Screen::Playing; ++n) {
        tick();
        hurt += count<zorlduh::PlayerHurt>(state);
        died += count<zorlduh::PlayerDied>(state);
    }
    ASSERT_EQ(state.screen, zorlduh::Screen::GameOver);
    EXPECT_EQ(hurt, 6);
    EXPECT_EQ(died, 1);
    EXPECT_EQ(state.hearts, 0);

    const Vec2i heroHeld = heroAt();
    const Vec2i enemyHeld = actors().position(enemy(0));
    for (int n = 1; n < 60; ++n) {
        tick();
        EXPECT_EQ(state.screen, zorlduh::Screen::GameOver) << n;
        EXPECT_EQ(heroAt(), heroHeld) << n;
        EXPECT_EQ(actors().position(enemy(0)), enemyHeld) << n;
        EXPECT_TRUE(state.events.empty()) << n;
    }
    tick();
    EXPECT_EQ(state.screen, zorlduh::Screen::Playing);
    EXPECT_EQ(state.scene.camera().layout(), Layout::Overworld);
    EXPECT_EQ(state.scene.camera().area(), Area::Meadow);
    EXPECT_EQ(actors().place(state.hero), kMeadow);
    EXPECT_EQ(heroAt(), zorlduh::kPlayerStart);
    EXPECT_EQ(state.hearts, 6);
    EXPECT_EQ(actors().position(enemy(0)), (Vec2i{80, 32}));
    EXPECT_EQ(actors().position(enemy(1)), (Vec2i{240, 72}));
    EXPECT_EQ(actors().get(enemy(1), zorlduh::Health), 2);
    EXPECT_FALSE(state.passChestOpen);
    EXPECT_EQ(state.messageTicksPerGlyph, 4u);
    EXPECT_EQ(state.menuStyle, zorlduh::MessageStyle::Fade);
}

// On the game-over screen Start and Interact are passed over: the pause menu and the message box stay closed.
TEST_F(Lake, StartAndInteractOnTheGameOverScreenOpenNothing) {
    enter({5, 24});
    state.hearts = 1;
    actors().moveTo(enemy(0), kLake, {13, 24});
    run(3);
    ASSERT_EQ(state.screen, zorlduh::Screen::GameOver);
    for (int n = 0; n < 20; ++n) {
        tick(zorlduh::Input{.interact = n % 2 == 0, .start = n % 2 == 1});
        EXPECT_FALSE(state.pause.showing()) << n;
        EXPECT_FALSE(state.dialog.showing()) << n;
        EXPECT_TRUE(state.messages.empty()) << n;
        EXPECT_EQ(state.screen, zorlduh::Screen::GameOver) << n;
    }
}

// ── The wander ────────────────────────────────────────────────────────────────────────────────

// From the lake's coming into view an enemy walks down, left, up, and right, a pixel on every other tick
// for 24 ticks a leg, standing 16 between, and ends the round where it began. Off screen it holds where it
// is, and back on screen it carries on from there.
TEST_F(Lake, TheEnemiesWanderClockwiseHalfAPixelATickAndHoldWhileTheLakeIsOffScreen) {
    enter({40, 96}, /*stand=*/false);
    // The lake came into view on the first of the two ticks enter ran; tick 1 of the wander is the second.
    const ActorKit::Id wanderer = enemy(1);
    std::vector<Vec2i> path{{240, 72}, actors().position(wanderer)};
    for (int n = 2; n <= 160; ++n) {
        tick();
        path.push_back(actors().position(wanderer));
    }
    const std::array<Dir, 4> legs{Dir::Down, Dir::Left, Dir::Up, Dir::Right};
    Vec2i expected{240, 72};
    for (int n = 1; n <= 160; ++n) {
        const int leg = (n - 1) / 40;
        const int inLeg = (n - 1) % 40;
        if (inLeg < 24 && inLeg % 2 == 0) {
            expected = plus(expected, unit(legs[static_cast<std::size_t>(leg)]));
        }
        EXPECT_EQ(path[static_cast<std::size_t>(n)], expected) << n;
    }
    EXPECT_EQ(path.back(), (Vec2i{240, 72}));

    // Off screen: the hero walks out into the meadow and the camera follows; the lake's enemies hold.
    run(5);
    actors().moveTo(state.hero, kMeadow, {72, 56});
    tick();
    ASSERT_EQ(state.scene.camera().area(), Area::Meadow);
    const Vec2i held = actors().position(wanderer);
    run(100);
    EXPECT_EQ(actors().position(wanderer), held);
    EXPECT_TRUE(state.scene.actor(zorlduh::kEnemyNames[1]).frozen());
    actors().moveTo(state.hero, kLake, {40, 96});
    run(20);
    EXPECT_NE(actors().position(wanderer), held);
}

// ── A new game, and a copy ────────────────────────────────────────────────────────────────────

// Returning to the title brings back an enemy killed and the hearts lost.
TEST_F(Lake, ANewGameFromTheTitleBringsTheEnemiesAndTheHeartsBack) {
    enter({120, 96});
    face(Dir::Right);
    const ActorKit::Id target = enemy(1);
    for (int swing = 0; swing < 2; ++swing) {
        actors().moveTo(target, kLake, plus(heroAt(), {16, 0}));
        tick(zorlduh::Input{.attack = true});
        run(12);
    }
    ASSERT_FALSE(actors().has(target));
    state.hearts = 2;
    zorlduh::returnToTitle(state, config);
    EXPECT_EQ(state.screen, zorlduh::Screen::Title);
    EXPECT_EQ(state.hearts, 6);
    EXPECT_EQ(actors().position(enemy(1)), (Vec2i{240, 72}));
    EXPECT_EQ(actors().get(enemy(1), zorlduh::Health), 2);
}

// A copy of a state mid-fight runs on by itself: given the same input it matches the original tick for
// tick, and what is done to one leaves the other as it was.
TEST_F(Lake, ACopiedStateFightsOnByItself) {
    enter({120, 96}, /*stand=*/false);
    face(Dir::Right);
    const ActorKit::Id target = enemy(1);
    const ActorKit::Id other = enemy(0);
    actors().moveTo(target, kLake, plus(heroAt(), {16, 0}));
    tick(zorlduh::Input{.attack = true});
    run(2);
    zorlduh::GameState copy = state;
    for (int n = 0; n < 60; ++n) {
        const zorlduh::Input input = n == 20 ? zorlduh::Input{.attack = true} : holding(Dir::Right);
        tick(input);
        zorlduh::tick(copy, input, config);
        EXPECT_EQ(copy.scene.actors().position(copy.hero), heroAt()) << n;
        EXPECT_EQ(copy.hearts, state.hearts) << n;
        EXPECT_EQ(copy.scene.actors().has(target), actors().has(target)) << n;
        if (actors().has(target)) {
            EXPECT_EQ(copy.scene.actors().position(target), actors().position(target)) << n;
            EXPECT_EQ(copy.scene.actors().get(target, zorlduh::Health), actors().get(target, zorlduh::Health)) << n;
        }
    }
    const int hearts = state.hearts;
    copy.hearts = hearts - 1;
    copy.scene.actors().moveTo(other, kLake, {16, 16});
    EXPECT_EQ(state.hearts, hearts);
    EXPECT_NE(actors().position(other), (Vec2i{16, 16}));
}

// ── The sword turned, drawn (through a renderer on a GPU device) ────────────────────────────────

// Windows on ARM has no production-representative GPU backend in CI; its production path (D3D12 + DXIL)
// is covered by the Windows x64 job, so a missing device there is a skip. Everywhere else it fails.
#if defined(_WIN32) && (defined(_M_ARM64) || defined(__aarch64__))
inline constexpr bool kDeviceOptional = true;
#else
inline constexpr bool kDeviceOptional = false;
#endif

class CombatOnDevice : public Lake {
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
                   << ". The game's art loads, and a drawn sword is read back, through a renderer, which needs one.";
        }
    }
};

// The enemy's walk is the enemy sheet's two frames through the enemy palette, 8 ticks each at 60 Hz, the
// same on every facing.
TEST_F(CombatOnDevice, TheEnemyWalksThroughItsSheetsTwoFramesOnEveryFacing) {
    retropp::Renderer renderer{device_, nullptr};
    const zorlduh::Assets real = zorlduh::loadAssets(renderer);
    const retropp::TimingProfile hz60{.tickPeriodNs = retropp::TickPeriodNs::Hz60};
    for (const retropp::Animation* walk : {&real.enemyWalk.up, &real.enemyWalk.down, &real.enemyWalk.left,
                                           &real.enemyWalk.right}) {
        ASSERT_EQ(walk->count(), 2u);
        for (std::size_t i = 0; i < 2; ++i) {
            EXPECT_EQ((*walk)[i].sheet, real.enemy.atlasId);
            EXPECT_EQ((*walk)[i].tileIndex, std::optional<std::size_t>{i});
            EXPECT_EQ((*walk)[i].palette, real.palettes.enemy);
            EXPECT_EQ(hz60.ticksForDuration((*walk)[i].duration), 8u);
        }
    }
}

// The game's sword drawn over a 40×40 ground with the hero's frame at (12, 12), from a 32×16 sheet whose
// first slot is a blade four pixels wide down the middle of its 16×16 cell, its top four rows (the tip) red
// and the rest blue: beside the hero facing down on the swing's first tick, and ahead in each facing on its
// fifth. The blade lies across the hero's side or reaches 8 pixels ahead, the tip at the far end.
TEST_F(CombatOnDevice, TheSwordLiesWhereItsPoseSaysWithTheTipAtTheFarEnd) {
    constexpr int kSize = 40;
    constexpr Vec2i kHero{12, 12};
    retropp::Renderer renderer{device_, nullptr, retropp::ViewportResolution{kSize, kSize}};
    constexpr std::array<retropp::Rgba8, 4> kColors{
        {{0, 0, 0, 0}, {220, 30, 30, 255}, {30, 30, 220, 255}, {30, 200, 30, 255}}};
    const retropp::PaletteId palette = renderer.uploadPalette(std::span<const retropp::Rgba8>(kColors));
    std::array<std::uint8_t, 32 * 16> blade{};
    for (int y = 0; y < 16; ++y) {
        for (int x = 6; x < 10; ++x) {
            blade[static_cast<std::size_t>(y * 32 + x)] = y < 4 ? 1 : 2;
        }
    }
    const retropp::AtlasId swordSheet = renderer.uploadAtlas(blade.data(), 32, 16).atlasId;
    std::array<std::uint8_t, 8 * 8> grass{};
    grass.fill(3);
    const retropp::AtlasId groundSheet = renderer.uploadAtlas(grass.data(), 8, 8).atlasId;
    std::vector<retropp::TileCell> cells(kSize / 8 * (kSize / 8),
                                         retropp::TileCell{.atlas = groundSheet, .tile = 0, .palette = palette});

    enter({120, 72});
    const zorlduh::GameState start = state;
    struct Expected {
        Dir way;
        int tick;         // of the swing
        IntRect covers;   // in the hero's frame's pixels
        IntRect tip;
    };
    for (const Expected& expected : {
             Expected{Dir::Down, 0, {-12, 8, 16, 4}, {-12, 8, 4, 4}},
             Expected{Dir::Up, 4, {6, -8, 4, 16}, {6, -8, 4, 4}},
             Expected{Dir::Down, 4, {6, 8, 4, 16}, {6, 20, 4, 4}},
             Expected{Dir::Left, 4, {-8, 6, 16, 4}, {-8, 6, 4, 4}},
             Expected{Dir::Right, 4, {8, 6, 16, 4}, {20, 6, 4, 4}},
         }) {
        state = start;
        face(expected.way);
        tick(zorlduh::Input{.attack = true});
        run(expected.tick);
        LayerKit::Sprites sword = zorlduh::Sword(state, assets);
        ASSERT_EQ(sword.size(), 1u);
        ASSERT_EQ(sword[0].tile, assets.sword.slots.at(0).tile);
        sword[0].x += kHero.x - heroAt().x;
        sword[0].y += kHero.y - heroAt().y;
        sword[0].atlas = swordSheet;
        sword[0].palette = palette;

        retropp::DrawLayer back{.key = "ground"};
        back.z = 0;
        back.size = retropp::PixelSize{kSize, kSize};
        back.content = retropp::TileContent{.widthInTiles = kSize / 8, .heightInTiles = kSize / 8,
                                            .cells = std::span<const retropp::TileCell>(cells)};
        retropp::DrawLayer front{.key = "actors"};
        front.z = 10;
        front.size = retropp::PixelSize{kSize, kSize};
        front.content = retropp::SpriteContent{.sprites = std::span<const retropp::Sprite>(sword)};
        retropp::FrameDrawState frame;
        frame.layers.push_back(back);
        frame.layers.push_back(front);
        const std::vector<retropp::Rgba8> pixels = renderer.captureViewport(frame);
        ASSERT_EQ(pixels.size(), static_cast<std::size_t>(kSize * kSize));

        const auto inside = [](IntRect r, int x, int y) {
            return x >= r.x && x < r.x + r.width && y >= r.y && y < r.y + r.height;
        };
        for (int y = 0; y < kSize; ++y) {
            for (int x = 0; x < kSize; ++x) {
                const retropp::Rgba8 c = pixels[static_cast<std::size_t>(y * kSize + x)];
                const int fx = x - kHero.x;
                const int fy = y - kHero.y;
                const bool red = c.r > 180 && c.g < 80 && c.b < 80;
                const bool blue = c.b > 180 && c.r < 80 && c.g < 80;
                const bool green = c.g > 150 && c.r < 80 && c.b < 80;
                if (inside(expected.tip, fx, fy)) {
                    EXPECT_TRUE(red) << static_cast<int>(expected.way) << " at " << fx << "," << fy;
                } else if (inside(expected.covers, fx, fy)) {
                    EXPECT_TRUE(blue) << static_cast<int>(expected.way) << " at " << fx << "," << fy;
                } else {
                    EXPECT_TRUE(green) << static_cast<int>(expected.way) << " at " << fx << "," << fy;
                }
            }
        }
    }
}

}  // namespace
