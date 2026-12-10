// The guard blocks the hero's way to the gate: once the hero's box comes within kNearGuard pixels of his,
// he walks along his beat to stand level with the hero, held between its ends, for as long as the
// hero stays within kBlockReach of him on both axes and in the field. His beat is held meanwhile and
// carries on from where it was once the hero is kBlockReach pixels or more away on either axis, or gone.
#pragma once

#include "game/gate.h"
#include "game/scripting.h"
#include "game/scripts/patrol.h"

namespace zorlduh {

inline const ScriptKit::Script blockTheGate{
    .name = "blockTheGate",
    .on = Near(kNearGuard),
    .when = !GuardAside,
    .interrupts = {&patrol},
    .body = {
        loopWhile(ActorKit::PlayerHere &&
                      max(ActorKit::PlayerX - ActorKit::X, ActorKit::X - ActorKit::PlayerX) < kBlockReach &&
                      max(ActorKit::PlayerY - ActorKit::Y, ActorKit::Y - ActorKit::PlayerY) < kBlockReach,
                  {toward(clamp(ActorKit::PlayerX, kBeatLeft, kBeatRight)), wait(1)}),
        set(Heading, retropp::Dir::None),
    },
};

}  // namespace zorlduh
