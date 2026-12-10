// The guarded gate across the field's forest path, over the real maps: the field's cast at its places, the
// two chests, the guard's beat, his blocking, talking to him with and without the pass, the pressure plate
// and its alarm, the alarm and the guard, the gate solid until he stands aside, a new game, and a copied
// state. Headless: the maps are decoded from the bytes baked into the test binary, and the sheets, font,
// and borders are handles the test makes up.

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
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

#include "ActorKit/actor.h"
#include "ActorKit/sprites.h"
#include "TextKit/font.h"
#include "TopDownMovement/walker.h"
#include "WorldKit/area.h"
#include "WorldKit/camera.h"

#include "assets/assets.h"
#include "config/config.h"
#include "game/areas.h"
#include "game/gate.h"
#include "game/scripting.h"
#include "game/sim.h"
#include "render/coin_count.h"
#include "render/layers.h"
#include "render/layout.h"

#include "gate_sheets.h"

namespace {

using retropp::Dir;
using retropp::Vec2i;
using zorlduh::Area;
using zorlduh::Layout;

constexpr WorldKit::Place kField{.layout = Layout::Overworld, .area = Area::Field};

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
    return assets;
}

// The game's config, with the game's engine config active: the scene times its scripts' waits by it.
zorlduh::Config headlessConfig(const zorlduh::Assets& assets) {
    retropp::EngineConfig::setActive(zorlduh::engineConfig());
    return zorlduh::gameConfig(assets, zorlduh::kView, zorlduh::kAreaDepths, zorlduh::kDialogBox,
                               zorlduh::kMenuBoxes);
}

TopDownMovement::DirectionalInput Hold(TopDownMovement::Directions held) {
    return TopDownMovement::DirectionalInput{.held = held, .pressed = held};
}

// Ticks `count` times holding `held`.
void run(zorlduh::GameState& state, const zorlduh::Config& config, TopDownMovement::Directions held, int count) {
    for (int i = 0; i < count; ++i) {
        zorlduh::tick(state, zorlduh::Input{.move = Hold(held)}, config);
    }
}

// A new game walked down the meadow's south road into the field: the hero at (72, 4), the camera's
// coming into the field starting the guard's beat.
zorlduh::GameState inTheField(const zorlduh::Config& config) {
    zorlduh::GameState state = zorlduh::newGame(config);
    run(state, config, {.down = true}, 60 + 32);
    return state;
}

ActorKit::Id idOf(zorlduh::GameState& state, std::string_view name) {
    return state.scene.actor(name).id();
}

Vec2i heroAt(const zorlduh::GameState& state) {
    return state.scene.actors().position(state.hero);
}

Vec2i guardAt(zorlduh::GameState& state) {
    return state.scene.actors().position(idOf(state, zorlduh::kGuardName));
}

// Puts the hero at `at` in the field.
void placeHero(zorlduh::GameState& state, Vec2i at) {
    state.scene.actors().moveTo(state.hero, kField, at);
}

// The sprite the scene reports for actor `id` at `slot`, if any. A walker's frame resolves through a
// renderer, so the sprites are read from a copy of the state with the hero and the guard, the two walkers,
// moved to the cave.
std::optional<retropp::Sprite> spriteOf(const zorlduh::GameState& state, ActorKit::Id id, std::string_view slot) {
    zorlduh::GameState copy = state;
    ActorKit::Actors& actors = copy.scene.actors();
    const WorldKit::Place cave{.layout = Layout::Overworld, .area = Area::Cave};
    actors.moveTo(copy.hero, cave, {.x = 40, .y = 40});
    actors.moveTo(copy.scene.actor(zorlduh::kGuardName).id(), cave, {.x = 60, .y = 40});
    for (const retropp::Sprite& sprite :
         ActorKit::Sprites(actors, copy.scene.config(), actors.place(id), slot, copy)) {
        if (std::string_view(sprite.key) == actors.key(id)) {
            return sprite;
        }
    }
    return std::nullopt;
}

