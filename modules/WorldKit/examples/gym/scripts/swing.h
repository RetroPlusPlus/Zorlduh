// The bag's swing: hurt, the bag swings on its chain for half a second. Its look swings while Swinging
// holds, and its body is out of play for as long, so a punch lands on it again only once it hangs still.
#pragma once

#include "../gym.h"

namespace gym {

inline const ScriptKit::Script swing{
    .name = "swing",
    .on = Hurt,
    .body = {set(Swinging, true), wait(500ms), set(Swinging, false)},
};

}  // namespace gym
