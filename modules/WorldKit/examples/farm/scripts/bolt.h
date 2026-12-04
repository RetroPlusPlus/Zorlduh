// The cat's script: when the hero comes within 24 pixels, the cat bolts for the yard's gap — across until
// its feet are within the gap's columns, then down, out through it, and hidden there, as its entry's
// AtEdge::Hide says. It steers its walker through its own Heading.
//
// Hidden, the cat holds in the script's last wait for as long as its Heading stays Down. farm.cpp brings it
// back with its Heading set to Dir::None, so the wait ends on its next tick and the script with it.
#pragma once

#include "../farm.h"

namespace farm {

inline const ScriptKit::Script bolt{
    .name = "bolt",
    .on = Near(24),
    .body = {
        loopWhile(ActorKit::X + kSmallFeet.x < kGapLeft, {set(Heading, retropp::Dir::Right), wait(1)}),
        loopWhile(ActorKit::X + kSmallFeet.x + kSmallFeet.width > kGapRight, {set(Heading, retropp::Dir::Left), wait(1)}),
        set(Heading, retropp::Dir::Down),
        waitWhile(Heading == retropp::Dir::Down),
    },
};

}  // namespace farm
