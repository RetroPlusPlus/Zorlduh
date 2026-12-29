// The game's sounds over the real maps: which sound each event names, the tick's sounds in order, the
// fight's sounds and the game over's through the tick, every sound of the title and pause menus, the
// message box's sounds as a sign's message is read, and a config with the default cues silent.
// Headless: the maps are decoded from the bytes baked into the test binary, the sheets, font, and borders
// are handles the test makes up, and the sounds are made-up ids (made_up_cues.h), so every test reads
// the sounds from the tick's events alone.

#include <gtest/gtest.h>

#include <cstddef>
#include <optional>
#include <string_view>
#include <variant>
#include <vector>

#include "retropp/atlas_manifest.h"
#include "retropp/audio_library.h"
#include "retropp/engine_config.h"
#include "retropp/geometry.h"
#include "retropp/image.h"
#include "retropp/palette.h"

#include "ActorKit/actor.h"
#include "MenuKit/input.h"
#include "TextKit/font.h"
#include "TopDownMovement/directions.h"
#include "WindowKit/animation.h"
#include "WorldKit/area.h"

#include "assets/assets.h"
#include "audio/cues.h"
#include "config/config.h"
#include "game/areas.h"
#include "game/combat.h"
#include "game/events.h"
#include "game/scripting.h"
#include "game/sim.h"
#include "render/layers.h"
#include "render/layout.h"

#include "gate_sheets.h"
#include "made_up_cues.h"

namespace {

using retropp::AudioId;
using retropp::Dir;
using retropp::Vec2i;
using zorlduh::Area;
using zorlduh::Layout;

using Heard = std::vector<AudioId>;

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

// The game's config over `cues`, with the game's engine config active: the scene times its scripts' waits
// by it, and the menus' repeats and windows are timed by it.
zorlduh::Config headlessConfig(const zorlduh::Assets& assets, const zorlduh::Cues& cues) {
    retropp::EngineConfig::setActive(zorlduh::engineConfig());
    return zorlduh::gameConfig(assets, zorlduh::kView, zorlduh::kAreaDepths, zorlduh::kDialogBox, zorlduh::kMenuBoxes,
                               cues);
}

// The sounds the tick's MenuCue events carry, in order.
Heard menuCues(const zorlduh::GameState& state) {
    Heard heard;
    for (const zorlduh::GameEvent& event : state.events) {
        if (const auto* cue = std::get_if<zorlduh::MenuCue>(&event)) {
            heard.push_back(cue->sound);
        }
    }
    return heard;
}

// The sounds the tick's MessageCue events carry, in order.
Heard messageCues(const zorlduh::GameState& state) {
    Heard heard;
    for (const zorlduh::GameEvent& event : state.events) {
        if (const auto* cue = std::get_if<zorlduh::MessageCue>(&event)) {
            heard.push_back(cue->sound);
        }
    }
    return heard;
}

// One tick's input holding `way`, pressed on this tick as well.
zorlduh::Input holding(Dir way) {
    const TopDownMovement::Directions held{.up = way == Dir::Up,
                                           .down = way == Dir::Down,
                                           .left = way == Dir::Left,
                                           .right = way == Dir::Right};
    return zorlduh::Input{.move = {.held = held, .pressed = held}};
}

// One tick's menu input pressing `way`.
zorlduh::Input pressing(Dir way) {
    const MenuKit::Directions held{.up = way == Dir::Up,
                                   .down = way == Dir::Down,
                                   .left = way == Dir::Left,
                                   .right = way == Dir::Right};
    return zorlduh::Input{.menu = {.held = held, .pressed = held}};
}

constexpr zorlduh::Input kConfirm{.menu = {.confirm = true}};
constexpr zorlduh::Input kCancel{.menu = {.cancel = true}};

Vec2i plus(Vec2i a, Vec2i b) { return {a.x + b.x, a.y + b.y}; }

// A new game over the made-up cues.
class Sounds : public ::testing::Test {
protected:
    const zorlduh::Cues cues = madeUpCues();
    const zorlduh::Assets assets = headlessAssets();
    const zorlduh::Config config = headlessConfig(assets, cues);
    zorlduh::GameState state = zorlduh::newGame(config);

