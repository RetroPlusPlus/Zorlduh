// CombatKit's triggers, for a script's `on`: Hit when this actor's strike meets a body, Hurt when a
// strike meets this actor's body.
//
//     const ScriptKit::Script flinch{.name = "flinch", .on = CombatKit::Hurt, .from = ActorKit::Left,
//                                    .body = {set(Heading, retropp::Dir::Right), wait(8)}};
//
// A script's `from` is the side the other actor lies on: a Hurt from ActorKit::Left is a hit by a
// striker on the left. CombatKit sets both off with ActorKit::Actors::raise, so they start scripts with
// the trigger map as it is.
#pragma once

#include <cstdint>

#include "retropp/input_actions.h"

#include "ScriptKit/trigger.h"

#include "ActorKit/actor.h"

namespace CombatKit {

// The names of CombatKit's triggers, numbered above ActorKit's own and far above a game's own.
enum class On : std::uint32_t { Hit = 0x40000100, Hurt };

inline constexpr ScriptKit::Trigger Hit{On::Hit};     // this actor's strike met a body
inline constexpr ScriptKit::Trigger Hurt{On::Hurt};   // a strike met this actor's body

namespace detail {

// The side of an actor that lies the way `toward` points from it: Dir::Left is ActorKit::Left, Dir::Up
// ActorKit::Above, Dir::Down ActorKit::Below, Dir::Right ActorKit::Right, and Dir::None ActorKit::Any.
[[nodiscard]] constexpr ActorKit::Side sideToward(retropp::Dir toward) noexcept {
    switch (toward) {
        case retropp::Dir::Left: return ActorKit::Left;
        case retropp::Dir::Right: return ActorKit::Right;
        case retropp::Dir::Up: return ActorKit::Above;
        case retropp::Dir::Down: return ActorKit::Below;
        case retropp::Dir::None:
        default: return ActorKit::Any;
    }
}

// The way opposite `way`; Dir::None for Dir::None.
[[nodiscard]] constexpr retropp::Dir opposite(retropp::Dir way) noexcept {
    switch (way) {
        case retropp::Dir::Left: return retropp::Dir::Right;
        case retropp::Dir::Right: return retropp::Dir::Left;
        case retropp::Dir::Up: return retropp::Dir::Down;
        case retropp::Dir::Down: return retropp::Dir::Up;
        case retropp::Dir::None:
        default: return retropp::Dir::None;
    }
}

}  // namespace detail

}  // namespace CombatKit
