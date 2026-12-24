// The HUD strip's hearts and the heart an enemy leaves, over the real maps: the meter at full hearts and at
// every other count, a touch seen in it, the game-over screen's empty hearts, and the strip's three
// components laid out with the longest name; the heart a kill leaves, taken by walking onto it, the cap at
// full hearts, an enemy walking over it, a new game clearing it, and a copied state taking it. Headless: the
// maps are decoded from the bytes baked into the test binary, and the sheets, font, and borders are handles
// the test makes up.

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

#include "retropp/atlas_manifest.h"
#include "retropp/draw_state.h"
#include "retropp/engine_config.h"
#include "retropp/geometry.h"
#include "retropp/image.h"
#include "retropp/palette.h"

#include "ActorKit/actor.h"
#include "ActorKit/sprites.h"
#include "MenuKit/input.h"
#include "TextKit/font.h"
#include "WindowKit/animation.h"
#include "WorldKit/area.h"

#include "assets/assets.h"
#include "config/config.h"
#include "game/areas.h"
#include "game/combat.h"
#include "game/scripting.h"
#include "game/sim.h"
#include "render/area_name.h"
#include "render/coin_count.h"
#include "render/heart_meter.h"
#include "render/layers.h"
#include "render/layout.h"

#include "gate_sheets.h"

