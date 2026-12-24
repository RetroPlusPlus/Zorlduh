// The current area's name in the HUD strip, for the sprite layer over the world.
//
//     LayerKit::SpriteLayer("hud", HudZ(world),
//                           {AreaName(state, assets), CoinCount(state, assets), HeartMeter(state, assets)});
#pragma once

#include "assets/assets.h"
#include "game/sim.h"
#include "LayerKit/types.h"

namespace zorlduh {

// The current area's name in the HUD strip, typed out as the game's reveal advances: on the strip's top
// row, right-aligned within kAreaNameWidth from kAreaNameAt (layout.h), in the game's font with its shadow,
// keyed "area-name:<n>" per character. In screen pixels, on a layer that holds still as the world scrolls.
[[nodiscard]] LayerKit::Sprites AreaName(const GameState& state, const Assets& assets);

}  // namespace zorlduh
