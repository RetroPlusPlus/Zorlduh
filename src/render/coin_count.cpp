#include "render/coin_count.h"

#include <string>

#include "TextKit/text.h"

namespace zorlduh {

LayerKit::Sprites CoinCount(const GameState& state, const Assets& assets) {
    return TextKit::Text("coins", "COINS " + std::to_string(state.coins), {.x = 8, .y = 4}, assets.font);
}

}  // namespace zorlduh
