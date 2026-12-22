// The partner's script: from a second after it comes into the ring, the partner closes in on the boxer at
// half the boxer's pace — first onto the boxer's row, then along it — and once it is within kLevel pixels
// of the row and kReach pixels across, it turns to face the boxer and asks for its jab, then waits a second
// before it closes in again. It steers its walker through its own Heading; the jab starts through the
// punch command, whose handler in gym.cpp hands it to the scene's fighters.
//
// While a stun or a knockback holds the partner, its walker stands or is pushed whatever its Heading says,
// and the script runs on: the jab it asks for then is refused, and it closes in again a second later.
#pragma once

#include "../gym.h"

namespace gym {

// A step that heads the walker one way for a tick and stands it the next: half a pixel a tick.
inline ScriptKit::Body halfStep(ScriptKit::Expr<bool> forward, retropp::Dir ahead, retropp::Dir back) {
    return {
        when(forward, {set(Heading, ahead)}).otherwise({set(Heading, back)}),
        wait(1),
        set(Heading, retropp::Dir::None),
        wait(1),
    };
}

inline const ScriptKit::Script spar{
    .name = "spar",
    .on = Enter,
    .body = {
        wait(1s),
        loop({
            when(max(ActorKit::PlayerY - ActorKit::Y, ActorKit::Y - ActorKit::PlayerY) > kLevel,
                 halfStep(ActorKit::PlayerY > ActorKit::Y, retropp::Dir::Down, retropp::Dir::Up))
                .orWhen(max(ActorKit::PlayerX - ActorKit::X, ActorKit::X - ActorKit::PlayerX) > kReach,
                        halfStep(ActorKit::PlayerX > ActorKit::X, retropp::Dir::Right, retropp::Dir::Left))
                .otherwise({
                    // Face the boxer: a tick's heading turns the walker, though the boxer stops the step.
                    when(ActorKit::PlayerX > ActorKit::X, {set(Heading, retropp::Dir::Right)})
                        .otherwise({set(Heading, retropp::Dir::Left)}),
                    wait(1),
                    set(Heading, retropp::Dir::None),
                    punch("jab"),
                    wait(1s),
                }),
        }),
    },
};

}  // namespace gym
