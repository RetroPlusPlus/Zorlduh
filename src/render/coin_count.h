// The coins the hero carries, in the HUD strip, for the sprite layer over the world.
//
//     LayerKit::SpriteLayer("hud", HudZ(world), {AreaName(state, assets), CoinCount(state, assets)});
#pragma once

#include "assets/assets.h"
#include "game/sim.h"
#include "LayerKit/types.h"

namespace zorlduh {

// "COINS" and the state's count, at the strip's left with an 8 px margin, 4 px down, in the game's font
// with its shadow, keyed "coins:<n>" per character: "COINS 0" at the start of a game. In screen pixels, on
// a layer that holds still as the world scrolls.
[[nodiscard]] LayerKit::Sprites CoinCount(const GameState& state, const Assets& assets);

}  // namespace zorlduh
