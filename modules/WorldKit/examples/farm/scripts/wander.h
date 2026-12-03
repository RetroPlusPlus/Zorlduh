// A hen's third script, its day: from a second after the camera comes into the field, the hen wanders — it
// walks for most of a second, stands for about a second, turns clockwise, and walks again, round after
// round. Once a round ends with its three eggs laid, it goes to roost: it lines its feet up with the
// field's gate, walks out through it, and is hidden there, as its entry's AtEdge::Hide says. Each hen is
// handed the way it sets off first. It steers its walker through its own Heading, and the walker stops it at
// the fence and at anything solid in its way but the hero, which it walks through.
//
// Hidden, the hen holds in the script's last wait for as long as its Heading stays Left. farm.cpp brings it
// back with its Heading set to Dir::None, so the wait ends on its next tick and the script with it.
#pragma once

#include <utility>

#include "../farm.h"

namespace farm {

// The direction a quarter turn clockwise from `way`.
constexpr retropp::Dir clockwise(retropp::Dir way) {
    switch (way) {
        case retropp::Dir::Up: return retropp::Dir::Right;
        case retropp::Dir::Right: return retropp::Dir::Down;
        case retropp::Dir::Down: return retropp::Dir::Left;
        case retropp::Dir::Left: return retropp::Dir::Up;
        case retropp::Dir::None:
        default: return retropp::Dir::None;
    }
}

inline ScriptKit::Script wander(retropp::Dir first) {
    // One round: a leg each way, starting with `first`.
    ScriptKit::Body round;
    retropp::Dir way = first;
    for (int leg = 0; leg < 4; ++leg) {
        round.push_back(set(Heading, way));
        round.push_back(wait(700ms));
        round.push_back(set(Heading, retropp::Dir::None));
        round.push_back(wait(900ms));
        way = clockwise(way);
    }
    return {
        .name = "wander",
        .on = Enter,
        .body = {
            wait(1s),
            loopWhile(Laid < 3, std::move(round)),
            // To roost: down or up until the hen's feet are within the gate's rows, then out through it.
            loopWhile(ActorKit::Y + kSmallFeet.y < kFieldGateTop, {set(Heading, retropp::Dir::Down), wait(1)}),
            loopWhile(ActorKit::Y + kSmallFeet.y + kSmallFeet.height > kFieldGateBottom,
                      {set(Heading, retropp::Dir::Up), wait(1)}),
            set(Heading, retropp::Dir::Left),
            waitWhile(Heading == retropp::Dir::Left),
        },
    };
}

}  // namespace farm
