// The pressure plate's alarm: touched while the alarm is down, the plate raises it for kAlarmTime.
#pragma once

#include "game/gate.h"
#include "game/scripting.h"

namespace zorlduh {

inline const ScriptKit::Script raiseAlarm{
    .name = "raiseAlarm",
    .on = Touch,
    .when = !AlarmRaised,
    .body = {set(AlarmRaised, true), wait(kAlarmTime), set(AlarmRaised, false)},
};

}  // namespace zorlduh
