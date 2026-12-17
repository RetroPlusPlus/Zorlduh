// WorldKit's third program: a boxing gym run by WorldKit's scene, whose fighters CombatKit runs. One area,
// a ring of ropes one screen big, and the actors in it, each written in the world on the ring.
//
//   - The boxer is steered with the arrow keys, WASD, or a d-pad, and the camera follows it. Z or a pad's
//     B button jabs; X or A throws a hook; C or Y tosses a medicine ball the way the boxer faces.
//   - The jab is quick, and its last ticks are a cancel window: a hook pressed then starts over it. The
//     hook is slow; when it lands, both fighters stop for a moment, the one hit is knocked well back, and
//     it stands stunned for half a second.
//   - The heavy bag hangs in the corner. Hit, it swings on its chain and scores what hit it; while it
//     swings, punches pass it by.
//   - The sparring partner closes in on the boxer and jabs when it is near. Hit, it leans away from the
//     side the hit came from, scores what hit it, and flickers for three quarters of a second, out of
//     reach.
//   - A sandbag crosses the floor, back and forth, and knocks the boxer back when it runs into it. Hit by
//     the sandbag or the partner's jab, the boxer flickers for a second, out of reach.
//   - A medicine ball rolls until it hits the partner or the bag, or stops against the ropes.
//   - The top of the screen counts the hits the boxer lands and takes, and its points.
//
// The scene spawns every actor, runs ActorKit's tick and CombatKit's after it, freezes the fighters a hit
// stops, and draws them. The program's own parts are its input and state, the toss raised on the boxer,
// the count of hits read from the fighters' contacts, the gloves and the flicker drawn through the scene's
// dress function, and the line of text along the top.

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <fstream>
#include <iterator>
#include <optional>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "retropp/animation.h"
#include "retropp/clock.h"
#include "retropp/draw_state.h"
#include "retropp/engine_config.h"
#include "retropp/geometry.h"
#include "retropp/image.h"
#include "retropp/input.h"
#include "retropp/input_actions.h"
#include "retropp/palette.h"
#include "retropp/renderer.h"
#include "retropp/run_loop.h"
#include "retropp/sdl_platform.h"
#include "retropp/tilemap.h"
#include "retropp/timing.h"
#include "retropp/windowed_host.h"

#include "CameraKit/camera.h"
#include "LayerKit/sprite_layer.h"
#include "LayerKit/types.h"
#include "ScriptKit/bindings.h"
#include "TextKit/font.h"
#include "TextKit/text.h"
#include "TopDownMovement/directions.h"
#include "TopDownMovement/input_walker.h"
#include "TopDownMovement/walker.h"
#include "WorldKit/area.h"
#include "WorldKit/camera.h"
#include "WorldKit/scene.h"
#include "WorldKit/world_layers.h"

#include "ActorKit/actor.h"
#include "ActorKit/actors.h"
#include "ActorKit/config.h"
#include "ActorKit/look.h"
#include "ActorKit/mover.h"

#include "CombatKit/faced.h"
#include "CombatKit/fighter.h"
#include "CombatKit/fighters.h"
#include "CombatKit/move.h"

#include "gym.h"
#include "scripts/flinch.h"
#include "scripts/roll.h"
#include "scripts/score.h"
#include "scripts/spar.h"
#include "scripts/sway.h"
#include "scripts/swing.h"
#include "scripts/toss.h"

