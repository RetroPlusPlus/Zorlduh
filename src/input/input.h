// The game's controls at the engine's input: what each action is bound to, and the plain Input the
// simulation reads each tick, built from the engine's input state. In play Attack swings the sword; in a
// menu the directions move the cursor, Interact confirms, and Attack cancels.
//
//     platform.actions(zorlduh::actionMap());
//     loop.simTick([&](const retropp::InputState& in) { zorlduh::tick(state, zorlduh::readInput(in), config); });
#pragma once

#include "retropp/input.h"
#include "retropp/input_actions.h"

#include "game/controls.h"

namespace zorlduh {

// Arrows, WASD, and the d-pad move; Interact is X or the pad's A, Attack is Z or the pad's B, and Start is
// Return or the pad's Start.
[[nodiscard]] retropp::ActionMap actionMap();

// This tick's Input, read from the engine's: the directions, Interact, Start, and Attack, and the same
// buttons as a menu reads them.
[[nodiscard]] Input readInput(const retropp::InputState& input);

}  // namespace zorlduh
