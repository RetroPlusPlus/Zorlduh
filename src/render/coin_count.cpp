#include "render/coin_count.h"

#include <string>

#include "TextKit/text.h"

#include "render/layout.h"

namespace zorlduh {

LayerKit::Sprites CoinCount(const GameState& state, const Assets& assets) {
    return TextKit::Text("coins", "COINS " + std::to_string(state.coins), kCoinsAt, assets.font);
}

}  // namespace zorlduh
