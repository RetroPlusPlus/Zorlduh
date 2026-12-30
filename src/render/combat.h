// What combat puts on screen: the hero's sword while it swings, the swish behind its sweep, and the hero's
// flicker while it is out of reach. All three reach the frame through the scene's dress function, beside the
// hero's own sprite.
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
// along the way the hero faces, centered across it, its tip at the far edge of the strike's box: the upright
// frame as drawn facing up, turned a half turn facing down, and turned a quarter turn — a sprite of the
// frame's height by its width — facing left or right. It stands at the hero's z, behind the hero facing up,
// in the hero's area's pixels.
[[nodiscard]] LayerKit::Sprites Sword(const GameState& state, const Assets& assets);

// The swish behind the blade on ticks 2–7 of the swing, one 24×24 sprite keyed "swish"; an empty list on
// every other tick. Its frames are the swish sheet's three in turn — the arc to the diagonal on ticks 2–3,
// the whole arc on 4–5, the arc fading on 6–7 — drawn round the hero's center from its right-hand side to
// straight ahead, turned with the hero by quarter turns. It stands at the sword's z, in the hero's area's
// pixels.
[[nodiscard]] LayerKit::Sprites Swish(const GameState& state, const Assets& assets);

// Whether the hero's sprite is drawn this tick: false on the ticks 4–7, 12–15, … of its time out of reach,
// so it flickers; true otherwise.
[[nodiscard]] bool HeroShown(const GameState& state);

// The scene's sprites of `slot` in `place`, with combat's put in: at the hero's place and the actor slot,
// the hero's sprite dropped while HeroShown is false, and the swish and the sword added, the swish first so
// the blade draws over it. Every other slot and place keeps its sprites as they are.
[[nodiscard]] LayerKit::Sprites DressActors(const GameState& state, const Assets& assets, WorldKit::Place place,
                                            std::string_view slot, LayerKit::Sprites sprites);

}  // namespace zorlduh
