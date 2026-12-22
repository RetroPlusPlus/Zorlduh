// An enemy's wander: from the camera's coming into its area, it walks down, left, up, and right, round and
// round, each leg kWanderWalkTicks of walking and kWanderStandTicks of standing. It walks half a pixel a
// tick (SlowWalker), so each leg is 12 pixels and a round ends where it began.
#pragma once

#include "retropp/input_actions.h"

#include "game/combat.h"
#include "game/scripting.h"

namespace zorlduh {

// One round of the wander: each way in turn, clockwise from down, walked and then stood.
[[nodiscard]] inline ScriptKit::Body wanderRound() {
    ScriptKit::Body round;
    for (const retropp::Dir way : {retropp::Dir::Down, retropp::Dir::Left, retropp::Dir::Up, retropp::Dir::Right}) {
        round.push_back(set(Heading, way));
        round.push_back(wait(kWanderWalkTicks));
        round.push_back(set(Heading, retropp::Dir::None));
        round.push_back(wait(kWanderStandTicks));
    }
    return round;
}

inline const ScriptKit::Script wander{
    .name = "wander",
    .on = Enter,
    .body = {loop(wanderRound())},
};

}  // namespace zorlduh
