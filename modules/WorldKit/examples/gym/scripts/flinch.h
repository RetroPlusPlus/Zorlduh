// The partner's flinches, one script for each side a hit can come from: hit from the left, the partner
// leans to the right for 300 ms, and so on round. CombatKit raises Hurt with the side the striker lies on,
// and each script's `from` picks its side. Its look shows the lean while Flinch holds a direction.
#pragma once

#include <string_view>

#include "../gym.h"

namespace gym {

// The flinch named `name` for a hit from `side`: the partner leans `away`.
inline ScriptKit::Script flinch(std::string_view name, ActorKit::Side side, retropp::Dir away) {
    return {
        .name = name,
        .on = Hurt,
        .from = side,
        .body = {set(Flinch, away), wait(300ms), set(Flinch, retropp::Dir::None)},
    };
}

inline const ScriptKit::Script flinchFromLeft = flinch("flinch from left", ActorKit::Left, retropp::Dir::Right);
inline const ScriptKit::Script flinchFromRight = flinch("flinch from right", ActorKit::Right, retropp::Dir::Left);
inline const ScriptKit::Script flinchFromAbove = flinch("flinch from above", ActorKit::Above, retropp::Dir::Down);
inline const ScriptKit::Script flinchFromBelow = flinch("flinch from below", ActorKit::Below, retropp::Dir::Up);

}  // namespace gym
