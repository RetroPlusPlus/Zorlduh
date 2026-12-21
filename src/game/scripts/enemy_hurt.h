// An enemy hit by the sword: its health goes down by the hit's payload, and at 0 it dies — the game hears
// of it through died, and the enemy is removed from the world.
#pragma once

#include "ActorKit/commands.h"

#include "game/scripting.h"

namespace zorlduh {

// `when` reads Health after the set has asked for its new value, so the script carries on at the next tick
// and reads the health with the hit taken off.
inline const ScriptKit::Script enemyHurt{
    .name = "enemy hurt",
    .on = Hurt,
    .body = {set(Health, Health - Payload), when(Health <= 0, {died(), ActorKit::remove()})},
};

}  // namespace zorlduh
