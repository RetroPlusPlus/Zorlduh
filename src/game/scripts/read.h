// The script of every readable thing: started by Interact from any side, it shows the thing's message and
// runs until the message's box has closed. One function makes the script of each readable thing.
#pragma once

#include <string_view>

#include "game/scripting.h"

namespace zorlduh {

[[nodiscard]] inline ScriptKit::Script read(std::string_view text, Material material, MessageStyle style) {
    return {
        .name = "read",
        .on = Interact,
        .body = {say(text, material, style), waitWhile(MessageShowing)},
    };
}

}  // namespace zorlduh
