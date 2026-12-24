#include "render/heart_meter.h"

#include <array>
#include <cstddef>

#include "render/layout.h"

namespace zorlduh {

namespace {

// The three hearts' keys, one per heart, left to right.
constexpr std::array<const char*, 3> kHeartKeys{"heart:0", "heart:1", "heart:2"};

// The width of one heart on the strip.
constexpr int kHeartStep = 8;

// What heart `i` shows with `halves` halves left.
Heart heartAt(int i, int halves) {
    if (halves >= 2 * (i + 1)) {
        return Heart::Full;
    }
    if (halves == 2 * i + 1) {
        return Heart::Half;
    }
    return Heart::Empty;
}

}  // namespace

LayerKit::Sprites HeartMeter(const GameState& state, const Assets& assets) {
    LayerKit::Sprites hearts;
    for (std::size_t i = 0; i < kHeartKeys.size(); ++i) {
        const int n = static_cast<int>(i);
        const retropp::AssetSlot& slot = assets.hearts[static_cast<std::size_t>(heartAt(n, state.hearts))];
        hearts.push_back(retropp::Sprite{.key = kHeartKeys[i],
                                         .x = kHeartsAt.x + kHeartStep * n,
                                         .y = kHeartsAt.y,
                                         .size = slot.dimensions,
                                         .atlas = assets.hearts.atlasId,
                                         .tile = slot.tile,
                                         .palette = assets.palettes.hearts});
    }
    return hearts;
}

}  // namespace zorlduh
