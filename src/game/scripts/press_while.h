// A switch an actor lists: touched, it makes `pressed` true, holds while `held` does, and makes it false
// again. The pressure plate is pressed while the hero stands on it with pressWhile(Pressed,
// ActorKit::Touched).
#pragma once

#include "game/scripting.h"

namespace zorlduh {

[[nodiscard]] inline ScriptKit::Script pressWhile(ScriptKit::Value<bool> pressed, ScriptKit::Value<bool> held) {
    return {
        .name = "press",
        .on = Touch,
        .body = {set(pressed, true), waitWhile(held), set(pressed, false)},
    };
}

}  // namespace zorlduh