namespace {

using namespace gym;

enum class Action : std::uint8_t { Up, Down, Left, Right, Jab, Hook, Toss };

// ── The screen and the maps ──────────────────────────────────────────────────────────────────────

constexpr int kCell = 8;

// The top 16 pixels of the screen hold the count; the ring is shown below them.
constexpr CameraKit::View kView{.size = {.width = 160, .height = 128}, .origin = {.x = 0, .y = 16}};

// The value of a cell in the ring's tile map, assets/maps/ring/tiles.png, spread across the 8-bit
// grayscale range so the map reads by eye: the corner posts near black, the ropes dark, the canvas white.
enum class RingCell : std::uint16_t { Post = 32, Ropes = 64, Canvas = 255 };

// The value of a cell in the ring's collision map, assets/maps/ring/collision.png: the posts and ropes
// solid black, the canvas open white.
enum class CollisionCell : std::uint16_t { Solid = 0, Open = 255 };

// The ring's depths: the canvas and the actors. The count along the top is above the whole world, at
// TopZ + 1.
constexpr std::int32_t kGroundZ = 0;
constexpr std::int32_t kActorsZ = 10;

// ── The art ──────────────────────────────────────────────────────────────────────────────────────

// The bytes of a file under this example's assets/ directory.
std::vector<std::uint8_t> readAsset(const std::string& name) {
    std::ifstream in(std::string(WORLDKIT_GYM_ASSETS) + "/" + name, std::ios::binary);
    if (!in) {
        throw std::runtime_error("cannot open assets/" + name);
    }
    return {std::istreambuf_iterator<char>(in), {}};
}

retropp::PaletteId loadPalette(retropp::Renderer& renderer, const std::string& name) {
    const std::vector<retropp::Rgba16> colors = retropp::slicePaletteImage(retropp::loadPngFromMemory(readAsset(name)));
    return renderer.uploadPalette(std::span<const retropp::Rgba16>(colors));
}

// The ring's two maps, the same size: what each cell shows, and what is solid.
struct Maps {
    retropp::IndexGrid tiles;
    retropp::IndexGrid collision;
};

Maps loadMaps() {
    return Maps{.tiles = retropp::loadMapPngFromMemory(readAsset("maps/ring/tiles.png")),
                .collision = retropp::loadMapPngFromMemory(readAsset("maps/ring/collision.png"))};
}

// The characters of assets/font.png, one per cell, in the sheet's read order.
constexpr std::string_view kGlyphs = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.,!?'-:";

// The slots of the sprite sheet: 16×16 frames, eight to a row. The first row is a fighter walking — two
// frames facing down, two up, two left, two right — drawn through the boxer's palette or the partner's.
// The second row is the partner's four flinches, the bag, and the sandbag.
enum Sprite : std::size_t {
    kWalk = 0,
    kFlinchUp = 8,
    kFlinchDown,
    kFlinchLeft,
    kFlinchRight,
    kBagStill,
    kBagSwinging,
    kSandbag,
};

// The slots of the small sheet: 8×8 frames, the glove and the ball.
enum Small : std::size_t { kGlove = 0, kBall };

struct Art {
    retropp::AtlasManifest tiles;
    retropp::AtlasManifest sprites;
    retropp::AtlasManifest small;
    TextKit::Font font;
    retropp::PaletteId canvas{}, ropes{}, post{};
    retropp::PaletteId boxer{}, partner{}, bag{}, sandbag{}, ball{};
};

Art loadArt(retropp::Renderer& renderer) {
    return Art{
        .tiles = renderer.loadAtlasFromMemory(readAsset("tiles.png"), retropp::AssetDimensions{.width = kCell, .height = kCell},
                                              retropp::ContentKind::Tileset, retropp::ReadOrder::LeftRightThenDown,
                                              /*count=*/3),
        .sprites = renderer.loadAtlasFromMemory(readAsset("sprites.png"), retropp::AssetDimensions{.width = 16, .height = 16},
                                                retropp::ContentKind::Tileset, retropp::ReadOrder::LeftRightThenDown,
                                                /*count=*/16, retropp::TransparentIndices::of({0})),
        .small = renderer.loadAtlasFromMemory(readAsset("small.png"), retropp::AssetDimensions{.width = 8, .height = 8},
                                              retropp::ContentKind::Tileset, retropp::ReadOrder::LeftRightThenDown,
                                              /*count=*/2, retropp::TransparentIndices::of({0})),
        .font = {.sheet = renderer.loadAtlasFromMemory(readAsset("font.png"), retropp::AssetDimensions{.width = 8, .height = 8},
                                                       retropp::ContentKind::Tileset, retropp::ReadOrder::LeftRightThenDown,
                                                       /*count=*/static_cast<int>(kGlyphs.size()),
                                                       retropp::TransparentIndices::of({0})),
                 .glyphs = kGlyphs,
                 .palette = loadPalette(renderer, "palettes/text.png")},
        .canvas = loadPalette(renderer, "palettes/canvas.png"),
        .ropes = loadPalette(renderer, "palettes/ropes.png"),
        .post = loadPalette(renderer, "palettes/post.png"),
        .boxer = loadPalette(renderer, "palettes/boxer.png"),
        .partner = loadPalette(renderer, "palettes/partner.png"),
        .bag = loadPalette(renderer, "palettes/bag.png"),
        .sandbag = loadPalette(renderer, "palettes/sandbag.png"),
        .ball = loadPalette(renderer, "palettes/ball.png"),
    };
}

// How the tile map's values are drawn: each value as its tile of the tile sheet, through its own palette.
retropp::TileCatalog Ground(const Art& art) {
    return retropp::TileCatalog{.entries = {
        {.id = static_cast<std::uint16_t>(RingCell::Canvas), .sheet = art.tiles.atlasId, .slot = 0, .palette = art.canvas},
        {.id = static_cast<std::uint16_t>(RingCell::Ropes), .sheet = art.tiles.atlasId, .slot = 1, .palette = art.ropes},
        {.id = static_cast<std::uint16_t>(RingCell::Post), .sheet = art.tiles.atlasId, .slot = 2, .palette = art.post},
    }};
}

// Frame `slot` of `sheet` and the one after it, eight ticks each, through `palette`.
retropp::Animation Steps(const retropp::AtlasManifest& sheet, std::size_t slot, retropp::PaletteId palette) {
    return retropp::Animation{{
        {.sheet = sheet.atlasId, .tileIndex = slot, .palette = palette, .duration = 8 * 1s / 60},
        {.sheet = sheet.atlasId, .tileIndex = slot + 1, .palette = palette, .duration = 8 * 1s / 60},
    }};
}

// One frame of `sheet`, shown for as long as the walker shows it.
retropp::Animation Still(const retropp::AtlasManifest& sheet, std::size_t slot, retropp::PaletteId palette) {
    return retropp::Animation{{{.sheet = sheet.atlasId, .tileIndex = slot, .palette = palette, .duration = 1s}}};
}

// A fighter walking through `palette`, a pixel a tick, colliding with its feet.
TopDownMovement::WalkerConfig FighterWalk(const Art& art, retropp::PaletteId palette) {
    return TopDownMovement::WalkerConfig{
        .speed = 1,
        .collision = kFeet,
        .walk = {.up = Steps(art.sprites, kWalk + 2, palette), .down = Steps(art.sprites, kWalk, palette),
                 .left = Steps(art.sprites, kWalk + 4, palette), .right = Steps(art.sprites, kWalk + 6, palette)},
    };
}

// ── A mover of the gym's own: the bag's chain ────────────────────────────────────────────────────

// What the bag's chain holds: the box the bag takes up, from its top-left, and its frame.
struct ChainConfig {
    retropp::IntRect box{};
    retropp::AnimationFrame frame{};
};

struct ChainShape {
    retropp::IntRect box;
    [[nodiscard]] retropp::IntRect bounds() const { return box; }
};

// The bag hangs where it is put: its walk and its push leave it there, so a knockback swings it on its
// chain in place. Its push is what lets a strike with a knockback land on it.
class Chain {
public:
    explicit Chain(retropp::Vec2i& at) : at_(&at) {}
    void bind(retropp::Vec2i& at) { at_ = &at; }

