// The guard while the alarm is up: talked to, he turns to the hero and says so. It runs before guardTalk,
// which the same press starts, so its message is shown first.
#pragma once

#include "game/gate.h"
#include "game/scripting.h"
#include "game/scripts/face_player.h"

namespace zorlduh {

inline const ScriptKit::Script guardAlarm{
    .name = "guardAlarm",
    .on = Interact,
    .when = AlarmRaised,
    .priority = 1,
    .body = {call(facePlayer), say(kAlarmText), waitWhile(MessageShowing)},
};

}  // namespace zorlduh
