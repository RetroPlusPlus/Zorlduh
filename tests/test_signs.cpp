// The things the player reads: the meadow's wooden sign and the lake's stone rock over the real maps —
// where they stand, each an unseen actor on its cell, which one the hero faces from each side, reading
// one through the tick with the world held still while the message is up, the pages turned with Interact
// to the close, messages asked for together shown one after another, and the message box drawn in the
// border of what is read. No renderer is needed: the maps are decoded from the bytes baked into the test
// binary, and the sheets, font and borders are handles the test makes up.

#include <gtest/gtest.h>

#include <algorithm>
#include <span>
#include <string_view>
#include <variant>
#include <vector>

#include "retropp/atlas_manifest.h"
#include "retropp/draw_state.h"
#include "retropp/engine_config.h"
#include "retropp/geometry.h"
#include "retropp/image.h"
#include "retropp/input_actions.h"
#include "retropp/palette.h"

#include "ActorKit/sprites.h"
#include "ScriptKit/script_processor.h"
#include "TextKit/font.h"
#include "TopDownMovement/walker.h"
#include "WindowKit/animation.h"
#include "WindowKit/border.h"

#include "assets/assets.h"
#include "config/config.h"
#include "game/areas.h"
#include "game/gate.h"
#include "game/player.h"
#include "game/scripting.h"
#include "game/signs.h"
#include "game/sim.h"
#include "render/dialog.h"
#include "render/layers.h"
#include "render/layout.h"

#include "gate_sheets.h"

