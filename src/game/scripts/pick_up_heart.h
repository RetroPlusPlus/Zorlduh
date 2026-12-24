// A heart's script: the hero walking onto it takes it — the hearts go up by kHeartPickupHalves, to
// kFullHearts at most, the game hears of it through taken, and the heart is removed from the world. At full
// hearts it is taken all the same, the hearts staying at kFullHearts.
#pragma once

#include "ActorKit/commands.h"

#include "game/combat.h"
#include "game/scripting.h"

namespace zorlduh {

inline const ScriptKit::Script pickUpHeart{
    .name = "pick up heart",
    .on = Touch,
    .body = {set(Hearts, ScriptKit::min(Hearts + kHeartPickupHalves, kFullHearts)), taken(), ActorKit::remove()},
};

}  // namespace zorlduh
