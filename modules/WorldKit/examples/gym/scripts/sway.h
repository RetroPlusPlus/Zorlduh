// The sandbag's script: it crosses the floor, a second to the right and a second back, for as long as the
// gym runs. It steers its walker through its own Heading. Its strike, a hazard, hurts the boxer it crosses.
#pragma once

#include "../gym.h"

namespace gym {

inline const ScriptKit::Script sway{
    .name = "sway",
    .on = Enter,
    .body = {
        loop({set(Heading, retropp::Dir::Right), wait(1s), set(Heading, retropp::Dir::Left), wait(1s)}),
    },
};

}  // namespace gym