// The tile of slot `slot` of `sheet`.
std::uint16_t tileOf(const retropp::AtlasManifest& sheet, std::size_t slot) {
    return sheet.slots.at(slot).tile;
}

// Presses Interact, then plays out every message the press brings: Interact on every other tick while a
// message shows or waits, until ten ticks pass with the box closed and the queue empty. Returns each
// message's text in the order shown, its lines joined again by spaces.
std::vector<std::string> pressAndRead(zorlduh::GameState& state, const zorlduh::Config& config) {
    std::vector<std::string> shown;
    zorlduh::tick(state, zorlduh::Input{.interact = true}, config);
    bool wasShowing = false;
    int quiet = 0;
    for (int i = 0; i < 2000 && quiet < 10; ++i) {
        const bool showing = state.dialog.showing();
        if (showing && !wasShowing) {
            std::string text{state.dialog.text()};
            std::replace(text.begin(), text.end(), '\n', ' ');
            shown.push_back(std::move(text));
        }
        wasShowing = showing;
        quiet = showing || !state.messages.empty() ? 0 : quiet + 1;
        zorlduh::tick(state, zorlduh::Input{.interact = showing && i % 2 == 0}, config);
    }
    return shown;
}

// The hero against the guard's top, level with him: the hero first above him at his column, the ticks for
// his blocking to bring him level, then a walk down until the hero stops against him, facing down.
void againstTheGuard(zorlduh::GameState& state, const zorlduh::Config& config, int column) {
    placeHero(state, {.x = column, .y = 80});
    run(state, config, {}, 30);
    run(state, config, {.down = true}, 30);
}

// ── The field's cast ──────────────────────────────────────────────────────────────────────────

TEST(Gate, TheFieldHoldsTheGuardTheChestsThePlateAndTheGateAtTheirPlaces) {
    const zorlduh::Assets assets = headlessAssets();
    const zorlduh::Config config = headlessConfig(assets);
    zorlduh::GameState state = zorlduh::newGame(config);
    const ActorKit::Actors& actors = state.scene.actors();
    const struct {
        std::string_view name;
        Vec2i at;
    } cast[] = {{zorlduh::kGuardName, zorlduh::kGuardStart},
                {zorlduh::kPassChestName, zorlduh::kPassChestAt},
                {zorlduh::kCoinChestName, zorlduh::kCoinChestAt},
                {zorlduh::kPlateName, zorlduh::kPlateAt},
                {zorlduh::kGateName, {zorlduh::kGateLeft, zorlduh::kGateY}}};
    for (const auto& member : cast) {
        const ActorKit::Id id = idOf(state, member.name);
        EXPECT_EQ(actors.place(id), kField) << member.name;
        EXPECT_EQ(actors.position(id), member.at) << member.name;
    }
    // The gate covers the forest path's four doorway cells.
    EXPECT_EQ(actors.box(idOf(state, zorlduh::kGateName)),
              (retropp::IntRect{zorlduh::kGateLeft, zorlduh::kGateY, zorlduh::kGateRight - zorlduh::kGateLeft, 8}));
    // Every area has the underfoot slot at its own depth, under the actors.
    for (std::size_t l = 0; l < config.world.layouts.size(); ++l) {
        for (std::size_t a = 0; a < config.world.layouts[l].areas.size(); ++a) {
            const WorldKit::Place place{.layout = static_cast<int>(l), .area = static_cast<int>(a)};
            EXPECT_EQ(WorldKit::ActorZ(config.world, place, zorlduh::kUnderfootSlot), zorlduh::kUnderfootSlotZ);
            EXPECT_EQ(WorldKit::ActorZ(config.world, place, zorlduh::kActorSlot), zorlduh::kActorsZ);
        }
    }
    // The plate is drawn at the underfoot slot; the rest of the cast at the actors'.
    EXPECT_TRUE(spriteOf(state, idOf(state, zorlduh::kPlateName), zorlduh::kUnderfootSlot).has_value());
    EXPECT_FALSE(spriteOf(state, idOf(state, zorlduh::kPlateName), zorlduh::kActorSlot).has_value());
    EXPECT_TRUE(spriteOf(state, idOf(state, zorlduh::kGateName), zorlduh::kActorSlot).has_value());
}

