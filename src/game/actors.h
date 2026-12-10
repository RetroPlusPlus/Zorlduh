// The game's actors as values: the hero the player moves, and a readable thing. The world lists them
// (areas.h), and the scene spawns and runs them.
//
//     WorldKit::WorldActor hero{.name = std::string{zorlduh::kHeroName}, .actor = zorlduh::Hero(walk),
//                               .in = {Overworld, Meadow}, .at = zorlduh::kPlayerStart};
//     WorldKit::AreaActor sign{.actor = zorlduh::Readable(zorlduh::signs()[0]), .at = {48, 32}};
#pragma once

#include <string_view>

#include "ActorKit/actor.h"
#include "TopDownMovement/walker.h"

#include "game/signs.h"

namespace zorlduh {

// The name the world gives the hero, by which the game finds its id in the scene.
inline constexpr std::string_view kHeroName = "hero";

// The hero: solid, walked by the pad's directions through `walk`, drawn at the actor slot as its walker's
// frame. Pressing Interact acts on the actor it faces, and it sets off the touch and near triggers of the
// actors it meets.
[[nodiscard]] ActorKit::Actor Hero(const TopDownMovement::WalkerConfig& walk);

// A readable thing: an unseen box one cell across, read with Interact from any side. The area's map draws
// the sign or the rock on its cell, and the collision map holds the cell solid.
[[nodiscard]] ActorKit::Actor Readable(const Sign& sign);

}  // namespace zorlduh