namespace {

using retropp::Dir;
using retropp::IntRect;
using retropp::Vec2i;
using zorlduh::Area;
using zorlduh::Heart;
using zorlduh::Layout;

constexpr WorldKit::Place kLake{.layout = Layout::Overworld, .area = Area::Lake};

retropp::AtlasManifest tileset(retropp::AtlasId id, int width, int height, int count = 0) {
    return retropp::AtlasManifest{
        .atlasId = id,
        .slots = retropp::sliceLayout({.width = width, .height = height}, {.width = 8, .height = 8},
                                      retropp::ContentKind::Tileset, retropp::ReadOrder::LeftRightThenDown, count),
        .kind = retropp::ContentKind::Tileset,
    };
}

// The real maps, with the sheets, palettes, font, and borders as handles the test makes up. The config's
// world points at the maps, so the assets outlive it.
zorlduh::Assets headlessAssets() {
    zorlduh::Assets assets;
    assets.terrain = tileset(retropp::AtlasId{7}, 56, 8);
    assets.forest = tileset(retropp::AtlasId{9}, 32, 8);
    assets.overlay = tileset(retropp::AtlasId{11}, 32, 8);
    assets.glyphs = tileset(retropp::AtlasId{13}, 128, 24, 43);
    assets.palettes.text = retropp::PaletteId{2};
    assets.palettes.shadow = retropp::PaletteId{4};
    assets.font = TextKit::Font{.sheet = assets.glyphs,
                                .glyphs = zorlduh::kGlyphOrder,
                                .palette = assets.palettes.text,
                                .shadow = assets.palettes.shadow};
    assets.borders = zorlduh::Borders{
        .wood = {.sheet = tileset(retropp::AtlasId{15}, 24, 32, 10), .palette = retropp::PaletteId{3}},
        .stone = {.sheet = tileset(retropp::AtlasId{17}, 24, 32, 10), .palette = retropp::PaletteId{5}},
        .plain = {.sheet = tileset(retropp::AtlasId{19}, 24, 32, 10), .palette = retropp::PaletteId{6}},
    };
    assets.selectedFont = assets.font;
    assets.dimFont = assets.font;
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

Vec2i plus(Vec2i a, Vec2i b) { return {a.x + b.x, a.y + b.y}; }

// The heart each of the meter's three sprites shows, by its tile.
std::array<Heart, 3> shown(const LayerKit::Sprites& meter, const zorlduh::Assets& assets) {
    std::array<Heart, 3> hearts{};
    for (std::size_t i = 0; i < 3; ++i) {
        for (const Heart heart : {Heart::Full, Heart::Half, Heart::Empty}) {
            if (meter.at(i).tile == assets.hearts[static_cast<std::size_t>(heart)].tile) {
                hearts[i] = heart;
            }
        }
    }
    return hearts;
}

// A new game with the hero put in the lake at `at`, as the combat tests do: the camera comes into the lake on
// the first tick, which wakes the enemies; after the second both are stood where they are by their Heading
// until the wander's second leg, 40 ticks after the lake came into view.
class Hud : public ::testing::Test {
protected:
    const zorlduh::Assets assets = headlessAssets();
    const zorlduh::Config config = headlessConfig(assets);
    zorlduh::GameState state = zorlduh::newGame(config);

    ActorKit::Actors& actors() { return state.scene.actors(); }
    ActorKit::Id enemy(std::size_t n) { return state.scene.actor(zorlduh::kEnemyNames[n]).id(); }
    Vec2i heroAt() { return actors().position(state.hero); }
    LayerKit::Sprites meter() { return zorlduh::HeartMeter(state, assets); }

    void tick(const zorlduh::Input& input = {}) { zorlduh::tick(state, input, config); }
    void run(int ticks, const zorlduh::Input& input = {}) {
        for (int n = 0; n < ticks; ++n) {
            tick(input);
        }
    }

    void enter(Vec2i at) {
        actors().moveTo(state.hero, kLake, at);
        run(2);
        for (std::size_t n = 0; n < zorlduh::kEnemyNames.size(); ++n) {
            actors().set(enemy(n), zorlduh::Heading, Dir::None);
        }
    }

    // Kills `target` with two swings, putting it 16 px to the right of the hero, which faces right, before
    // each. Returns where the enemy stood on the last tick it was in the world.
    Vec2i kill(ActorKit::Id target) {
        Vec2i last{};
        for (int swing = 0; swing < 2; ++swing) {
            actors().moveTo(target, kLake, plus(heroAt(), {16, 0}));
            tick(zorlduh::Input{.attack = true});
            for (int n = 1; n <= 12; ++n) {
                if (actors().has(target)) {
                    last = actors().position(target);
                }
                tick();
            }
        }
        return last;
    }

    // The actors in the world now and absent from `before`.
    std::vector<ActorKit::Id> newActors(const std::vector<ActorKit::Id>& before) {
        std::vector<ActorKit::Id> added;
        for (const ActorKit::Id id : actors().ids()) {
            if (std::find(before.begin(), before.end(), id) == before.end()) {
                added.push_back(id);
            }
        }
        return added;
    }

    std::vector<ActorKit::Id> ids() { return {actors().ids().begin(), actors().ids().end()}; }

    // A new game's hero in the lake, facing right, and enemy 1 killed: the heart it leaves.
    ActorKit::Id heartFromAKill() {
        enter({120, 96});
        tick(holding(Dir::Right));
        const std::vector<ActorKit::Id> before = ids();
        kill(enemy(1));
        const std::vector<ActorKit::Id> added = newActors(before);
        return added.size() == 1 ? added[0] : ActorKit::kNoId;
    }

    // Walks the hero right until `heart` is gone, 100 ticks at most. Returns the PickupTaken events seen.
    int walkOnto(ActorKit::Id heart) {
        int taken = 0;
        for (int n = 0; n < 100 && actors().has(heart); ++n) {
            tick(holding(Dir::Right));
            taken += count<zorlduh::PickupTaken>(state);
        }
        tick();
        return taken + count<zorlduh::PickupTaken>(state);
    }

    // The sprite of `id` among the lake's actor-slot sprites, as ActorKit reports them for the scene's
    // "scene:actors" layer, or null. The lake is the current area, so its pixels are the layer's. A walker's
    // frame resolves through a renderer, so they are read from a copy with every other actor in the lake
    // moved to the cave.
    std::optional<retropp::Sprite> drawnActor(ActorKit::Id id) {
        zorlduh::GameState copy = state;
        ActorKit::Actors& others = copy.scene.actors();
        const WorldKit::Place cave{.layout = Layout::Overworld, .area = Area::Cave};
        for (const ActorKit::Id other : ids()) {
            if (other != id && others.place(other) == kLake) {
                others.moveTo(other, cave, {16, 16});
            }
        }
        const std::string key = others.key(id);
        for (const retropp::Sprite& sprite :
             ActorKit::Sprites(others, copy.scene.config(), kLake, zorlduh::kActorSlot, copy)) {
            if (std::string_view(sprite.key) == key) {
                return sprite;
            }
        }
        return std::nullopt;
    }

    // How many actors but the hero are in the lake.
    static std::size_t inTheLake(zorlduh::GameState& game) {
        std::size_t n = 0;
        for (const ActorKit::Id id : game.scene.actors().ids()) {
            n += id != game.hero && game.scene.actors().place(id) == kLake ? 1 : 0;
        }
        return n;
    }
};

// ── The meter ─────────────────────────────────────────────────────────────────────────────────

// At six halves the meter is three full hearts on the strip's top row from x 8, 8 px apart, each an 8×8
// slot of the hearts sheet through the hearts palette.
TEST_F(Hud, SixHalvesAreThreeFullHeartsAcrossTheTopRow) {
    ASSERT_EQ(state.hearts, 6);
    const LayerKit::Sprites hearts = meter();
    ASSERT_EQ(hearts.size(), 3u);
    const std::array<std::string_view, 3> keys{"heart:0", "heart:1", "heart:2"};
    for (std::size_t i = 0; i < 3; ++i) {
        const retropp::Sprite& heart = hearts[i];
        EXPECT_EQ(std::string_view(heart.key), keys[i]) << i;
        EXPECT_EQ(heart.x, 8 + 8 * static_cast<int>(i)) << i;
        EXPECT_EQ(heart.y, 0) << i;
        EXPECT_EQ(heart.size, (retropp::AssetDimensions{.width = 8, .height = 8})) << i;
        EXPECT_EQ(heart.atlas, assets.hearts.atlasId) << i;
        EXPECT_EQ(heart.tile, assets.hearts[static_cast<std::size_t>(Heart::Full)].tile) << i;
        EXPECT_EQ(heart.palette, assets.palettes.hearts) << i;
    }
}

// Each heart is two halves, filled from the left.
TEST_F(Hud, TheMeterShowsTheHeartsInHalfHeartStepsFilledFromTheLeft) {
    struct Case {
        int halves;
        std::array<Heart, 3> hearts;
    };
    for (const Case& c : {
             Case{5, {Heart::Full, Heart::Full, Heart::Half}},
             Case{4, {Heart::Full, Heart::Full, Heart::Empty}},
             Case{3, {Heart::Full, Heart::Half, Heart::Empty}},
             Case{2, {Heart::Full, Heart::Empty, Heart::Empty}},
             Case{1, {Heart::Half, Heart::Empty, Heart::Empty}},
             Case{0, {Heart::Empty, Heart::Empty, Heart::Empty}},
         }) {
        state.hearts = c.halves;
        EXPECT_EQ(shown(meter(), assets), c.hearts) << c.halves;
    }
}

// An enemy's touch takes half a heart two ticks after it meets the hero, and the meter shows the third heart
// half full from then.
TEST_F(Hud, ATouchIsSeenInTheMeterAsTheThirdHeartHalfFull) {
    enter({5, 24});
    actors().moveTo(enemy(0), kLake, {13, 24});
    tick();
    ASSERT_EQ(count<zorlduh::PlayerHurt>(state), 1);
    tick();
    EXPECT_EQ(shown(meter(), assets), (std::array{Heart::Full, Heart::Full, Heart::Full}));
    tick();
    ASSERT_EQ(state.hearts, 5);
    EXPECT_EQ(shown(meter(), assets), (std::array{Heart::Full, Heart::Full, Heart::Half}));
}

// On the game-over screen the meter stands at three empty hearts.
TEST_F(Hud, OnTheGameOverScreenTheMeterIsThreeEmptyHearts) {
    enter({5, 24});
    state.hearts = 1;
    actors().moveTo(enemy(0), kLake, {13, 24});
    run(3);
    ASSERT_EQ(state.screen, zorlduh::Screen::GameOver);
    for (int n = 0; n < 30; ++n) {
        EXPECT_EQ(shown(meter(), assets), (std::array{Heart::Empty, Heart::Empty, Heart::Empty})) << n;
        tick();
    }
}

// ── The heart an enemy leaves ─────────────────────────────────────────────────────────────────

// On the tick a killed enemy leaves the world, one new actor stands in the lake 4 px right of and below where
// the enemy stood: 8×8, reported among the lake's actor-slot sprites as the full heart. The other enemy is
// untouched, and killing it leaves a second heart.
TEST_F(Hud, AKillLeavesAHeartWhereTheEnemyStood) {
    enter({120, 96});
    tick(holding(Dir::Right));
    const ActorKit::Id target = enemy(1);
    const ActorKit::Id other = enemy(0);
    const std::vector<ActorKit::Id> before = ids();
    const Vec2i stood = kill(target);
    ASSERT_FALSE(actors().has(target));
    const std::vector<ActorKit::Id> added = newActors(before);
    ASSERT_EQ(added.size(), 1u);
    const ActorKit::Id heart = added[0];
    EXPECT_EQ(actors().place(heart), kLake);
    EXPECT_EQ(actors().position(heart), plus(stood, {4, 4}));
    EXPECT_EQ(actors().box(heart), (IntRect{.x = stood.x + 4, .y = stood.y + 4, .width = 8, .height = 8}));
    const std::optional<retropp::Sprite> drawn = drawnActor(heart);
    ASSERT_TRUE(drawn.has_value());
    EXPECT_EQ(drawn->x, stood.x + 4);
    EXPECT_EQ(drawn->y, stood.y + 4);
    EXPECT_EQ(drawn->size, (retropp::AssetDimensions{.width = 8, .height = 8}));
    EXPECT_EQ(drawn->atlas, assets.hearts.atlasId);
    EXPECT_EQ(drawn->tile, assets.hearts[static_cast<std::size_t>(Heart::Full)].tile);
    EXPECT_EQ(drawn->palette, assets.palettes.hearts);
    ASSERT_TRUE(actors().has(other));
    EXPECT_EQ(actors().get(other, zorlduh::Health), 2);

    const std::vector<ActorKit::Id> withOne = ids();
    const Vec2i stoodToo = kill(other);
    const std::vector<ActorKit::Id> second = newActors(withOne);
    ASSERT_EQ(second.size(), 1u);
    EXPECT_EQ(actors().position(second[0]), plus(stoodToo, {4, 4}));
    EXPECT_TRUE(actors().has(heart));
}

// From three halves, walking onto the heart takes it: the hearts go to five, the game hears PickupTaken once,
// and the heart is gone.
TEST_F(Hud, WalkingOntoTheHeartGivesBackAWholeHeart) {
    const ActorKit::Id heart = heartFromAKill();
    ASSERT_NE(heart, ActorKit::kNoId);
    state.hearts = 3;
    EXPECT_EQ(walkOnto(heart), 1);
    EXPECT_FALSE(actors().has(heart));
    EXPECT_EQ(state.hearts, 5);
    EXPECT_EQ(shown(meter(), assets), (std::array{Heart::Full, Heart::Full, Heart::Half}));
}

// A heart raises the hearts to six at most: from five to six, and at six it is taken all the same and the
// hearts stay at six.
TEST_F(Hud, AHeartRaisesTheHeartsToSixAtMostAndIsTakenAtFullHeartsAllTheSame) {
    const ActorKit::Id heart = heartFromAKill();
    ASSERT_NE(heart, ActorKit::kNoId);
    const zorlduh::GameState start = state;
    for (const int from : {5, 6}) {
        state = start;
        state.hearts = from;
        EXPECT_EQ(walkOnto(heart), 1) << from;
        EXPECT_FALSE(actors().has(heart)) << from;
        EXPECT_EQ(state.hearts, 6) << from;
    }
}

// An enemy standing on the heart and walked across it leaves it lying where it is. The hero stands across the
// lake, out of the enemy's reach.
TEST_F(Hud, AnEnemyWalkedOverTheHeartLeavesIt) {
    const ActorKit::Id heart = heartFromAKill();
    ASSERT_NE(heart, ActorKit::kNoId);
    state.hearts = 3;
    actors().moveTo(state.hero, kLake, {16, 24});
    const Vec2i lies = actors().position(heart);
    for (int dx = -12; dx <= 12; ++dx) {
        actors().moveTo(enemy(0), kLake, plus(lies, {dx - 4, -4}));
        tick();
        EXPECT_EQ(count<zorlduh::PickupTaken>(state), 0) << dx;
    }
    ASSERT_TRUE(actors().has(heart));
    EXPECT_EQ(actors().position(heart), lies);
    EXPECT_EQ(state.hearts, 3);
}

// The new game after game over, and the one TITLE starts, clear the hearts away: the lake holds what a new
// game's lake holds.
TEST_F(Hud, ANewGameClearsTheHeartsFromTheLake) {
    const zorlduh::GameState fresh = zorlduh::newGame(config);
    zorlduh::GameState freshCopy = fresh;
    const std::size_t lake = inTheLake(freshCopy);
    const ActorKit::Id heart = heartFromAKill();
    ASSERT_NE(heart, ActorKit::kNoId);
    ASSERT_EQ(inTheLake(state), lake);  // the heart in place of the enemy killed
    const zorlduh::GameState withAHeart = state;

    state.hearts = 1;
    actors().moveTo(enemy(0), kLake, plus(heroAt(), {8, 0}));
    for (int n = 0; n < 10 && state.screen == zorlduh::Screen::Playing; ++n) {
        tick();
    }
    ASSERT_EQ(state.screen, zorlduh::Screen::GameOver);
    run(60);
    ASSERT_EQ(state.screen, zorlduh::Screen::Playing);
    EXPECT_FALSE(actors().has(heart));
    EXPECT_EQ(inTheLake(state), lake);
    EXPECT_TRUE(actors().has(enemy(1)));

    state = withAHeart;
    zorlduh::returnToTitle(state, config);
    EXPECT_FALSE(actors().has(heart));
    EXPECT_EQ(inTheLake(state), lake);
    EXPECT_TRUE(actors().has(enemy(1)));
}

// A copy taken with a heart lying in the lake takes it as the original does: given the same input, the same
// hearts, the same actors, and the same PickupTaken events tick for tick.
TEST_F(Hud, ACopiedStateTakesTheHeartAsTheOriginalDoes) {
    const ActorKit::Id heart = heartFromAKill();
    ASSERT_NE(heart, ActorKit::kNoId);
    state.hearts = 3;
    zorlduh::GameState copy = state;
    int taken = 0;
    for (int n = 0; n < 60; ++n) {
        tick(holding(Dir::Right));
        zorlduh::tick(copy, holding(Dir::Right), config);
        taken += count<zorlduh::PickupTaken>(state);
        EXPECT_EQ(copy.hearts, state.hearts) << n;
        EXPECT_EQ(count<zorlduh::PickupTaken>(copy), count<zorlduh::PickupTaken>(state)) << n;
        EXPECT_EQ(copy.scene.actors().has(heart), actors().has(heart)) << n;
        EXPECT_TRUE(std::ranges::equal(copy.scene.actors().ids(), actors().ids())) << n;
    }
    EXPECT_EQ(taken, 1);
    EXPECT_EQ(state.hearts, 5);
    copy.hearts = 1;
    EXPECT_EQ(state.hearts, 5);
}

// ── The strip ─────────────────────────────────────────────────────────────────────────────────

// The pixels a sprite draws. A glyph and its shadow draw within their cell less its last column and row,
// which the glyph sheet holds clear (test_assets.cpp); a heart draws its whole cell.
IntRect drawn(const retropp::Sprite& sprite) {
    const bool glyph = std::string_view(sprite.key).starts_with("area-name") ||
                       std::string_view(sprite.key).starts_with("coins");
    const int margin = glyph ? 1 : 0;
    return {.x = sprite.x, .y = sprite.y, .width = sprite.size.width - margin, .height = sprite.size.height - margin};
}

bool overlap(const IntRect& a, const IntRect& b) {
    return a.x < b.x + b.width && b.x < a.x + a.width && a.y < b.y + b.height && b.y < a.y + a.height;
}

// In the west wing, the longest area name, with 20 coins and the name typed out whole: the hearts, the coin
// count, and the name each lie inside the 160×16 strip, and every sprite of one is clear of every sprite of
// another.
TEST_F(Hud, TheHeartsTheCoinsAndTheLongestNameShareTheStripClearOfEachOther) {
    tick({.start = true});
    const auto choose = [&](const MenuKit::MenuInput& input) {
        for (int i = 0; i < 100 && state.pause.levels().back().animation.phase() != WindowKit::Phase::Open; ++i) {
            tick();
        }
        tick({.menu = input});
    };
    const auto pick = [&](int down) {
        for (int n = 0; n < down; ++n) {
            choose({.held = {.down = true}, .pressed = {.down = true}});
        }
        choose({.confirm = true});
    };
    pick(2);  // WARP
    pick(7);  // West Wing
    for (int i = 0; i < 100 && state.pause.showing(); ++i) {
        tick();
    }
    ASSERT_EQ(state.scene.camera().layout(), Layout::DungeonOne);
    ASSERT_EQ(state.scene.camera().area(), zorlduh::Room::WestWing);
    state.coins = 20;
    run(40);
    ASSERT_TRUE(state.nameReveal.done(9));

    const std::array<LayerKit::Sprites, 3> components{zorlduh::AreaName(state, assets),
                                                      zorlduh::CoinCount(state, assets), meter()};
    ASSERT_EQ(components[0].size(), 2u * 8);  // "West Wing": eight glyphs, each with its shadow
    ASSERT_EQ(components[1].size(), 2u * 7);  // "COINS 20": seven glyphs, each with its shadow
    ASSERT_EQ(components[2].size(), 3u);
    const IntRect strip{.x = 0, .y = 0, .width = zorlduh::kPlayAreaWidth, .height = zorlduh::kHudHeight};
    for (std::size_t a = 0; a < components.size(); ++a) {
        for (const retropp::Sprite& sprite : components[a]) {
            const IntRect box = drawn(sprite);
            EXPECT_GE(box.x, strip.x) << std::string_view(sprite.key);
            EXPECT_GE(box.y, strip.y) << std::string_view(sprite.key);
            EXPECT_LE(box.x + box.width, strip.x + strip.width) << std::string_view(sprite.key);
            EXPECT_LE(box.y + box.height, strip.y + strip.height) << std::string_view(sprite.key);
            for (std::size_t b = a + 1; b < components.size(); ++b) {
                for (const retropp::Sprite& other : components[b]) {
                    EXPECT_FALSE(overlap(box, drawn(other))) << std::string_view(sprite.key) << " " << std::string_view(other.key);
                }
            }
        }
    }
}

}  // namespace
