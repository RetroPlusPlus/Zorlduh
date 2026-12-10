// The script of a chest, opened once from the row below it: `opened` becomes true, which shows the open lid
// and keeps the script from starting again, then the chest's message is shown, then `gives` is done. One
// function makes the script of each chest, handed the value it sets, its message, and what it gives.
#pragma once

#include <string_view>
#include <utility>

#include "game/scripting.h"

namespace zorlduh {

[[nodiscard]] inline ScriptKit::Script chest(ScriptKit::Value<bool> opened, std::string_view text,
                                             ScriptKit::Entry gives) {
    return {
        .name = "chest",
        .on = Interact,
        .from = ActorKit::Below,
        .when = !opened,
        .body = {set(opened, true), say(text), waitWhile(MessageShowing), std::move(gives)},
    };
}

}  // namespace zorlduh
