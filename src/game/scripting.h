// What the game's scripts are written in: ActorKit's and CombatKit's triggers, the game's values, the
// actors' own values, and the game's three commands: say, which shows a message; died, which reports an
// enemy's death; and taken, which reports a pickup taken. Each script is a file of its own in scripts/, and
// every one includes this.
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

#include "retropp/input_actions.h"

#include "ActorKit/commands.h"
#include "ActorKit/triggers.h"
#include "ActorKit/values.h"
#include "CombatKit/triggers.h"

#include "game/signs.h"

namespace zorlduh {

struct GameState;

// A bare count and a time are plain C++ types, and a loop's body a braced list, so name lookup finds
// wait and loop once they are named here; the literals let a script say wait(500ms).
using ScriptKit::loop;
using ScriptKit::wait;
using namespace std::chrono_literals;

// The scripts start on ActorKit's own triggers. Interact is the actor facing this one pressing
// Action::Interact, which the game's ActorKit config names.
using ActorKit::Becomes;    // a value goes from false to true
using ActorKit::Enter;      // the camera comes into the actor's area
using ActorKit::Interact;   // the actor facing this one presses Interact
using ActorKit::Near;       // an actor that sets it off comes within a distance
using ActorKit::Touch;      // an actor that sets it off walks onto this one

// And on CombatKit's: Hurt is a strike meeting this actor's body, Hit this actor's strike meeting a body.
using CombatKit::Hit;
using CombatKit::Hurt;

// The game's values, each bound in gameBindings to the GameState member of its name.
inline const ScriptKit::Value<bool> MessageShowing;  // a message is queued or its box is on screen; read only
inline const ScriptKit::Value<bool> HasPass;         // the hero carries the pass from the pass chest
inline const ScriptKit::Value<int> Coins;            // the coins the hero carries
inline const ScriptKit::Value<bool> GuardAside;      // the guard has stepped aside, and the gate stands open
inline const ScriptKit::Value<bool> AlarmRaised;     // the pressure plate's alarm is up
inline const ScriptKit::Value<bool> PassChestOpen;   // the pass chest has been opened
inline const ScriptKit::Value<bool> CoinChestOpen;   // the coin chest has been opened
inline const ScriptKit::Value<int> Hearts;           // the hero's hearts, in halves: 6 is three whole hearts

// The actors' own values: each actor that lists one in its ownValues holds an instance of its own.
inline const ScriptKit::Value<retropp::Dir> Heading;  // the guard's: where his walker heads, None to stand
inline const ScriptKit::Value<int> Pesters;           // the guard's: how many times the hero has talked to
                                                      // him without the pass
inline const ScriptKit::Value<bool> Pressed;          // the plate's: something stands on it
inline const ScriptKit::Value<int> Health;            // an enemy's: the hits it takes before it dies
inline const ScriptKit::Value<int> Payload;           // the hero's and each enemy's: the payload of the last
                                                      // strike that hurt it, written by CombatKit

// One tick's heading for an actor walked by its Heading, toward pixel column `target`: right while its
// position is left of it, left while it is right of it, and None once it is there. A loop repeats it.
[[nodiscard]] inline ScriptKit::Entry toward(ScriptKit::Expr<int> target) {
    return when(ActorKit::X < target, {set(Heading, retropp::Dir::Right)})
        .orWhen(ActorKit::X > target, {set(Heading, retropp::Dir::Left)})
        .otherwise({set(Heading, retropp::Dir::None)});
}

// The game's command: show a message in the border of `material`, its box opening and closing in `style`.
// The text is viewed, so it outlives the script that asks for it, as a string literal does.
inline const ScriptKit::Command Say{"say"};
[[nodiscard]] inline ScriptKit::Entry say(std::string_view text, Material material = Material::Wood,
                                          MessageStyle style = MessageStyle::Grow) {
    return Say(text, material, style);
}

// The game's command for a death: the asking actor has died, which the game reports as an EnemyDied event.
inline const ScriptKit::Command Died{"died"};
[[nodiscard]] inline ScriptKit::Entry died() { return Died(); }

// The game's command for a pickup: the asking actor has been taken, which the game reports as a PickupTaken
// event.
inline const ScriptKit::Command Taken{"taken"};
[[nodiscard]] inline ScriptKit::Entry taken() { return Taken(); }

// A message a script asked for, waiting in the game's state to be shown.
struct Message {
    std::string_view text;
    Material material = Material::Wood;
    MessageStyle style = MessageStyle::Grow;
};

// How the scripts read and write the game's values in its state. The bindings live as long as the program,
// so a config that holds their address outlives every copy.
[[nodiscard]] const ScriptKit::Bindings<GameState>& gameBindings();

// What the game does for each of its commands: say puts its message at the back of the state's queue, died
// adds an EnemyDied event to the tick's events, and taken a PickupTaken event. The handlers live as long as
// the program.
[[nodiscard]] const ActorKit::Handlers<GameState>& gameHandlers();

}  // namespace zorlduh
