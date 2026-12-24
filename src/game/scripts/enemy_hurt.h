// An enemy hit by the sword: its health goes down by the hit's payload, and at 0 it dies — the game hears
// of it through died, the enemy leaves `drop` where it stood, kHeartDropOffset from its position, and the
// enemy is removed from the world. One function makes the script, handed the actor the enemy leaves.
#pragma once

#include "ActorKit/actor.h"
#include "ActorKit/commands.h"

#include "game/combat.h"
#include "game/scripting.h"

namespace zorlduh {

// `when` reads Health after the set has asked for its new value, so the script carries on at the next tick
// and reads the health with the hit taken off.
[[nodiscard]] inline ScriptKit::Script enemyHurt(const ActorKit::Actor& drop) {
    return {
        .name = "enemy hurt",
        .on = Hurt,
        .body = {set(Health, Health - Payload),
                 when(Health <= 0, {died(), ActorKit::spawn(drop, kHeartDropOffset), ActorKit::remove()})},
    };
}

}  // namespace zorlduh
