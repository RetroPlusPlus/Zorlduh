// The boxer's tosses, one script for each way it can face: gym.cpp raises Toss on the boxer with the side
// it faces, and the script whose `from` is that side spawns the ball rolling that way, at an offset from
// the boxer's top-left that puts the ball against its frame.
#pragma once

#include <string_view>

#include "retropp/geometry.h"

#include "../gym.h"

namespace gym {

// The toss named `name`, toward `side`: spawns `ball` at `offset` from the boxer.
inline ScriptKit::Script toss(std::string_view name, ActorKit::Side side, const ActorKit::Actor& ball,
                              retropp::Vec2i offset) {
    return {.name = name, .on = Toss, .from = side, .body = {ActorKit::spawn(ball, offset)}};
}

}  // namespace gym
