// What the game's scripts are written in: ActorKit's triggers, the game's values, and its one command,
// say, which shows a message. Each script is a file of its own in scripts/, and every one includes this.
//
//     inline ScriptKit::Script greet{.name = "greet", .on = Interact,
//                                    .body = {say("Hello."), waitWhile(MessageShowing)}};
//
// A script asks for say on the tick it runs; the game queues the message, opens it once the box is closed,
// and MessageShowing holds from the tick the message is queued until its box has closed.
#pragma once

#include <chrono>
#include <string_view>

#include "ScriptKit/bindings.h"
#include "ScriptKit/command.h"
#include "ScriptKit/entry.h"
#include "ScriptKit/expression.h"
#include "ScriptKit/script.h"
#include "ScriptKit/value.h"

#include "ActorKit/commands.h"
#include "ActorKit/triggers.h"
#include "ActorKit/values.h"

#include "game/signs.h"

namespace zorlduh {

struct GameState;

// A bare count and a time are plain C++ types, so name lookup finds wait once it is named here; the
// literals let a script say wait(500ms).
using ScriptKit::wait;
using namespace std::chrono_literals;

// The scripts start on ActorKit's own triggers. Interact is the actor facing this one pressing
// Action::Interact, which the game's ActorKit config names.
using ActorKit::Becomes;    // a value goes from false to true
using ActorKit::Enter;      // the camera comes into the actor's area
using ActorKit::Interact;   // the actor facing this one presses Interact
using ActorKit::Near;       // an actor that sets it off comes within a distance
using ActorKit::Touch;      // an actor that sets it off walks onto this one

// The game's values, each bound in gameBindings.
inline const ScriptKit::Value<bool> MessageShowing;  // a message is queued or its box is on screen; read only

// The game's command: show a message in the border of `material`, its box opening and closing in `style`.
// The text is viewed, so it outlives the script that asks for it, as a string literal does.
inline const ScriptKit::Command Say{"say"};
[[nodiscard]] inline ScriptKit::Entry say(std::string_view text, Material material = Material::Wood,
                                          MessageStyle style = MessageStyle::Grow) {
    return Say(text, material, style);
}

// A message a script asked for, waiting in the game's state to be shown.
struct Message {
    std::string_view text;
    Material material = Material::Wood;
    MessageStyle style = MessageStyle::Grow;
};

// How the scripts read and write the game's values in its state. The bindings live as long as the program,
// so a config that holds their address outlives every copy.
[[nodiscard]] const ScriptKit::Bindings<GameState>& gameBindings();

// What the game does for each of its commands: say puts its message at the back of the state's queue. The
// handlers live as long as the program.
[[nodiscard]] const ActorKit::Handlers<GameState>& gameHandlers();

}  // namespace zorlduh
