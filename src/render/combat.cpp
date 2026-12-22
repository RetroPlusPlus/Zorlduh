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
// pixels; which of the sheet's frames it shows; and how many quarter turns clockwise that frame is turned.
struct SwordPose {
    retropp::Vec2i at;
    SwordLook look = SwordLook::Up;
    int quarterTurns = 0;
};

// One pose for each position of kSwordSweep, in its order. The grip lies inside the hero's frame and the
// tip at the far end of the position's strike.
constexpr std::array<SwordPose, kSwordSweep.size()> kSwordPoses{{
    {.at = {.x = -12, .y = 2}, .look = SwordLook::Up, .quarterTurns = 3},         // tip to the left
    {.at = {.x = -10, .y = 10}, .look = SwordLook::Diagonal, .quarterTurns = 2},  // tip down and left
    {.at = {.x = 0, .y = 8}, .look = SwordLook::Up, .quarterTurns = 2},           // tip down
}};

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
    const retropp::AssetSlot& frame = assets.sword.slots.at(static_cast<std::size_t>(pose.look));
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
                            .atlas = assets.sword.atlasId,
                            .tile = frame.tile,
                            .palette = assets.palettes.sword,
                            .rotation = static_cast<retropp::Rotation>((pose.quarterTurns + turnsFacing(facing)) % 4)}};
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
    for (retropp::Sprite& sprite : Sword(state, assets)) {
        sprites.push_back(std::move(sprite));
    }
    return sprites;
}

}  // namespace zorlduh
