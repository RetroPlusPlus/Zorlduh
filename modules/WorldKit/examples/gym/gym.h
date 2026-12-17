// What the gym's scripts are written in: its teams, its sizes, the triggers its scripts start on, its
// values, and its command. Each script is a file of its own in scripts/, and every one of them includes this.
#pragma once

#include <chrono>
#include <cstdint>
#include <string_view>

#include "retropp/geometry.h"
#include "retropp/input_actions.h"

#include "ScriptKit/command.h"
#include "ScriptKit/entry.h"
#include "ScriptKit/expression.h"
#include "ScriptKit/script.h"
#include "ScriptKit/trigger.h"
#include "ScriptKit/value.h"

#include "ActorKit/actor.h"
#include "ActorKit/commands.h"
#include "ActorKit/triggers.h"
#include "ActorKit/values.h"

#include "CombatKit/faced.h"
#include "CombatKit/triggers.h"

namespace gym {

// A bare count, a time, and a braced body are plain C++ types, so name lookup finds wait and loop once
// they are named here; the literals are what let a script say wait(300ms).
using ScriptKit::loop;
using ScriptKit::wait;
using namespace std::chrono_literals;

// The gym's scripts start on ActorKit's Enter, on CombatKit's Hit and Hurt, and on the gym's own Toss.
using ActorKit::Enter;   // the camera comes into the actor's area: for the gym, the actor's first tick
using CombatKit::Hit;    // this actor's strike met a body
using CombatKit::Hurt;   // a strike met this actor's body

// The gym's own trigger: gym.cpp raises Toss on the boxer when Toss is pressed, with the side the boxer
// faces, and the boxer's toss scripts (toss.h) throw a ball that way.
enum class Cue : std::uint8_t { Toss };
inline constexpr ScriptKit::Trigger Toss{Cue::Toss};

// The gym's one layout and its one area.
enum Layout : std::uint8_t { Gym };
enum Area : std::uint8_t { Ring };

// The teams. The boxer's punches and the ball hit the partner and the bag; the partner's jab and the
// sandbag hit the boxer.
enum class Team : std::uint8_t { Boxer, Partner, Bag };

// Every fighter's frame: the 16 × 16 pixels of its sprite. Bodies are the whole frame.
inline constexpr retropp::IntRect kFrame{.x = 0, .y = 0, .width = 16, .height = 16};

// A fighter's feet: the box its walker collides with, from the top-left of its frame.
inline constexpr retropp::IntRect kFeet{.x = 3, .y = 10, .width = 10, .height = 6};

// Where a punch lands: an 8 × 8 box against the frame, ahead of the fighter whichever way it faces. The
// glove is drawn on it while the punch is out.
inline const CombatKit::Faced kPunch = CombatKit::Faced::turned({.x = 4, .y = 16, .width = 8, .height = 8}, kFrame);

// How near the partner comes before it jabs: within kLevel pixels of the boxer's row and kReach pixels of
// its column.
inline constexpr int kLevel = 4;
inline constexpr int kReach = 16;

// The gym's value: the points the boxer has scored, kept in its state and bound there. Each struck target's
// score script adds what hit it.
inline const ScriptKit::Value<int> Points;

// Values an actor owns: each actor that lists one in its ownValues holds its own instance.
inline const ScriptKit::Value<retropp::Dir> Heading;   // the partner's, the sandbag's, and each ball's: where its walker heads
inline const ScriptKit::Value<int> Payload;            // the partner's and the bag's: what the last strike that hurt it carried
inline const ScriptKit::Value<bool> Swinging;          // the bag's: it swings on its chain
inline const ScriptKit::Value<retropp::Dir> Flinch;    // the partner's: the way it leans after a hit, Dir::None standing
inline const ScriptKit::Value<int> WasX;               // each ball's: where it was a tick ago
inline const ScriptKit::Value<int> WasY;

// The gym's command: start the asking actor's move named `move`, as its input would. gym.cpp's handler
// hands it to the scene's CombatKit::Fighters::begin, which starts it on the next tick when the actor is
// free to.
inline const ScriptKit::Command Punch{"punch"};
inline ScriptKit::Entry punch(std::string_view move) { return Punch(move); }

}  // namespace gym
