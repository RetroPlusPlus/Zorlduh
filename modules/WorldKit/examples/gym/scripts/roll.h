// A ball's scripts. `roll` removes the ball once it has stopped: from its first tick it notes where it is,
// and on any tick it stands where it stood the tick before — against the ropes or something solid — it is
// removed. `spent` removes it on the tick after its strike lands: CombatKit raises Hit on the ball.
#pragma once

#include "../gym.h"

namespace gym {

inline const ScriptKit::Script roll{
    .name = "roll",
    .on = Enter,
    .body = {
        loop({
            set(WasX, ActorKit::X),
            set(WasY, ActorKit::Y),
            wait(1),
            when(ActorKit::X == WasX && ActorKit::Y == WasY, {ActorKit::remove()}),
        }),
    },
};

inline const ScriptKit::Script spent{
    .name = "spent",
    .on = Hit,
    .body = {ActorKit::remove()},
};

}  // namespace gym
