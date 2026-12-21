// What combat puts on screen: the hero's sword while it swings, and the hero's flicker while it is out of
// reach. Both reach the frame through the scene's dress function, beside the hero's own sprite.
//
//     frame.layers = state.scene.layers(state, [&](WorldKit::Place place, std::string_view slot,
//                                                  LayerKit::Sprites sprites) {
//         return zorlduh::DressActors(state, assets, place, slot, std::move(sprites));
//     });
#pragma once

#include <string_view>

#include "LayerKit/types.h"
#include "WorldKit/area.h"

#include "assets/assets.h"
#include "game/sim.h"

namespace zorlduh {

// The sword while the hero's swing runs, one sprite keyed "sword"; an empty list between swings. The blade lies
// along the way the hero faces, centered across it, its tip at the far edge of the strike's box: the sword
// sheet's frame as drawn facing up, turned a half turn facing down, and turned a quarter turn — a sprite
// of the frame's height by its width — facing left or right. It stands at the hero's z, behind the hero
// facing up, in the hero's area's pixels.
[[nodiscard]] LayerKit::Sprites Sword(const GameState& state, const Assets& assets);

// Whether the hero's sprite is drawn this tick: false on the ticks 4–7, 12–15, … of its time out of reach,
// so it flickers; true otherwise.
[[nodiscard]] bool HeroShown(const GameState& state);

// The scene's sprites of `slot` in `place`, with combat's put in: at the hero's place and the actor slot,
// the hero's sprite dropped while HeroShown is false and the sword added. Every other slot and place keeps
// its sprites as they are.
[[nodiscard]] LayerKit::Sprites DressActors(const GameState& state, const Assets& assets, WorldKit::Place place,
                                            std::string_view slot, LayerKit::Sprites sprites);

}  // namespace zorlduh