    template <class Heading, class Solids>
    void walk(const ChainConfig&, Heading, const Solids&) {}

    template <class Solids>
    void push(const ChainConfig&, retropp::Vec2i, const Solids&) {}

    [[nodiscard]] retropp::Dir facing() const { return retropp::Dir::Down; }
    [[nodiscard]] ChainShape collision(const ChainConfig& config) const {
        return {{.x = at_->x + config.box.x, .y = at_->y + config.box.y, .width = config.box.width,
                 .height = config.box.height}};
    }
    [[nodiscard]] const retropp::AnimationFrame& frame(const ChainConfig& config) const { return config.frame; }

private:
    retropp::Vec2i* at_;
};

// ── The game's input and state ───────────────────────────────────────────────────────────────────

// What the player does on one tick, read once from the engine's input.
struct Input {
    TopDownMovement::DirectionalInput move;
    bool jab = false;
    bool hook = false;
    bool toss = false;
};

Input readInput(const retropp::InputState& in) {
    return Input{
        .move = TopDownMovement::readDirections(
            in, {.up = Action::Up, .down = Action::Down, .left = Action::Left, .right = Action::Right}),
        .jab = in.justPressed(Action::Jab),
        .hook = in.justPressed(Action::Hook),
        .toss = in.justPressed(Action::Toss),
    };
}

struct State {
    WorldKit::Scene scene;
    ActorKit::Id boxer = ActorKit::kNoId;     // the boxer's and the partner's ids in the scene
    ActorKit::Id partner = ActorKit::kNoId;
    int points = 0;   // Points: what the targets' score scripts add up
    int hits = 0;     // the boxer's strikes that met a body
    int taken = 0;    // strikes that met the boxer's body
};

// ── The fighters ─────────────────────────────────────────────────────────────────────────────────

// A punch's strike: out on kPunch, hitting `hits`, carrying `payload`.
CombatKit::Strike Blow(CombatKit::Teams hits, int payload) {
    return {.box = kPunch, .hits = std::move(hits), .payload = payload};
}

// The boxer: a body that is out of reach for a second after a hit, a jab, and a hook. Both punches stand
// the boxer through them. The jab's last eight ticks are its cancel window: a hook pressed then starts
// over it. The hook stops both fighters for 8 ticks, knocks the one hit 24 pixels back over 12 ticks, and
// stuns it for half a second.
CombatKit::Fighter BoxerFighter() {
    CombatKit::Strike hook = Blow({Team::Partner, Team::Bag}, 3);
    hook.hitstop = 8;
    hook.knockback = {.pixels = 24, .ticks = 12};
    hook.stun = 500ms;
    return {
        .bodies = {{.box = kFrame, .team = Team::Boxer, .invincible = 1s}},
        .moves = {
            {.name = "jab", .startup = 3, .active = 4, .recovery = 8,
             .strikes = {Blow({Team::Partner, Team::Bag}, 1)}, .holds = true, .cancel = {.from = 7, .to = 15}},
            {.name = "hook", .startup = 10, .active = 4, .recovery = 14, .strikes = {hook}, .holds = true},
        },
        .starts = {{&Input::jab, "jab"}, {&Input::hook, "hook"}},
    };
}

// The partner: a body out of reach for 750 ms after a hit, and a jab that knocks the boxer 8 pixels
// back. Its jab starts through Fighters::begin. A hit writes its payload to the partner's Payload.
CombatKit::Fighter PartnerFighter() {
    CombatKit::Strike jab = Blow({Team::Boxer}, 1);
    jab.knockback = {.pixels = 8, .ticks = 8};
    return {
        .bodies = {{.box = kFrame, .team = Team::Partner, .invincible = 750ms}},
        .moves = {{.name = "jab", .startup = 6, .active = 4, .recovery = 10, .strikes = {jab}, .holds = true}},
        .payload = Payload,
    };
}

// The bag: a body in play while it hangs still. A hit writes its payload to the bag's Payload.
CombatKit::Fighter BagFighter() {
    return {.bodies = {{.box = kFrame, .team = Team::Bag, .on = !Swinging}}, .payload = Payload};
}

// The sandbag: a strike of its own, a hazard, that knocks the boxer 16 pixels back.
CombatKit::Fighter SandbagFighter() {
    return {.strikes = {{.box = retropp::IntRect{.x = 2, .y = 4, .width = 12, .height = 12}, .hits = {Team::Boxer},
                         .knockback = {.pixels = 16, .ticks = 8}}}};
}

// A ball: a hazard the size of the ball, hitting the partner and the bag, carrying 2.
CombatKit::Fighter BallFighter() {
    return {.strikes = {{.box = retropp::IntRect{.x = 0, .y = 0, .width = 8, .height = 8},
                         .hits = {Team::Partner, Team::Bag}, .payload = 2, .knockback = {.pixels = 8, .ticks = 4}}}};
}

// ── The actors: values, made from the art ────────────────────────────────────────────────────────

// A ball rolling `way`, two pixels a tick, colliding with the middle of its art.
ActorKit::Actor Ball(const Art& art, retropp::Dir way) {
    const retropp::Animation ball = Still(art.small, kBall, art.ball);
    return {.slot = "actors",
            .ownValues = {{Heading, way}, {WasX, 0}, {WasY, 0}},
            .scripts = {&roll, &spent},
            .mover = ActorKit::movedBy<TopDownMovement::Walker>(
                TopDownMovement::WalkerConfig{.speed = 2,
                                              .collision = retropp::IntRect{.x = 2, .y = 2, .width = 4, .height = 4},
                                              .walk = {.up = ball, .down = ball, .left = ball, .right = ball}},
                Heading),
            .parts = {BallFighter()}};
}

// The boxer, steered by the pad, with a toss for each way it faces: the ball spawned against its frame.
ActorKit::Actor Boxer(const Art& art) {
    return {.slot = "actors",
            .solid = true,
            .scripts = {toss("toss left", ActorKit::Left, Ball(art, retropp::Dir::Left), {.x = -8, .y = 6}),
                        toss("toss right", ActorKit::Right, Ball(art, retropp::Dir::Right), {.x = 16, .y = 6}),
                        toss("toss up", ActorKit::Above, Ball(art, retropp::Dir::Up), {.x = 4, .y = -8}),
                        toss("toss down", ActorKit::Below, Ball(art, retropp::Dir::Down), {.x = 4, .y = 16})},
            .mover = ActorKit::movedBy<TopDownMovement::InputWalker>(FighterWalk(art, art.boxer), &Input::move),
            .parts = {BoxerFighter()}};
}

// The partner: its walker's frames standing, its flinch frame while Flinch holds a direction.
ActorKit::Actor Partner(const Art& art) {
    const auto flinching = [&](retropp::Dir lean, Sprite slot) {
        return ActorKit::LookRule{Flinch == lean, ActorKit::lookOf(art.sprites, slot, art.partner)};
    };
    return {.slot = "actors",
            .solid = true,
            .ownValues = {{Heading, retropp::Dir::None}, {Payload, 0}, {Flinch, retropp::Dir::None}},
            .look = {flinching(retropp::Dir::Up, kFlinchUp), flinching(retropp::Dir::Down, kFlinchDown),
                     flinching(retropp::Dir::Left, kFlinchLeft), flinching(retropp::Dir::Right, kFlinchRight)},
            .scripts = {&spar, &score, &flinchFromLeft, &flinchFromRight, &flinchFromAbove, &flinchFromBelow},
            .mover = ActorKit::movedBy<TopDownMovement::Walker>(FighterWalk(art, art.partner), Heading),
            .parts = {PartnerFighter()}};
}

// The heavy bag: solid where it hangs, swinging while Swinging holds.
ActorKit::Actor Bag(const Art& art) {
    return {.slot = "actors",
            .solid = true,
            .ownValues = {{Heading, retropp::Dir::None}, {Swinging, false}, {Payload, 0}},
            .look = {{Swinging, ActorKit::lookOf(art.sprites, kBagSwinging, art.bag)},
                     {ActorKit::lookOf(art.sprites, kBagStill, art.bag)}},
            .scripts = {&score, &swing},
            .mover = ActorKit::movedBy<Chain>(ChainConfig{.box = {.x = 4, .y = 10, .width = 8, .height = 4}}, Heading),
            .parts = {BagFighter()}};
}

// The sandbag: it crosses the floor through anything in its way but the walls, and the boxer walks
// through it.
ActorKit::Actor Sandbag(const Art& art) {
    const retropp::Animation rolling = Steps(art.sprites, kSandbag, art.sandbag);
    return {.slot = "actors",
            .solidToPlayer = false,
            .ownValues = {{Heading, retropp::Dir::None}},
            .scripts = {&sway},
            .mover = ActorKit::movedBy<TopDownMovement::Walker>(
                TopDownMovement::WalkerConfig{.speed = 1,
                                              .collision = retropp::IntRect{.x = 2, .y = 10, .width = 12, .height = 6},
                                              .walk = {.up = rolling, .down = rolling, .left = rolling, .right = rolling}},
                Heading),
            .parts = {SandbagFighter()}};
}

// ── The world ────────────────────────────────────────────────────────────────────────────────────

constexpr WorldKit::Place kRing{.layout = Layout::Gym, .area = Area::Ring};
constexpr retropp::Vec2i kBoxerStart{.x = 40, .y = 72};

// The gym: one layout of one area, the ring, drawn from its tile map, solid where its collision map says,
// and every actor in it.
WorldKit::World GymWorld(const Maps& maps, const Art& art) {
    return WorldKit::World{
        .layouts = {WorldKit::Layout{
            .name = "gym",
            .areas = {WorldKit::Area{
                .name = "ring",
                .layers = {{.name = "ground", .tiles = &maps.tiles, .art = Ground(art), .z = kGroundZ}},
                .actorSlots = {{.name = "actors", .z = kActorsZ}},
                .collision = &maps.collision,
                .actors = {{.name = "boxer", .actor = Boxer(art), .at = kBoxerStart},
                           {.name = "partner", .actor = Partner(art), .at = {.x = 112, .y = 56}},
                           {.name = "bag", .actor = Bag(art), .at = {.x = 16, .y = 12}},
                           {.name = "sandbag", .actor = Sandbag(art), .at = {.x = 48, .y = 100}}},
            }},
            .cellSize = kCell,
            .open = CollisionCell::Open,
            .view = kView,
        }},
    };
}

// ── The tick's own parts ─────────────────────────────────────────────────────────────────────────

// The side of an actor that lies the way it faces.
ActorKit::Side SideFacing(retropp::Dir facing) {
    switch (facing) {
        case retropp::Dir::Left: return ActorKit::Left;
        case retropp::Dir::Right: return ActorKit::Right;
        case retropp::Dir::Up: return ActorKit::Above;
        case retropp::Dir::Down:
        case retropp::Dir::None:
        default: return ActorKit::Below;
    }
}

// Every strike that met a body last tick: the boxer's are hits, the ones on the boxer are taken.
void CountHits(State& state) {
    for (const CombatKit::Contact& contact : state.scene.fighters().contacts()) {
        if (contact.striker == state.boxer) {
            ++state.hits;
        }
        if (contact.struck == state.boxer) {
            ++state.taken;
        }
    }
}

// ── Drawing ──────────────────────────────────────────────────────────────────────────────────────

// Whether the actor `id` is in the off half of its flicker: out of reach, on ticks 4–7, 12–15, … of it.
bool FlickeredOff(const CombatKit::Fighters& fighters, ActorKit::Id id) {
    const std::optional<CombatKit::Elapsed> out = fighters.invincible(id);
    return out && (out->elapsed / 4) % 2 == 1;
}

// The actors' sprites with the boxer's and the partner's flicker and gloves: each of the two is dropped on
// the off ticks of its flicker, and its glove is drawn on kPunch while its punch is out — in front of it,
// or behind it when it faces up.
LayerKit::Sprites Dressed(const State& state, const Art& art, LayerKit::Sprites sprites) {
    const ActorKit::Actors& actors = state.scene.actors();
    const CombatKit::Fighters& fighters = state.scene.fighters();
    struct Puncher {
        std::string_view name;
        ActorKit::Id id;
        retropp::PaletteId palette;
    };
    for (const Puncher& puncher : {Puncher{"boxer", state.boxer, art.boxer}, Puncher{"partner", state.partner, art.partner}}) {
        const ActorKit::Id id = puncher.id;
        if (!fighters.has(id)) {
            continue;   // a frame drawn before the first tick: the fighters have their rows from it on
        }
        const std::string key = actors.key(id);
        const auto own = std::find_if(sprites.begin(), sprites.end(),
                                      [&](const retropp::Sprite& sprite) { return sprite.key.value == key; });
        if (own == sprites.end()) {
            continue;
        }
        const std::int32_t z = own->z;
        if (FlickeredOff(fighters, id)) {
            sprites.erase(own);
        }
        const std::optional<CombatKit::Playing> move = fighters.active(id);
        if (!move || move->phase != CombatKit::Phase::Active) {
            continue;
        }
        const retropp::Dir facing = actors.facing(id);
        const retropp::IntRect reach = CombatKit::faced(kPunch, facing);
        const retropp::Vec2i at = actors.position(id);
        const retropp::AssetSlot& glove = art.small[kGlove];
        sprites.push_back(retropp::Sprite{.key = "glove:" + std::string{puncher.name},
                                          .x = at.x + reach.x,
                                          .y = at.y + reach.y,
                                          .z = facing == retropp::Dir::Up ? z - 1 : z + 1,
                                          .size = glove.dimensions,
                                          .atlas = art.small.atlasId,
                                          .tile = glove.tile,
                                          .palette = puncher.palette});
    }
    return sprites;
}

// The count along the top: the hits landed and taken on the first line, the points on the second.
LayerKit::Sprites Count(const State& state, const Art& art) {
    LayerKit::Sprites line = TextKit::Text("hud:hits", "HITS " + std::to_string(state.hits) + "  TAKEN " +
                                                           std::to_string(state.taken),
                                           {.x = 8, .y = 0}, art.font);
    for (retropp::Sprite& sprite :
         TextKit::Text("hud:points", "POINTS " + std::to_string(state.points), {.x = 8, .y = 8}, art.font)) {
        line.push_back(std::move(sprite));
    }
    return line;
}

}  // namespace