namespace {

using retropp::Dir;
using retropp::IntRect;
using retropp::Vec2i;
using zorlduh::Area;
using zorlduh::Layout;
using zorlduh::Material;
using zorlduh::WorldCell;

retropp::AtlasManifest tileset(retropp::AtlasId id, int width, int height, int count = 0) {
    return retropp::AtlasManifest{
        .atlasId = id,
        .slots = retropp::sliceLayout({.width = width, .height = height}, {.width = 8, .height = 8},
                                      retropp::ContentKind::Tileset, retropp::ReadOrder::LeftRightThenDown, count),
        .kind = retropp::ContentKind::Tileset,
    };
}

// The real maps, with the sheets, palettes, font and borders as handles the test makes up. The config's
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

// The game's config, with the game's engine config active: the scene times its scripts' waits, and the
// hero's walk animations are timed, by the active config.
zorlduh::Config headlessConfig(const zorlduh::Assets& assets) {
    retropp::EngineConfig::setActive(zorlduh::engineConfig());
    return zorlduh::gameConfig(assets, zorlduh::kView, zorlduh::kAreaDepths, zorlduh::kDialogBox,
                               zorlduh::kMenuBoxes);
}

TopDownMovement::DirectionalInput Hold(TopDownMovement::Directions held) {
    return TopDownMovement::DirectionalInput{.held = held, .pressed = held};
}

// The directions held to walk toward `facing`.
TopDownMovement::Directions toward(Dir facing) {
    return {.up = facing == Dir::Up, .down = facing == Dir::Down, .left = facing == Dir::Left,
            .right = facing == Dir::Right};
}

// A new game with the hero at `at` facing `facing`, in `area` of the overworld, the camera placed on it.
// The hero starts facing down; for another facing it stands one pixel short of `at` and walks the last
// pixel toward it in one tick, turning as it pushes.
zorlduh::GameState standing(const zorlduh::Config& config, Vec2i at, Dir facing, int area = Area::Meadow) {
    zorlduh::GameState state = zorlduh::newGame(config);
    Vec2i from = at;
    if (facing == Dir::Up) {
        from.y += 1;
    } else if (facing == Dir::Left) {
        from.x += 1;
    } else if (facing == Dir::Right) {
        from.x -= 1;
    }
    state.scene.actors().moveTo(state.hero, {.layout = Layout::Overworld, .area = area}, from);
    state.scene.camera() = WorldKit::Camera{Layout::Overworld, area};
    state.scene.camera().place(config.world, state.scene.actors().box(state.hero));
    if (facing != Dir::Down) {
        zorlduh::tick(state, zorlduh::Input{.move = Hold(toward(facing))}, config);
    }
    return state;
}

Vec2i heroAt(const zorlduh::GameState& state) {
    return state.scene.actors().position(state.hero);
}

// Ticks with nothing pressed until the message's box has opened.
void untilOpen(zorlduh::GameState& state, const zorlduh::Config& config) {
    for (int i = 0; i < 100 && state.dialog.animation.phase() != WindowKit::Phase::Open; ++i) {
        zorlduh::tick(state, zorlduh::Input{}, config);
    }
}

// Presses Interact, then ticks once with the pad idle: a script started by the press asks for its
// message on the tick after it, and the message opens that tick.
void pressInteract(zorlduh::GameState& state, const zorlduh::Config& config) {
    zorlduh::tick(state, zorlduh::Input{.interact = true}, config);
    zorlduh::tick(state, zorlduh::Input{}, config);
}

// Below the meadow's sign, cell (6, 4) — pixels 48–55 × 32–39: the box's top edge against the sign's
// bottom, its middle under the sign.
constexpr Vec2i kBelowTheSign{.x = 44, .y = 32};

// ── Where they stand ─────────────────────────────────────────────────────────────────────────

TEST(Signs, TheMeadowHasAWoodenSignAndTheLakeAStoneRockEachSolidOnItsMaps) {
    const std::span<const zorlduh::Sign> all = zorlduh::signs();
    ASSERT_EQ(all.size(), 8u);  // these two and the shrine's six
    EXPECT_EQ(all[0].area, Area::Meadow);
    EXPECT_EQ(all[0].cell, (Vec2i{6, 4}));
    EXPECT_EQ(all[0].material, Material::Wood);
    EXPECT_EQ(all[1].area, Area::Lake);
    EXPECT_EQ(all[1].cell, (Vec2i{28, 2}));
    EXPECT_EQ(all[1].material, Material::Stone);

    const zorlduh::Assets assets = headlessAssets();
    const zorlduh::Config config = headlessConfig(assets);
    const zorlduh::AreaMaps& meadow = assets.areas.overworld.meadow;
    const zorlduh::AreaMaps& lake = assets.areas.overworld.lake;
    EXPECT_EQ(meadow.tiles.at(6, 4), static_cast<std::uint16_t>(WorldCell::Sign));
    EXPECT_EQ(meadow.collision.at(6, 4), static_cast<std::uint16_t>(zorlduh::CollisionCell::Solid));
    EXPECT_EQ(lake.tiles.at(28, 2), static_cast<std::uint16_t>(WorldCell::Rock));
    EXPECT_EQ(lake.collision.at(28, 2), static_cast<std::uint16_t>(zorlduh::CollisionCell::Solid));
    // The player walking up into the sign stops against it.
    zorlduh::GameState state = standing(config, {.x = 44, .y = 48}, Dir::Up);
    for (int i = 0; i < 40; ++i) {
        zorlduh::tick(state, zorlduh::Input{.move = Hold({.up = true})}, config);
    }
    EXPECT_EQ(heroAt(state), kBelowTheSign);
}

TEST(Signs, EveryReadableThingIsAnUnseenActorOnItsCell) {
    const zorlduh::Assets assets = headlessAssets();
    const zorlduh::Config config = headlessConfig(assets);
    zorlduh::GameState state = zorlduh::newGame(config);
    // The hero and the lake's enemies wait in the cave, away from every readable thing: a walker's frame
    // resolves through a renderer, which the test leaves out.
    const WorldKit::Place cave{.layout = Layout::Overworld, .area = Area::Cave};
    state.scene.actors().moveTo(state.hero, cave, {.x = 40, .y = 40});
    state.scene.actors().moveTo(state.scene.actor("enemy-1").id(), cave, {.x = 16, .y = 16});
    state.scene.actors().moveTo(state.scene.actor("enemy-2").id(), cave, {.x = 64, .y = 16});
    const ActorKit::Actors& actors = state.scene.actors();
    std::size_t readable = 0;
    // The field's gate cast and the lake's enemies are named; every readable thing is unnamed.
    std::vector<ActorKit::Id> cast;
    for (const std::string_view name : {zorlduh::kGuardName, zorlduh::kPassChestName, zorlduh::kCoinChestName,
                                        zorlduh::kPlateName, zorlduh::kGateName, std::string_view{"enemy-1"},
                                        std::string_view{"enemy-2"}}) {
        cast.push_back(state.scene.actor(name).id());
    }
    for (const ActorKit::Id id : actors.ids()) {
        if (id == state.hero || std::find(cast.begin(), cast.end(), id) != cast.end()) {
            continue;
        }
        ++readable;
        const WorldKit::Place place = actors.place(id);
        const zorlduh::Sign* sign = nullptr;
        for (const zorlduh::Sign& candidate : zorlduh::signs()) {
            if (candidate.layout == place.layout && candidate.area == place.area &&
                candidate.cell == Vec2i{actors.position(id).x / zorlduh::kCellSize,
                                        actors.position(id).y / zorlduh::kCellSize}) {
                sign = &candidate;
            }
        }
        ASSERT_NE(sign, nullptr) << "actor " << id << " stands off every readable thing's cell";
        EXPECT_EQ(actors.box(id), (IntRect{sign->cell.x * zorlduh::kCellSize, sign->cell.y * zorlduh::kCellSize,
                                           zorlduh::kCellSize, zorlduh::kCellSize}));
        for (const retropp::Sprite& sprite :
             ActorKit::Sprites(actors, state.scene.config(), place, zorlduh::kActorSlot, state)) {
            EXPECT_NE(std::string_view(sprite.key), actors.key(id));
        }
    }
    EXPECT_EQ(readable, zorlduh::signs().size());
}

// ── Which one the player faces ───────────────────────────────────────────────────────────────

TEST(Signs, TheSignFacedIsTheOneOnTheCellJustPastTheSideOfTheBoxItFaces) {
    const zorlduh::Assets assets = headlessAssets();
    const zorlduh::Config config = headlessConfig(assets);
    // The hero's box is 3 px in and 8 px down from where it stands; the sign's cell (6, 4) is pixels
    // 48–55 × 32–39.
    struct Side {
        Vec2i at;
        Dir facing;
    };
    for (const Side side : {Side{{44, 32}, Dir::Up},      // below
                            Side{{44, 16}, Dir::Down},    // above
                            Side{{35, 24}, Dir::Right},   // left
                            Side{{53, 24}, Dir::Left}}) { // right
        zorlduh::GameState state = standing(config, side.at, side.facing);
        pressInteract(state, config);
        EXPECT_TRUE(state.dialog.showing()) << "from (" << side.at.x << ", " << side.at.y << ")";
        EXPECT_EQ(state.reading, Material::Wood);
    }
    zorlduh::GameState facingAway = standing(config, {44, 32}, Dir::Down);
    pressInteract(facingAway, config);
    EXPECT_FALSE(facingAway.dialog.showing());
    zorlduh::GameState inTheLake = standing(config, {44, 32}, Dir::Up, Area::Lake);
    pressInteract(inTheLake, config);
    EXPECT_FALSE(inTheLake.dialog.showing());
    // Below the lake's rock, cell (28, 2).
    zorlduh::GameState belowTheRock = standing(config, {220, 16}, Dir::Up, Area::Lake);
    pressInteract(belowTheRock, config);
    EXPECT_TRUE(belowTheRock.dialog.showing());
    EXPECT_EQ(belowTheRock.reading, Material::Stone);
}

// ── Reading one ──────────────────────────────────────────────────────────────────────────────

TEST(Signs, ItemFacingTheSignOpensItsMessageAndTheWorldHoldsStill) {
    const zorlduh::Assets assets = headlessAssets();
    const zorlduh::Config config = headlessConfig(assets);
    zorlduh::GameState state = standing(config, kBelowTheSign, Dir::Up);
    pressInteract(state, config);
    ASSERT_TRUE(state.dialog.showing());
    EXPECT_EQ(state.dialog.animation.phase(), WindowKit::Phase::Opening);
    EXPECT_EQ(state.dialog.page(), 0u);
    EXPECT_EQ(state.dialog.shown(), 0u);  // the press that opens it is not its first confirm
    EXPECT_EQ(state.reading, Material::Wood);
    // Through the opening and the typing, the world holds still.
    for (int i = 0; i < 30; ++i) {
        zorlduh::tick(state, zorlduh::Input{.move = Hold({.left = true})}, config);
    }
    EXPECT_EQ(heroAt(state), kBelowTheSign);
    EXPECT_EQ(state.scene.actors().facing(state.hero), Dir::Up);
}

TEST(Signs, ItemShowsEachPageTurnsItAndClosesTheMessageAfterTheLast) {
    const zorlduh::Assets assets = headlessAssets();
    const zorlduh::Config config = headlessConfig(assets);
    zorlduh::GameState state = standing(config, kBelowTheSign, Dir::Up);
    pressInteract(state, config);
    // 144×32 inside the box's 8 px border: 18 characters by 4 lines, four pages of the meadow's sign.
    EXPECT_EQ(state.dialog.pageCount(), 4u);
    zorlduh::tick(state, zorlduh::Input{.interact = true}, config);  // opens the box at once
    EXPECT_EQ(state.dialog.animation.phase(), WindowKit::Phase::Open);
    EXPECT_EQ(state.dialog.shown(), 0u);
    for (std::size_t page = 0; page < 4; ++page) {
        EXPECT_EQ(state.dialog.page(), page);
        zorlduh::tick(state, zorlduh::Input{.interact = true}, config);  // shows the page whole
        EXPECT_TRUE(state.dialog.pageDone());
        zorlduh::tick(state, zorlduh::Input{.interact = true}, config);  // turns it, or starts the close after the last
    }
    EXPECT_TRUE(state.dialog.showing());
    EXPECT_EQ(state.dialog.animation.phase(), WindowKit::Phase::Closing);
    zorlduh::tick(state, zorlduh::Input{.interact = true}, config);  // closes the box at once
    EXPECT_FALSE(state.dialog.showing());
    zorlduh::tick(state, zorlduh::Input{.move = Hold({.left = true})}, config);
    EXPECT_EQ(heroAt(state), (Vec2i{kBelowTheSign.x - 1, kBelowTheSign.y}));
}

TEST(Signs, ItemFacingNothingOrDuringAScrollOpensNothing) {
    const zorlduh::Assets assets = headlessAssets();
    const zorlduh::Config config = headlessConfig(assets);
    zorlduh::GameState away = standing(config, kBelowTheSign, Dir::Down);
    pressInteract(away, config);
    EXPECT_FALSE(away.dialog.showing());

    zorlduh::GameState walking = standing(config, zorlduh::kPlayerStart, Dir::Right);
    while (!walking.scene.camera().transitioning()) {
        zorlduh::tick(walking, zorlduh::Input{.move = Hold({.right = true})}, config);
    }
    pressInteract(walking, config);
    EXPECT_FALSE(walking.dialog.showing());
}

TEST(Signs, MessagesAskedForTogetherOpenOneAfterAnother) {
    const zorlduh::Assets assets = headlessAssets();
    const zorlduh::Config config = headlessConfig(assets);
    zorlduh::GameState state = zorlduh::newGame(config);
    // Two says asked for on one tick, handed to the game's handlers as ActorKit hands them over.
    const ScriptKit::Script twoSays{
        .name = "two says",
        .body = {zorlduh::say("FIRST.", Material::Wood), zorlduh::say("SECOND.", Material::Stone)}};
    ScriptKit::ScriptProcessor processor({&twoSays}, retropp::EngineConfig::active);
    processor.start(twoSays);
    processor.advance(ScriptKit::Values{});
    ASSERT_EQ(processor.requests().size(), 2u);
    for (const ScriptKit::Request& request : processor.requests()) {
        zorlduh::gameHandlers().apply(state, state.hero, request);
    }
    ASSERT_EQ(state.messages.size(), 2u);

    zorlduh::tick(state, zorlduh::Input{}, config);
    ASSERT_TRUE(state.dialog.showing());
    EXPECT_EQ(state.dialog.text(), "FIRST.");
    EXPECT_EQ(state.reading, Material::Wood);
    EXPECT_EQ(state.messages.size(), 1u);
    // The first closes: the opening finished, the page shown, the close started, then finished.
    for (int press = 0; press < 4; ++press) {
        zorlduh::tick(state, zorlduh::Input{.interact = true}, config);
    }
    ASSERT_FALSE(state.dialog.showing());
    zorlduh::tick(state, zorlduh::Input{}, config);
    ASSERT_TRUE(state.dialog.showing());
    EXPECT_EQ(state.dialog.text(), "SECOND.");
    EXPECT_EQ(state.reading, Material::Stone);
    EXPECT_TRUE(state.messages.empty());
}

// ── The message box ──────────────────────────────────────────────────────────────────────────

TEST(Signs, TheMessageBoxIsDrawnInTheBorderOfWhatIsRead) {
    const zorlduh::Assets assets = headlessAssets();
    const zorlduh::Config config = headlessConfig(assets);
    zorlduh::GameState state = standing(config, kBelowTheSign, Dir::Up);
    const retropp::DrawLayer closed = zorlduh::Dialog(state, assets, 21);
    EXPECT_EQ(std::string_view(closed.key), "dialog");
    EXPECT_EQ(closed.z, 21);
    EXPECT_TRUE(std::get<retropp::SpriteContent>(closed.content).sprites.empty());

    zorlduh::tick(state, zorlduh::Input{.interact = true}, config);
    untilOpen(state, config);  // its first tick opens the message
    const retropp::DrawLayer wood = zorlduh::Dialog(state, assets, 21);
    const std::span<const retropp::Sprite> woodSprites = std::get<retropp::SpriteContent>(wood.content).sprites;
    const retropp::Sprite* corner = nullptr;
    for (const retropp::Sprite& sprite : woodSprites) {
        if (std::string_view(sprite.key) == "dialog:box:top-left:160x48") {
            corner = &sprite;
        }
    }
    ASSERT_NE(corner, nullptr);
    EXPECT_EQ(corner->x, 0);
    EXPECT_EQ(corner->y, 96);
    EXPECT_EQ(corner->atlas, assets.borders.wood.sheet.atlasId);

    // The rock's message is in stone.
    zorlduh::GameState atTheRock = standing(config, {.x = 220, .y = 16}, Dir::Up, Area::Lake);
    pressInteract(atTheRock, config);
    ASSERT_TRUE(atTheRock.dialog.showing());
    EXPECT_EQ(atTheRock.reading, Material::Stone);
    EXPECT_EQ(atTheRock.dialog.pageCount(), 2u);
    untilOpen(atTheRock, config);
    const retropp::DrawLayer stone = zorlduh::Dialog(atTheRock, assets, 21);
    ASSERT_FALSE(std::get<retropp::SpriteContent>(stone.content).sprites.empty());
    EXPECT_EQ(std::get<retropp::SpriteContent>(stone.content).sprites.front().atlas,
              assets.borders.stone.sheet.atlasId);
    EXPECT_GT(zorlduh::DialogZ(config.world), zorlduh::HudZ(config.world));
}

}  // namespace
