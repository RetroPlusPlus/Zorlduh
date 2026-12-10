// The guard's beat: from the camera's coming into the field, he walks right to his beat's right end, stands
// half a second, walks left to its left end, stands half a second, and goes round again for as long as he
// guards the gate. Talking to him and his blocking hold it still, and it carries on from where it was held.
#pragma once

#include "game/gate.h"
#include "game/scripting.h"

namespace zorlduh {

inline const ScriptKit::Script patrol{
    .name = "patrol",
    .on = Enter,
    .when = !GuardAside,
    .body = {loop({
        loopWhile(ActorKit::X < kBeatRight, {set(Heading, retropp::Dir::Right), wait(1)}),
        set(Heading, retropp::Dir::None),
        wait(500ms),
        loopWhile(ActorKit::X > kBeatLeft, {set(Heading, retropp::Dir::Left), wait(1)}),
        set(Heading, retropp::Dir::None),
        wait(500ms),
    })},
};

}  // namespace zorlduh