// ── The chests ────────────────────────────────────────────────────────────────────────────────

TEST(Gate, ThePassChestOpensOnceFromBelowAndGivesThePass) {
    const zorlduh::Assets assets = headlessAssets();
    const zorlduh::Config config = headlessConfig(assets);
    zorlduh::GameState state = inTheField(config);
    const ActorKit::Id chest = idOf(state, zorlduh::kPassChestName);
    const auto look = [&] { return spriteOf(state, chest, zorlduh::kActorSlot).value().tile; };
    const auto slot = [&](zorlduh::ChestLook which) { return tileOf(assets.chest, static_cast<std::size_t>(which)); };
    EXPECT_EQ(look(), slot(zorlduh::ChestLook::Shut));

    // From its right side, facing left: the chest stays shut.
    placeHero(state, {.x = 30, .y = 4});
    run(state, config, {.left = true}, 4);
    EXPECT_EQ(state.scene.actors().facing(state.hero), Dir::Left);
    EXPECT_TRUE(pressAndRead(state, config).empty());
    EXPECT_FALSE(state.hasPass);
    EXPECT_FALSE(state.passChestOpen);

    // From below, facing up: the pass, its message, the open lid.
    placeHero(state, {.x = 16, .y = 20});
    run(state, config, {.up = true}, 8);
    EXPECT_EQ(heroAt(state), (Vec2i{16, 16}));   // the box's top against the chest's bottom
    EXPECT_EQ(pressAndRead(state, config), std::vector<std::string>{std::string{zorlduh::kPassChestText}});
    EXPECT_TRUE(state.hasPass);
    EXPECT_TRUE(state.passChestOpen);
    EXPECT_EQ(look(), slot(zorlduh::ChestLook::Open));

    // Again: it stays as it is.
    EXPECT_TRUE(pressAndRead(state, config).empty());
}

TEST(Gate, TheCoinChestGivesTwentyCoinsOnceAndTheHudCountsThem) {
    const zorlduh::Assets assets = headlessAssets();
    const zorlduh::Config config = headlessConfig(assets);
    zorlduh::GameState state = inTheField(config);
    const auto glyphs = [&] {
        std::string text;
        for (const retropp::Sprite& sprite : zorlduh::CoinCount(state, assets)) {
            for (std::size_t n = 0; n < zorlduh::kGlyphOrder.size(); ++n) {
                if (sprite.tile == assets.font.sheet.slots[n].tile) {
                    text += zorlduh::kGlyphOrder[n];
                }
            }
        }
        return text;
    };
    EXPECT_EQ(state.coins, 0);
    EXPECT_EQ(glyphs(), "COINS0");   // the space is a gap between the glyphs

    placeHero(state, {.x = 208, .y = 20});
    run(state, config, {.up = true}, 8);
    EXPECT_EQ(pressAndRead(state, config), std::vector<std::string>{std::string{zorlduh::kCoinChestText}});
    EXPECT_EQ(state.coins, zorlduh::kCoinsInTheChest);
    EXPECT_TRUE(state.coinChestOpen);
    EXPECT_EQ(glyphs(), "COINS20");
    EXPECT_TRUE(pressAndRead(state, config).empty());
    EXPECT_EQ(state.coins, 20);
}

// ── The guard ─────────────────────────────────────────────────────────────────────────────────

