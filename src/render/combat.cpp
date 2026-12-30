#include "render/combat.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>

#include "retropp/draw_state.h"
#include "retropp/geometry.h"
#include "retropp/input_actions.h"

#include "CombatKit/faced.h"
#include "CombatKit/fighters.h"

#include "game/areas.h"
#include "game/combat.h"

namespace zorlduh {

namespace {

// Where the sword's sprite stands at one position of the sweep while the hero faces down, in the hero's
// pixels; which of the sword's sheets it shows; and how many quarter turns clockwise that frame is turned.
struct SwordPose {
    retropp::Vec2i at;
    SwordLook look = SwordLook::Up;
    int quarterTurns = 0;
};

// One pose for each position of kSwordSweep, in its order. The grip lies at the hero's edge and the tip at
// the far end of the position's strike.
constexpr std::array<SwordPose, kSwordSweep.size()> kSwordPoses{{
    {.at = {.x = -12, .y = 2}, .look = SwordLook::Up, .quarterTurns = 3},         // tip to the left
    {.at = {.x = -16, .y = 6}, .look = SwordLook::Diagonal, .quarterTurns = 2},   // tip down and left
    {.at = {.x = 0, .y = 8}, .look = SwordLook::Up, .quarterTurns = 2},           // tip down
}};

// Where the swish's frame stands while the hero faces down, in the hero's pixels: a 24×24 frame holding
// the quarter circle round the hero's center from the left of the screen round to below it.
constexpr retropp::IntRect kSwishBox{.x = -12, .y = 4, .width = 24, .height = 24};

// The ticks of the swing each frame of the swish shows on, in slot order: to the diagonal, the whole arc,
// the arc fading.
struct SwishFrame {
    int from = 0;
    int to = 0;
};
constexpr std::array<SwishFrame, 3> kSwishFrames{{{.from = 2, .to = 4}, {.from = 4, .to = 6}, {.from = 6, .to = 8}}};

// The quarter turns clockwise that take a pose facing down to the same pose facing `facing`, as
// Faced::turned turns the strikes.
int turnsFacing(retropp::Dir facing) noexcept {
    switch (facing) {
        case retropp::Dir::Left: return 1;
        case retropp::Dir::Up: return 2;
        case retropp::Dir::Right: return 3;
        case retropp::Dir::Down:
        case retropp::Dir::None:
        default: return 0;
    }
}

// The position of the sweep on tick `tick` of the swing: the first whose ticks it is before the end of,
// and the last, held ahead, after the sweep.
std::size_t positionAt(int tick) noexcept {
    for (std::size_t n = 0; n < kSwordSweep.size(); ++n) {
        if (tick < kSwordSweep[n].to) {
            return n;
        }
    }
    return kSwordSweep.size() - 1;
}

// The sheet a pose of the sword draws from.
const retropp::AtlasManifest& sheetOf(const Assets& assets, SwordLook look) noexcept {
    return look == SwordLook::Diagonal ? assets.swordDiagonal : assets.sword;
}

}  // namespace

LayerKit::Sprites Sword(const GameState& state, const Assets& assets) {
    const CombatKit::Fighters& fighters = state.scene.fighters();
    if (!fighters.has(state.hero)) {
        return {};
    }
    const std::optional<CombatKit::Playing> swing = fighters.active(state.hero);
    if (!swing) {
        return {};
    }
    const ActorKit::Actors& actors = state.scene.actors();
    const retropp::Dir facing = actors.facing(state.hero);
    const SwordPose& pose = kSwordPoses[positionAt(swing->tick)];
    const retropp::AtlasManifest& sheet = sheetOf(assets, pose.look);
    const retropp::AssetSlot& frame = sheet.slots.at(0);
    const retropp::IntRect downward{.x = pose.at.x, .y = pose.at.y, .width = frame.dimensions.width,
                                    .height = frame.dimensions.height};
    const retropp::IntRect turned = CombatKit::faced(CombatKit::Faced::turned(downward, kFrame), facing);
    const retropp::Vec2i at = actors.position(state.hero);
    const retropp::IntRect box = actors.box(state.hero);
    const std::int32_t heroZ = box.y + box.height;
    return {retropp::Sprite{.key = "sword",
                            .x = at.x + turned.x,
                            .y = at.y + turned.y,
                            .z = facing == retropp::Dir::Up ? heroZ - 1 : heroZ,
                            .size = frame.dimensions,
                            .atlas = sheet.atlasId,
                            .tile = frame.tile,
                            .palette = assets.palettes.sword,
                            .rotation = static_cast<retropp::Rotation>((pose.quarterTurns + turnsFacing(facing)) % 4)}};
}

LayerKit::Sprites Swish(const GameState& state, const Assets& assets) {
    const CombatKit::Fighters& fighters = state.scene.fighters();
    if (!fighters.has(state.hero)) {
        return {};
    }
    const std::optional<CombatKit::Playing> swing = fighters.active(state.hero);
    if (!swing) {
        return {};
    }
    std::optional<std::size_t> shown;
    for (std::size_t n = 0; n < kSwishFrames.size(); ++n) {
        if (kSwishFrames[n].from <= swing->tick && swing->tick < kSwishFrames[n].to) {
            shown = n;
        }
    }
    if (!shown) {
        return {};
    }
    const ActorKit::Actors& actors = state.scene.actors();
    const retropp::Dir facing = actors.facing(state.hero);
    const retropp::AssetSlot& frame = assets.swish.slots.at(*shown);
    const retropp::IntRect turned = CombatKit::faced(CombatKit::Faced::turned(kSwishBox, kFrame), facing);
    const retropp::Vec2i at = actors.position(state.hero);
    const retropp::IntRect box = actors.box(state.hero);
    const std::int32_t heroZ = box.y + box.height;
    return {retropp::Sprite{.key = "swish",
                            .x = at.x + turned.x,
                            .y = at.y + turned.y,
                            .z = facing == retropp::Dir::Up ? heroZ - 1 : heroZ,
                            .size = frame.dimensions,
                            .atlas = assets.swish.atlasId,
                            .tile = frame.tile,
                            .palette = assets.palettes.swish,
                            .rotation = static_cast<retropp::Rotation>(turnsFacing(facing))}};
}

bool HeroShown(const GameState& state) {
    const CombatKit::Fighters& fighters = state.scene.fighters();
    if (!fighters.has(state.hero)) {
        return true;
    }
    const std::optional<CombatKit::Elapsed> out = fighters.invincible(state.hero);
    return !out || (out->elapsed / 4) % 2 == 0;
}

LayerKit::Sprites DressActors(const GameState& state, const Assets& assets, WorldKit::Place place,
                              std::string_view slot, LayerKit::Sprites sprites) {
    const ActorKit::Actors& actors = state.scene.actors();
    if (slot != kActorSlot || place != actors.place(state.hero)) {
        return sprites;
    }
    if (!HeroShown(state)) {
        const std::string key = actors.key(state.hero);
        std::erase_if(sprites, [&](const retropp::Sprite& sprite) { return sprite.key.value == key; });
    }
    for (retropp::Sprite& sprite : Swish(state, assets)) {
        sprites.push_back(std::move(sprite));
    }
    for (retropp::Sprite& sprite : Sword(state, assets)) {
        sprites.push_back(std::move(sprite));
    }
    return sprites;
}

}  // namespace zorlduh
