// The guard turns toward the hero: for one tick his walker heads toward the hero's side of him — up or
// down when the hero stands a cell or more above or below him, as a hero against his top or bottom does,
// else left or right. The hero stands against him, so his walker turns to face that way and stays where it
// is. Started by call alone.
#pragma once

#include "game/scripting.h"

namespace zorlduh {

inline const ScriptKit::Script facePlayer{
    .name = "facePlayer",
    .body = {
        when(ActorKit::PlayerY <= ActorKit::Y - 8, {set(Heading, retropp::Dir::Up)})
            .orWhen(ActorKit::PlayerY >= ActorKit::Y + 8, {set(Heading, retropp::Dir::Down)})
            .orWhen(ActorKit::PlayerX < ActorKit::X, {set(Heading, retropp::Dir::Left)})
            .otherwise({set(Heading, retropp::Dir::Right)}),
        wait(1),
        set(Heading, retropp::Dir::None),
    },
};

}  // namespace zorlduh