// From the camera's coming into the field: right to the beat's right end, half a second there, left to its
// left end, half a second there, and round again, along his row. His position reads an end on the tick he
// arrives and through the 30 ticks of half a second at 60 Hz: 31 ticks.
TEST(Gate, TheGuardWalksHisBeatAndStandsHalfASecondAtEachEnd) {
    const zorlduh::Assets assets = headlessAssets();
    const zorlduh::Config config = headlessConfig(assets);
    zorlduh::GameState state = inTheField(config);
    std::vector<int> xs;
    for (int i = 0; i < 200; ++i) {
        run(state, config, {}, 1);
        xs.push_back(guardAt(state).x);
        EXPECT_EQ(guardAt(state).y, zorlduh::kGuardStart.y) << i;
        EXPECT_GE(xs.back(), zorlduh::kBeatLeft) << i;
        EXPECT_LE(xs.back(), zorlduh::kBeatRight) << i;
    }
    // Each run of ticks at one end, in order.
    std::vector<std::pair<int, int>> stands;
    for (std::size_t i = 0; i < xs.size(); ++i) {
        if (xs[i] == zorlduh::kBeatLeft || xs[i] == zorlduh::kBeatRight) {
            if (!stands.empty() && stands.back().first == xs[i] && i > 0 && xs[i - 1] == xs[i]) {
                ++stands.back().second;
            } else {
                stands.emplace_back(xs[i], 1);
            }
        }
    }
    ASSERT_GE(stands.size(), 3u);
    EXPECT_EQ(stands[1], (std::pair{zorlduh::kBeatRight, 31}));
    EXPECT_EQ(stands[2], (std::pair{zorlduh::kBeatLeft, 31}));
}

// The hero near: he walks along his row to stand level with the hero, held between his beat's ends. The hero
// gone: his beat carries on from where it was held — here, walking left.
TEST(Gate, TheGuardBlocksTheHeroNearbyAndHisBeatCarriesOnFromWhereItWasHeld) {
    const zorlduh::Assets assets = headlessAssets();
    const zorlduh::Config config = headlessConfig(assets);
    zorlduh::GameState state = inTheField(config);
    // Into his beat's walk left: right (16 ticks), the stand (30), and a few steps left.
    int ticks = 0;
    while (!(guardAt(state).x == zorlduh::kBeatRight - 4 && ticks > 40) && ticks < 200) {
        run(state, config, {}, 1);
        ++ticks;
    }
    ASSERT_EQ(guardAt(state).x, zorlduh::kBeatRight - 4);

    // The hero far right of the beat, within reach: he walks right to its end and holds there.
    placeHero(state, {.x = 150, .y = 80});
    run(state, config, {}, 20);
    EXPECT_EQ(guardAt(state).x, zorlduh::kBeatRight);
    // The hero over his beat's left half: he follows, level with the hero.
    placeHero(state, {.x = 110, .y = 80});
    run(state, config, {}, 20);
    EXPECT_EQ(guardAt(state).x, 110);
    // The hero far left: he stops at the beat's left end.
    placeHero(state, {.x = 60, .y = 80});
    run(state, config, {}, 20);
    EXPECT_EQ(guardAt(state).x, zorlduh::kBeatLeft);

    // The hero walks to the right end and leaves: the beat carries on walking left — from the right end,
    // since it was walking left — rather than standing there as a fresh start would.
    placeHero(state, {.x = 150, .y = 80});
    run(state, config, {}, 20);
    ASSERT_EQ(guardAt(state).x, zorlduh::kBeatRight);
    placeHero(state, {.x = 200, .y = 4});
    run(state, config, {}, 3);
    EXPECT_LT(guardAt(state).x, zorlduh::kBeatRight);
}

