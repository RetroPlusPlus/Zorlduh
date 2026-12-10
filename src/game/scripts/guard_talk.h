// Talking to the guard. He turns to the hero, his beat and his blocking held while he talks. With the pass
// he lets the hero through: he says so, walks along his row away from the hero's side to a place clear of
// the gate, and stays there, the gate open, his beat and his blocking stopped for good. Without it he tells
// the hero to move along, louder from the third time on.
#pragma once

#include "game/gate.h"
#include "game/scripting.h"
#include "game/scripts/block_on_alarm.h"
#include "game/scripts/block_the_gate.h"
#include "game/scripts/face_player.h"
#include "game/scripts/patrol.h"

namespace zorlduh {

inline const ScriptKit::Script guardTalk{
    .name = "guardTalk",
    .on = Interact,
    .interrupts = {&patrol, &blockTheGate, &blockOnAlarm},
    .body = {
        call(facePlayer),
        when(HasPass,
             {
                 say(kPassText),
                 waitWhile(MessageShowing),
                 when(ActorKit::PlayerX < ActorKit::X,
                      {loopWhile(ActorKit::X < kAsideRight, {set(Heading, retropp::Dir::Right), wait(1)})})
                     .otherwise({loopWhile(ActorKit::X > kAsideLeft, {set(Heading, retropp::Dir::Left), wait(1)})}),
                 set(Heading, retropp::Dir::None),
                 set(GuardAside, true),
                 stop(patrol),
                 stop(blockTheGate),
             })
            .otherwise({
                set(Pesters, Pesters + 1),
                when(Pesters >= 3, {say(kLouderText), waitWhile(MessageShowing)})
                    .otherwise({say(kMoveAlongText), waitWhile(MessageShowing)}),
            }),
    },
};

}  // namespace zorlduh
