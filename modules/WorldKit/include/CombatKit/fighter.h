// Fighter — what an actor fights with: its bodies, its hazards, its moves, what starts them, and the
// value a hit writes its payload to. An actor carries one as a part.
//
//     const CombatKit::Fighter hero{
//         .bodies  = {{.box = retropp::IntRect{0, 0, 16, 16}, .team = Team::Hero, .invincible = 48}},
//         .moves   = {slash},
//         .starts  = {{&Input::attack, "slash"}},
//         .payload = Payload,
//     };
//     const ActorKit::Actor knight{.ownValues = {{Payload, 0}}, .parts = {hero}};
//
// A fighter with a body is a thing that can be struck; with a strike of its own, a hazard; with moves, a
// fighter. Every field is optional.
#pragma once

#include <functional>
#include <optional>
#include <stdexcept>
#include <string>
#include <typeinfo>
#include <utility>
#include <vector>

#include "ScriptKit/expression.h"
#include "ScriptKit/value.h"

#include "CombatKit/faced.h"
#include "CombatKit/move.h"

namespace CombatKit {

// A box that strikes hit: a hurtbox. It is struck by strikes whose `hits` list its team.
struct Body {
    // Where it is, for each way its owner faces, relative to the owner's top-left.
    Faced box{};

    // The team it belongs to.
    Team team{};

    // After a hit, it is out of play for this many ticks: the time a hero flickers.
    Ticks invincible = 0;

    // It is in play while this holds: an expression over its owner's values, like ActorKit's `solid`.
    ScriptKit::Expr<bool> on = true;
};

// A move started by a member of the game's input: {&Input::attack, "slash"} starts the move named
// "slash" on a tick `attack` is true.
class Start {
public:
    template <class Input>
    Start(bool Input::* drive, std::string move)
        : move_(std::move(move)),
          type_(&typeid(Input)),
          read_([drive](const void* input) { return static_cast<const Input*>(input)->*drive; }) {}

    // The name of the move it starts.
    [[nodiscard]] const std::string& move() const noexcept { return move_; }

    // Whether its member of `input`, whose type is `type`, is true. Throws std::logic_error when `type` is
    // another type than the one the start was written for.
    [[nodiscard]] bool pressed(const void* input, const std::type_info& type) const {
        if (type != *type_) {
            throw std::logic_error("CombatKit: a start is driven by a member of an input type other than the one "
                                   "handed to tick");
        }
        return read_(input);
    }

private:
    std::string move_;
    const std::type_info* type_;
    std::function<bool(const void*)> read_;
};

// What an actor fights with. An aggregate, written with designated initializers in the order below.
struct Fighter {
    // The boxes its enemies' strikes hit.
    std::vector<Body> bodies;

    // Its hazards: strikes out on every tick their `on` holds, outside any move. Spikes, a burning floor,
    // an enemy that hurts to touch.
    std::vector<Strike> strikes;

    // Its moves, each with the strikes it puts out in its active ticks.
    std::vector<Move> moves;

    // The moves its input starts, checked in order: the first whose member is true and whose move may
    // start, starts.
    std::vector<Start> starts;

    // The actor's own value that a hit on it writes the strike's payload to, listed in the actor's
    // `ownValues`. Its Hurt script reads it.
    std::optional<ScriptKit::Value<int>> payload;
};

}  // namespace CombatKit