// Without the pass he turns to the hero and stays where he is: "Move along." twice, then louder.
TEST(Gate, TalkingWithoutThePassHeTurnsToTheHeroAndSaysMoveAlongLouderTheThirdTime) {
    const zorlduh::Assets assets = headlessAssets();
    const zorlduh::Config config = headlessConfig(assets);
    zorlduh::GameState state = inTheField(config);
    const ActorKit::Id guard = idOf(state, zorlduh::kGuardName);
    againstTheGuard(state, config, 112);
    ASSERT_EQ(heroAt(state), (Vec2i{112, 96}));   // the hero's box bottom against the guard's top
    ASSERT_EQ(guardAt(state), (Vec2i{112, zorlduh::kGuardStart.y}));

    const std::vector<std::string> moveAlong{std::string{zorlduh::kMoveAlongText}};
    EXPECT_EQ(pressAndRead(state, config), moveAlong);
    EXPECT_EQ(state.scene.actors().facing(guard), Dir::Up);
    EXPECT_EQ(guardAt(state), (Vec2i{112, zorlduh::kGuardStart.y}));
    EXPECT_EQ(pressAndRead(state, config), moveAlong);
    EXPECT_EQ(pressAndRead(state, config), std::vector<std::string>{std::string{zorlduh::kLouderText}});
    EXPECT_EQ(state.scene.actors().get(guard, zorlduh::Pesters), 3);
    EXPECT_EQ(heroAt(state), (Vec2i{112, 96}));
}

// ── The plate and the alarm ───────────────────────────────────────────────────────────────────

// Pressed while the hero stands on it, up after; the alarm up for five seconds from the first touch, a
// second touch while it is up leaving its end where it was.
TEST(Gate, ThePlateIsPressedWhileStoodOnAndRaisesTheAlarmForFiveSeconds) {
    const zorlduh::Assets assets = headlessAssets();
    const zorlduh::Config config = headlessConfig(assets);
    zorlduh::GameState state = inTheField(config);
    const ActorKit::Id plate = idOf(state, zorlduh::kPlateName);
    const auto look = [&] { return spriteOf(state, plate, zorlduh::kUnderfootSlot).value().tile; };
    const auto slot = [&](zorlduh::PlateLook which) { return tileOf(assets.plate, static_cast<std::size_t>(which)); };
    EXPECT_EQ(look(), slot(zorlduh::PlateLook::Up));

    // Walk right onto it, stand, off, back on within the five seconds, off again, and wait: count the ticks
    // after which the alarm is up.
    placeHero(state, {.x = 30, .y = 92});
    int raised = 0;
    const auto step = [&](TopDownMovement::Directions held, int count) {
        for (int i = 0; i < count; ++i) {
            run(state, config, held, 1);
            raised += state.alarmRaised ? 1 : 0;
        }
    };
    step({.right = true}, 30);
    ASSERT_TRUE(state.alarmRaised);
    EXPECT_EQ(look(), slot(zorlduh::PlateLook::Pressed));
    step({.left = true}, 30);
    EXPECT_EQ(look(), slot(zorlduh::PlateLook::Up));
    step({.right = true}, 30);
    EXPECT_EQ(look(), slot(zorlduh::PlateLook::Pressed));
    step({.left = true}, 30);
    step({}, 400);
    EXPECT_FALSE(state.alarmRaised);
    EXPECT_EQ(raised, 300);
}

// The alarm sets him blocking however far the hero is; when it ends, his beat starts over, walking right.
TEST(Gate, TheAlarmSetsTheGuardBlockingFromAfarAndItsEndStartsHisBeatOver) {
    const zorlduh::Assets assets = headlessAssets();
    const zorlduh::Config config = headlessConfig(assets);
    zorlduh::GameState state = inTheField(config);
    // At the beat's right end.
    int ticks = 0;
    while (guardAt(state).x != zorlduh::kBeatRight && ticks < 100) {
        run(state, config, {}, 1);
        ++ticks;
    }
    // Onto the plate and away to the field's far left, out of his reach.
    placeHero(state, {.x = 66, .y = 92});
    run(state, config, {}, 2);
    ASSERT_TRUE(state.alarmRaised);
    placeHero(state, {.x = 16, .y = 60});
    run(state, config, {}, 30);
    EXPECT_EQ(guardAt(state).x, zorlduh::kBeatLeft);   // level with the hero, held at his beat's end
    EXPECT_GE(heroAt(state).x - guardAt(state).x, -100);

    while (state.alarmRaised) {
        run(state, config, {}, 1);
    }
    run(state, config, {}, 4);
    EXPECT_GT(guardAt(state).x, zorlduh::kBeatLeft);   // walking right: the beat from its first step
}

