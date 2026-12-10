#include "game/actors.h"

#include <string>

#include "ActorKit/mover.h"
#include "TopDownMovement/input_walker.h"

#include "game/areas.h"
#include "game/controls.h"
#include "game/scripts/read.h"

namespace zorlduh {

ActorKit::Actor Hero(const TopDownMovement::WalkerConfig& walk) {
    return {.slot = std::string{kActorSlot},
            .solid = true,
            .mover = ActorKit::movedBy<TopDownMovement::InputWalker>(walk, &Input::move),
            .actions = {{Action::Interact, &Input::interact}},
            .setsOff = {ActorKit::On::Touch, ActorKit::On::Near}};
}

ActorKit::Actor Readable(const Sign& sign) {
    return {.slot = std::string{kActorSlot},
            .box = {.x = 0, .y = 0, .width = kCellSize, .height = kCellSize},
            .scripts = {read(sign.text, sign.material, sign.style)}};
}

}  // namespace zorlduh