int main() {
    retropp::EngineConfig::setActive(retropp::EngineConfig{
        .identity = {.organization = "Retro++", .application = "WorldKit Gym"},
        .window = {.title = "WorldKit — the gym"},
        .timing = retropp::TimingProfile{.tickPeriodNs = retropp::TickPeriodNs::Hz60},
        .enhancements = {.windowScale = 4},
    });

    retropp::SteadyClock clock;
    retropp::SdlPlatform platform;
    retropp::Renderer renderer{platform.device(), platform.sdlWindow()};
    retropp::RunLoop loop{clock};
    retropp::ActionMap actions{
        {Action::Jab, {SDL_SCANCODE_Z, retropp::PadButton::FaceLabelB}},
        {Action::Hook, {SDL_SCANCODE_X, retropp::PadButton::FaceLabelA}},
        {Action::Toss, {SDL_SCANCODE_C, retropp::PadButton::FaceLabelY}},
    };
    actions.add(retropp::presets::directional(Action::Up, Action::Down, Action::Left, Action::Right));
    platform.actions(actions);

    const Art art = loadArt(renderer);
    const Maps maps = loadMaps();
    const WorldKit::World world = GymWorld(maps, art);
    WorldKit::validate(world);
    const std::int32_t hudZ = WorldKit::TopZ(world) + 1;   // the count, over the whole world

    // Handed to the scene once: the gym's value, and what the gym does for its command.
    const ScriptKit::Bindings<State> bindings{{Points, &State::points}};
    const ActorKit::Handlers<State> handlers{
        {gym::Punch, [](State& state, ActorKit::Id asker, const ScriptKit::Arguments& arguments) {
             (void)state.scene.fighters().begin(asker, arguments.text(0));
         }},
    };
    const ActorKit::Config config{.bindings = &bindings, .handlers = &handlers};

    // The scene: the world, the camera on the ring, and the config. The camera follows the boxer.
    State state{.scene = WorldKit::Scene{world, WorldKit::Camera{kRing.layout, kRing.area}, config}};
    state.boxer = state.scene.actor("boxer").id();
    state.partner = state.scene.actor("partner").id();
    state.scene.follow(state.boxer);

    loop.simTick([&](const retropp::InputState& in) {
        const Input input = readInput(in);
        if (input.toss) {
            state.scene.actors().raise(state.boxer, Toss, SideFacing(state.scene.actors().facing(state.boxer)));
        }
        (void)state.scene.tick(input, state);
        CountHits(state);
    });

    const auto dress = [&](WorldKit::Place, std::string_view, LayerKit::Sprites sprites) {
        return Dressed(state, art, std::move(sprites));
    };

    retropp::FrameDrawState frame;
    loop.renderLoop([&] {
        frame.layers = state.scene.layers(state, dress);
        frame.layers.push_back(LayerKit::SpriteLayer("hud:count", hudZ, {Count(state, art)}));
        frame.regions = state.scene.fade();
        renderer.renderFrame(frame);
    });

    retropp::WindowedHost{loop, platform}.run();
    return 0;
}