    ActorKit::Actors& actors() { return state.scene.actors(); }
    ActorKit::Id enemy(std::size_t n) { return state.scene.actor(zorlduh::kEnemyNames[n]).id(); }
    Vec2i heroAt() { return actors().position(state.hero); }

    void tick(const zorlduh::Input& input = {}) { zorlduh::tick(state, input, config); }

    // Every sound the tick's events name.
    Heard heard() const { return zorlduh::cuesOf(state.events, cues); }

    // The hero put in the lake at `at`, as the combat tests do: the camera comes into the lake on the first
    // tick, which wakes the enemies, and both are stood where they are by their Heading.
    void enter(Vec2i at) {
        actors().moveTo(state.hero, kLake, at);
        tick();
        tick();
        for (std::size_t n = 0; n < zorlduh::kEnemyNames.size(); ++n) {
            actors().set(enemy(n), zorlduh::Heading, Dir::None);
        }
    }

    // The hero in the meadow below its sign, facing it.
    void belowTheSign() {
        actors().moveTo(state.hero, {.layout = Layout::Overworld, .area = Area::Meadow}, {44, 33});
        state.scene.camera().place(config.world, actors().box(state.hero));
        tick(holding(Dir::Up));
    }

    // The menu taking input on the current screen.
    const MenuKit::Menu& menu() const { return state.screen == zorlduh::Screen::Title ? state.title : state.pause; }

    // Ticks with the pad idle until the menu on top has opened, at most 100 ticks. Returns every
    // MenuCue sound heard on the way.
    Heard settle() {
        Heard on;
        for (int i = 0; i < 100 && menu().showing() && menu().levels().back().animation.phase() != WindowKit::Phase::Open;
             ++i) {
            tick();
            for (const AudioId sound : menuCues(state)) {
                on.push_back(sound);
            }
        }
        return on;
    }

