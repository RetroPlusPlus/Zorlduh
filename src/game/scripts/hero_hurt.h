// The hero touched by an enemy: its hearts go down by the touch's payload, to 0 at the least. The game
// ends the run when they reach 0.
#pragma once

#include "game/scripting.h"

namespace zorlduh {

inline const ScriptKit::Script heroHurt{
    .name = "hero hurt",
    .on = Hurt,
    .body = {set(Hearts, max(Hearts - Payload, 0))},
};

}  // namespace zorlduh
