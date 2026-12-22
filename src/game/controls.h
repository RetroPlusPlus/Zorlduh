// The game's controls as the simulation reads them: its input actions, and the plain Input value the tick
// and the actors read each tick. input/input.h binds the actions to keys and buttons and builds the value.
#pragma once

#include <cstdint>

#include "MenuKit/input.h"
#include "TopDownMovement/directions.h"

namespace zorlduh {

// The game's input actions. Interact reads what the player faces and confirms in a menu; Attack swings the
// sword in play and cancels in a menu.
enum class Action : std::uint8_t { Up, Down, Left, Right, Attack, Interact, Start };

// What the player asked for this tick.
struct Input {
    TopDownMovement::DirectionalInput move{};  // the directions held and pressed
    bool interact = false;                     // Interact was pressed this tick
    bool start = false;                        // Start was pressed this tick
    bool attack = false;                       // Attack was pressed this tick
    MenuKit::MenuInput menu{};                 // the directions, and Interact and Attack as confirm and cancel
};

}  // namespace zorlduh
