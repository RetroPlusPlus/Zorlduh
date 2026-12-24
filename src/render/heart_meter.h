// The hero's hearts in the HUD strip, for the sprite layer over the world.
//
//     LayerKit::SpriteLayer("hud", HudZ(world),
//                           {AreaName(state, assets), CoinCount(state, assets), HeartMeter(state, assets)});
#pragma once

#include "assets/assets.h"
#include "game/sim.h"
#include "LayerKit/types.h"

namespace zorlduh {

// Three hearts on the strip's top row, the first at kHeartsAt (layout.h) and each next 8 px to its right,
// showing the state's hearts in half-heart steps, filled from the left: heart i (0, 1, 2) is Heart::Full at
// 2(i + 1) halves or more, Heart::Half at 2i + 1, and Heart::Empty at 2i or fewer. So 6 shows three full
// hearts, 5 two full and a half, and 0 three empty. Each is the hearts sheet's slot through the hearts
// palette, keyed "heart:<i>". In screen pixels, on a layer that holds still as the world scrolls.
[[nodiscard]] LayerKit::Sprites HeartMeter(const GameState& state, const Assets& assets);

}  // namespace zorlduh