// While the alarm is up, talking to him brings his alarm first, then "Move along.".
TEST(Gate, TalkingWhileTheAlarmIsUpHeSaysSoFirstThenMoveAlong) {
    const zorlduh::Assets assets = headlessAssets();
    const zorlduh::Config config = headlessConfig(assets);
    zorlduh::GameState state = inTheField(config);
    placeHero(state, {.x = 66, .y = 92});
    run(state, config, {}, 2);
    ASSERT_TRUE(state.alarmRaised);
    againstTheGuard(state, config, 112);
    ASSERT_TRUE(state.alarmRaised);
    EXPECT_EQ(pressAndRead(state, config),
              (std::vector<std::string>{std::string{zorlduh::kAlarmText}, std::string{zorlduh::kMoveAlongText}}));
}

// ── The gate ──────────────────────────────────────────────────────────────────────────────────

TEST(Gate, TheGateIsSolidAndShutWhileTheGuardGuardsIt) {
    const zorlduh::Assets assets = headlessAssets();
    const zorlduh::Config config = headlessConfig(assets);
    zorlduh::GameState state = inTheField(config);
    const ActorKit::Id gate = idOf(state, zorlduh::kGateName);
    EXPECT_EQ(spriteOf(state, gate, zorlduh::kActorSlot).value().tile,
              tileOf(assets.gate, static_cast<std::size_t>(zorlduh::GateLook::Shut)));
    // The guard out of the way and held there: the hero walking down the path stops against the gate.
    const ActorKit::Id guard = idOf(state, zorlduh::kGuardName);
    state.scene.actors().moveTo(guard, kField, {.x = 200, .y = 60});
    state.scene.actor(guard).freeze();
    placeHero(state, {.x = 112, .y = 80});
    run(state, config, {.down = true}, 60);
    EXPECT_EQ(state.scene.actors().box(state.hero).y + state.scene.actors().box(state.hero).height, zorlduh::kGateY);
    EXPECT_EQ(state.scene.camera().area(), Area::Field);
}

// With the pass he lets the hero through: he says so, walks aside away from the hero, the gate opens, and the
// hero walks down the path into the forest. Back in the field, he stays aside.
TEST(Gate, WithThePassHeStepsAsideAwayFromTheHeroAndTheGateOpensForGood) {
    const zorlduh::Assets assets = headlessAssets();
    const zorlduh::Config config = headlessConfig(assets);
    zorlduh::GameState state = inTheField(config);
    const ActorKit::Id gate = idOf(state, zorlduh::kGateName);
    state.hasPass = true;
    againstTheGuard(state, config, 112);
    ASSERT_EQ(guardAt(state).x, 112);
    EXPECT_EQ(pressAndRead(state, config), std::vector<std::string>{std::string{zorlduh::kPassText}});
    // The hero level with him: he walks left, to the place aside on that side.
    run(state, config, {}, 40);
    EXPECT_EQ(guardAt(state), (Vec2i{zorlduh::kAsideLeft, zorlduh::kGuardStart.y}));
    EXPECT_TRUE(state.guardAside);
    EXPECT_EQ(spriteOf(state, gate, zorlduh::kActorSlot).value().tile,
              tileOf(assets.gate, static_cast<std::size_t>(zorlduh::GateLook::Open)));

    // Down through the open gate into the forest's edge.
    bool entered = false;
    for (int i = 0; i < 120 && !entered; ++i) {
        run(state, config, {.down = true}, 1);
        for (const zorlduh::GameEvent& event : state.events) {
            const auto* changed = std::get_if<zorlduh::AreaChanged>(&event);
            entered = entered || (changed != nullptr && changed->layout == Layout::SeamlessForest &&
                                  changed->area == zorlduh::Woods::Edge);
        }
    }
    EXPECT_TRUE(entered);

    // Back up into the field: he stays aside, his beat and his blocking stopped.
    run(state, config, {.up = true}, 60);
    ASSERT_EQ(state.scene.camera().area(), Area::Field);
    run(state, config, {}, 120);
    EXPECT_EQ(guardAt(state), (Vec2i{zorlduh::kAsideLeft, zorlduh::kGuardStart.y}));
}

