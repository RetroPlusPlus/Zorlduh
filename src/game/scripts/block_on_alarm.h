// The guard answers the alarm: from the tick it goes up he blocks the hero, however far away the hero is,
// level with the hero along his beat, until it is down again. Then his beat starts over from its first
// step, walking right.
#pragma once

#include "game/gate.h"
#include "game/scripting.h"
#include "game/scripts/block_the_gate.h"
#include "game/scripts/patrol.h"

namespace zorlduh {

inline const ScriptKit::Script blockOnAlarm{
    .name = "blockOnAlarm",
    .on = Becomes(AlarmRaised),
    .when = !GuardAside,
    .interrupts = {&patrol, &blockTheGate},
    .body = {
        loopWhile(AlarmRaised, {toward(clamp(ActorKit::PlayerX, kBeatLeft, kBeatRight)), wait(1)}),
        set(Heading, retropp::Dir::None),
        restart(patrol),
    },
};

}  // namespace zorlduh
