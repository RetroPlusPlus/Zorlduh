// The partner's and the bag's scoring: hurt from any side, the target adds what the strike carried to the
// gym's Points. CombatKit writes each strike's payload to the target's own Payload before it raises Hurt,
// so the script reads it on the tick it starts. gym.cpp draws Points along the top of the screen.
#pragma once

#include "../gym.h"

namespace gym {

inline const ScriptKit::Script score{
    .name = "score",
    .on = Hurt,
    .body = {set(Points, Points + Payload)},
};

}  // namespace gym