// Talked to from the left, he steps aside to the right.
TEST(Gate, WithThePassTalkedToFromHisLeftHeStepsAsideToTheRight) {
    const zorlduh::Assets assets = headlessAssets();
    const zorlduh::Config config = headlessConfig(assets);
    zorlduh::GameState state = inTheField(config);
    state.hasPass = true;
    // The hero on his row at his left, his blocking bringing him to the beat's left end beside the hero.
    placeHero(state, {.x = 84, .y = zorlduh::kGuardStart.y});
    run(state, config, {}, 40);
    ASSERT_EQ(guardAt(state).x, zorlduh::kBeatLeft);
    run(state, config, {.right = true}, 10);
    EXPECT_EQ(pressAndRead(state, config), std::vector<std::string>{std::string{zorlduh::kPassText}});
    run(state, config, {}, 60);
    EXPECT_EQ(guardAt(state), (Vec2i{zorlduh::kAsideRight, zorlduh::kGuardStart.y}));
}

// ── A new game, a copy ────────────────────────────────────────────────────────────────────────

TEST(Gate, ANewGameClosesTheChestsAndShutsTheGate) {
    const zorlduh::Assets assets = headlessAssets();
    const zorlduh::Config config = headlessConfig(assets);
    zorlduh::GameState state = inTheField(config);
    state.hasPass = true;
    state.coins = 20;
    state.guardAside = true;
    state.alarmRaised = true;
    state.passChestOpen = true;
    state.coinChestOpen = true;
    zorlduh::returnToTitle(state, config);
    EXPECT_FALSE(state.hasPass);
    EXPECT_EQ(state.coins, 0);
    EXPECT_FALSE(state.guardAside);
    EXPECT_FALSE(state.alarmRaised);
    EXPECT_FALSE(state.passChestOpen);
    EXPECT_FALSE(state.coinChestOpen);
    EXPECT_EQ(spriteOf(state, idOf(state, zorlduh::kPassChestName), zorlduh::kActorSlot).value().tile,
              tileOf(assets.chest, static_cast<std::size_t>(zorlduh::ChestLook::Shut)));
    EXPECT_EQ(spriteOf(state, idOf(state, zorlduh::kGateName), zorlduh::kActorSlot).value().tile,
              tileOf(assets.gate, static_cast<std::size_t>(zorlduh::GateLook::Shut)));
    EXPECT_EQ(guardAt(state), zorlduh::kGuardStart);
}

TEST(Gate, ACopiedStateRunsOnByItself) {
    const zorlduh::Assets assets = headlessAssets();
    const zorlduh::Config config = headlessConfig(assets);
    zorlduh::GameState state = inTheField(config);
    run(state, config, {}, 10);
    zorlduh::GameState copy = state;
    const Vec2i at = guardAt(copy);
    run(state, config, {}, 40);
    EXPECT_EQ(guardAt(copy), at);
    EXPECT_NE(guardAt(state), at);
    run(copy, config, {}, 40);
    EXPECT_EQ(guardAt(copy), guardAt(state));
}

}  // namespace