    // A tick of `input` once the menu on top has opened: the MenuCue sounds of that tick.
    Heard press(const zorlduh::Input& input) {
        settle();
        tick(input);
        return menuCues(state);
    }
};

// ── Which sound each event names ──────────────────────────────────────────────────────────────

TEST_F(Sounds, CueOfNamesTheFightsSoundsAndTheGameOvers) {
    EXPECT_EQ(zorlduh::cueOf(zorlduh::SwordSwung{}, cues), cues.sword);
    EXPECT_EQ(zorlduh::cueOf(zorlduh::EnemyHit{.enemy = 3}, cues), cues.hit);
    EXPECT_EQ(zorlduh::cueOf(zorlduh::EnemyDied{}, cues), cues.enemyDied);
    EXPECT_EQ(zorlduh::cueOf(zorlduh::PlayerHurt{}, cues), cues.hurt);
    EXPECT_EQ(zorlduh::cueOf(zorlduh::PlayerDied{}, cues), cues.died);
    EXPECT_EQ(zorlduh::cueOf(zorlduh::PickupTaken{}, cues), cues.pickup);
    EXPECT_EQ(zorlduh::cueOf(zorlduh::SwordSwung{}, cues), madeUpId(1));
}

TEST_F(Sounds, EnteringAnAreaIsSilent) {
    EXPECT_EQ(zorlduh::cueOf(zorlduh::AreaChanged{.layout = Layout::Overworld, .area = Area::Lake}, cues), std::nullopt);
}

TEST_F(Sounds, AMenuCueAndAMessageCueCarryTheirOwnSound) {
    EXPECT_EQ(zorlduh::cueOf(zorlduh::MenuCue{.sound = madeUpId(40)}, cues), madeUpId(40));
    EXPECT_EQ(zorlduh::cueOf(zorlduh::MessageCue{.sound = madeUpId(41)}, cues), madeUpId(41));
    EXPECT_EQ(zorlduh::cueOf(zorlduh::MenuCue{.sound = madeUpId(40)}, zorlduh::Cues{}), madeUpId(40));
}

// The tick's sounds come in the order of its events, one for each event that names a sound; an
// AreaChanged, and a fight event whose sound the cues leave empty, are passed over.
TEST_F(Sounds, CuesOfKeepsTheEventsOrderAndDropsTheSilentOnes) {
    zorlduh::Cues some = cues;
    some.hit.reset();
    const std::vector<zorlduh::GameEvent> events{
        zorlduh::PlayerHurt{},
        zorlduh::AreaChanged{.layout = Layout::Overworld, .area = Area::Field},
        zorlduh::MenuCue{.sound = madeUpId(40)},
        zorlduh::EnemyHit{},
        zorlduh::SwordSwung{},
        zorlduh::MessageCue{.sound = madeUpId(41)},
    };
    EXPECT_EQ(zorlduh::cuesOf(events, some), (Heard{madeUpId(4), madeUpId(40), madeUpId(1), madeUpId(41)}));
    EXPECT_TRUE(zorlduh::cuesOf({}, some).empty());
}

// ── The fight ─────────────────────────────────────────────────────────────────────────────────

// Attack's tick sounds the sword; a touch sounds the hurt; the touch that takes the last heart sounds the
// game over with it.
TEST_F(Sounds, ASwingATouchAndTheLastHeartSoundThroughTheTick) {
    enter({120, 96});
    tick({.attack = true});
    EXPECT_EQ(heard(), Heard{madeUpId(1)});

    zorlduh::GameState start = newGame(config);
    state = start;
    enter({5, 24});
    actors().moveTo(enemy(0), kLake, {13, 24});
    tick();
    EXPECT_EQ(heard(), Heard{madeUpId(4)});

    state = start;
    enter({5, 24});
    state.hearts = 1;
    actors().moveTo(enemy(0), kLake, {13, 24});
    Heard over;
    for (int n = 0; n < 3; ++n) {
        tick();
        for (const AudioId sound : heard()) {
            over.push_back(sound);
        }
    }
    ASSERT_EQ(state.screen, zorlduh::Screen::GameOver);
    EXPECT_EQ(over, (Heard{madeUpId(4), madeUpId(5)}));
}

// Two swings kill an enemy, the second's hit sounding with the kill; walking onto the heart it leaves sounds
// the pickup.
TEST_F(Sounds, AKillAndATakenHeartSoundThroughTheTick) {
    enter({120, 96});
    tick(holding(Dir::Right));
    const ActorKit::Id target = enemy(1);
    Heard fight;
    for (int swing = 0; swing < 2; ++swing) {
        actors().moveTo(target, kLake, plus(heroAt(), {16, 0}));
        tick({.attack = true});
        for (const AudioId sound : heard()) {
            fight.push_back(sound);
        }
        for (int n = 1; n <= 12; ++n) {
            tick();
            for (const AudioId sound : heard()) {
                fight.push_back(sound);
            }
        }
    }
    ASSERT_FALSE(actors().has(target));
    EXPECT_EQ(fight, (Heard{madeUpId(1), madeUpId(2), madeUpId(1), madeUpId(2), madeUpId(3)}));

    state.hearts = 3;
    Heard walk;
    for (int n = 0; n < 100 && state.hearts == 3; ++n) {
        tick(holding(Dir::Right));
        for (const AudioId sound : heard()) {
            walk.push_back(sound);
        }
    }
    EXPECT_EQ(state.hearts, 5);
    EXPECT_EQ(walk, Heard{madeUpId(6)});
}

// ── The menus ─────────────────────────────────────────────────────────────────────────────────

// The title menu, START, CONTINUE, OPTIONS from the top: its opening, each move's sound, CONTINUE's own in
// place of the direction's, a direction that leaves the cursor in place, a refusal, and a cancel the menu
// stays open through.
TEST_F(Sounds, TheTitleMenusMovesSoundEachWithItsOwn) {
    state.screen = zorlduh::Screen::Title;
    tick();
    EXPECT_EQ(menuCues(state), Heard{madeUpId(14)});           // opened
    EXPECT_TRUE(settle().empty());
    EXPECT_EQ(press(pressing(Dir::Down)), Heard{madeUpId(17)});  // onto CONTINUE: its landed
    EXPECT_EQ(press(pressing(Dir::Down)), Heard{madeUpId(8)});   // onto OPTIONS: down
    EXPECT_EQ(press(pressing(Dir::Up)), Heard{madeUpId(17)});    // onto CONTINUE
    EXPECT_EQ(press(pressing(Dir::Up)), Heard{madeUpId(7)});     // onto START: up
    EXPECT_EQ(press(pressing(Dir::Left)), Heard{madeUpId(11)});  // one column: stopped
    EXPECT_EQ(press(pressing(Dir::Down)), Heard{madeUpId(17)});
    EXPECT_EQ(press(kConfirm), Heard{madeUpId(13)});             // CONTINUE is disabled: refused
    EXPECT_TRUE(press(kCancel).empty());                         // the title menu stays open
    EXPECT_TRUE(state.title.showing());
    tick();
    EXPECT_TRUE(menuCues(state).empty());
}

// START's own sound and the closing as its window goes; OPTIONS and TEXT opening, a cancel in TEXT, and
// WINDOWS' right edge; RESUME's choice and the pause menu's closing; TITLE's own sound, in the events of
// the state back at the title screen.
TEST_F(Sounds, ChoosingOpeningCancellingAndClosingSoundInBothMenus) {
    const zorlduh::GameState start = state;
    state.screen = zorlduh::Screen::Title;
    tick();
    EXPECT_EQ(press(kConfirm), Heard{madeUpId(18)});  // START
    Heard closing;
    for (int i = 0; i < 100 && state.screen == zorlduh::Screen::Title; ++i) {
        tick();
        for (const AudioId sound : menuCues(state)) {
            closing.push_back(sound);
        }
    }
    EXPECT_EQ(state.screen, zorlduh::Screen::Playing);
    EXPECT_EQ(closing, Heard{madeUpId(16)});
    EXPECT_EQ(menuCues(state), Heard{madeUpId(16)});  // on the tick the window is gone

    state = start;
    state.screen = zorlduh::Screen::Title;
    tick();
    press(pressing(Dir::Down));
    press(pressing(Dir::Down));
    EXPECT_EQ(press(kConfirm), Heard{madeUpId(14)});  // OPTIONS opens
    EXPECT_EQ(press(kConfirm), Heard{madeUpId(14)});  // TEXT opens
    EXPECT_EQ(press(kCancel), Heard{madeUpId(15)});   // TEXT cancelled
    for (int i = 0; i < 100 && state.title.levels().size() > 2; ++i) {
        tick();
        EXPECT_TRUE(menuCues(state).empty()) << i;
    }
    EXPECT_EQ(press(pressing(Dir::Down)), Heard{madeUpId(8)});
    EXPECT_EQ(press(kConfirm), Heard{madeUpId(14)});               // WINDOWS opens
    EXPECT_EQ(press(pressing(Dir::Right)), Heard{madeUpId(10)});   // onto CLIP
    EXPECT_EQ(press(pressing(Dir::Right)), Heard{madeUpId(11)});   // two across, stopping at the edge: stopped

    state = start;
    tick({.start = true});
    EXPECT_TRUE(menuCues(state).empty());
    tick();
    EXPECT_EQ(menuCues(state), Heard{madeUpId(14)});  // the pause menu's opening
    EXPECT_EQ(press(kConfirm), Heard{madeUpId(12)});  // RESUME
    Heard resumed;
    for (int i = 0; i < 100 && state.pause.showing(); ++i) {
        tick();
        for (const AudioId sound : menuCues(state)) {
            resumed.push_back(sound);
        }
    }
    EXPECT_EQ(resumed, Heard{madeUpId(16)});

    state = start;
    tick({.start = true});
    for (int n = 0; n < 3; ++n) {
        press(pressing(Dir::Down));
    }
    EXPECT_EQ(press(kConfirm), Heard{madeUpId(19)});  // TITLE
    EXPECT_EQ(state.screen, zorlduh::Screen::Title);
    ASSERT_EQ(state.events.size(), 1u);
    EXPECT_TRUE(std::holds_alternative<zorlduh::MenuCue>(state.events[0]));
}

// ── The message box ───────────────────────────────────────────────────────────────────────────

// The meadow sign's message: the opening on the tick after the box opens and silence through the rest of
// its opening; a typed sound for each character that draws a glyph as it comes into view, and silence for
// a space or a line break; Interact on a whole page the turn, mid-page the shown page alone, and on the last page the
// closing.
TEST_F(Sounds, AMessageSoundsAsItOpensTypesShowsTurnsAndCloses) {
    belowTheSign();
    tick({.interact = true});
    tick();  // the sign's script asks for its message on the tick after the press, and it opens
    ASSERT_TRUE(state.dialog.showing());
    EXPECT_TRUE(messageCues(state).empty());
    ASSERT_GE(state.dialog.pageCount(), 3u);

    tick();
    EXPECT_EQ(messageCues(state), Heard{madeUpId(20)});  // opened

    const std::string_view page = state.dialog.text();
    std::size_t glyphs = 0;
    for (const char c : page) {
        glyphs += c != ' ' && c != '\n' ? 1 : 0;
    }
    std::size_t typed = 0;
    for (int i = 0; i < 1000 && !state.dialog.pageDone(); ++i) {
        const std::size_t before = std::min(state.dialog.shown(), page.size());
        tick();
        const std::size_t after = std::min(state.dialog.shown(), page.size());
        const bool glyph = after == before + 1 && page[before] != ' ' && page[before] != '\n';
        EXPECT_EQ(messageCues(state), glyph ? Heard{madeUpId(21)} : Heard{}) << i;
        typed += glyph ? 1 : 0;
    }
    EXPECT_EQ(typed, glyphs);

    tick({.interact = true});
    EXPECT_EQ(messageCues(state), Heard{madeUpId(23)});  // turned
    ASSERT_EQ(state.dialog.page(), 1u);
    for (int i = 0; i < 6; ++i) {
        tick();
    }
    ASSERT_FALSE(state.dialog.pageDone());
    tick({.interact = true});
    EXPECT_EQ(messageCues(state), Heard{madeUpId(22)});  // shown, alone that tick
    tick({.interact = true});
    EXPECT_EQ(messageCues(state), Heard{madeUpId(23)});  // turned

    for (int i = 0; i < 20 && !(state.dialog.lastPage() && state.dialog.pageDone()); ++i) {
        tick({.interact = true});
    }
    ASSERT_TRUE(state.dialog.lastPage());
    tick({.interact = true});
    EXPECT_EQ(messageCues(state), Heard{madeUpId(24)});  // closing
}

// ── No sounds ─────────────────────────────────────────────────────────────────────────────────

// Over a config with the default cues, the same title-menu moves and the same message are silent: every
// tick's MenuCue and MessageCue sounds, and every sound its events name, are an empty list.
TEST(SoundsUnset, TheDefaultCuesSoundNothing) {
    const zorlduh::Assets assets = headlessAssets();
    const zorlduh::Config config = headlessConfig(assets, zorlduh::Cues{});
    zorlduh::GameState state = zorlduh::newGame(config);
    int ticks = 0;
    const auto run = [&](const zorlduh::Input& input) {
        zorlduh::tick(state, input, config);
        ++ticks;
        EXPECT_TRUE(menuCues(state).empty()) << ticks;
        EXPECT_TRUE(messageCues(state).empty()) << ticks;
        EXPECT_TRUE(zorlduh::cuesOf(state.events, zorlduh::Cues{}).empty()) << ticks;
    };
    const auto settled = [&](const zorlduh::Input& input) {
        for (int i = 0; i < 100 && state.title.showing() &&
                        state.title.levels().back().animation.phase() != WindowKit::Phase::Open;
             ++i) {
            run({});
        }
        run(input);
    };

    state.screen = zorlduh::Screen::Title;
    run({});
    settled(pressing(Dir::Down));
    settled(pressing(Dir::Down));
    settled(pressing(Dir::Left));
    settled(pressing(Dir::Up));
    settled(kConfirm);
    settled(pressing(Dir::Up));
    settled(kConfirm);  // START
    for (int i = 0; i < 100 && state.screen == zorlduh::Screen::Title; ++i) {
        run({});
    }
    ASSERT_EQ(state.screen, zorlduh::Screen::Playing);

    state.scene.actors().moveTo(state.hero, {.layout = Layout::Overworld, .area = Area::Meadow}, {44, 33});
    state.scene.camera().place(config.world, state.scene.actors().box(state.hero));
    run(holding(Dir::Up));
    run({.interact = true});
    run({});
    ASSERT_TRUE(state.dialog.showing());
    for (int i = 0; i < 300 && state.dialog.showing(); ++i) {
        run({.interact = i % 20 == 19});
    }
    EXPECT_FALSE(state.dialog.showing());
}

}  // namespace
