#include "game/actors.h"

#include <cstddef>
#include <string>
#include <utility>

#include "ActorKit/look.h"
#include "ActorKit/mover.h"
#include "ActorKit/values.h"
#include "TopDownMovement/input_walker.h"

#include "game/areas.h"
#include "game/combat.h"
#include "game/controls.h"
#include "game/player.h"
#include "game/scripting.h"
#include "game/scripts/block_on_alarm.h"
#include "game/scripts/block_the_gate.h"
#include "game/scripts/chest.h"
#include "game/scripts/enemy_hurt.h"
#include "game/scripts/face_player.h"
#include "game/scripts/guard_alarm.h"
#include "game/scripts/guard_talk.h"
#include "game/scripts/hero_hurt.h"
#include "game/scripts/patrol.h"
#include "game/scripts/pick_up_heart.h"
#include "game/scripts/press_while.h"
#include "game/scripts/raise_alarm.h"
#include "game/scripts/read.h"
#include "game/scripts/wander.h"
#include "game/slow_walker.h"

namespace zorlduh {

ActorKit::Actor Hero(const TopDownMovement::WalkerConfig& walk) {
    return {.slot = std::string{kActorSlot},
            .solid = true,
            .ownValues = {{Payload, 0}},
            .scripts = {&heroHurt},
            .mover = ActorKit::movedBy<TopDownMovement::InputWalker>(walk, &Input::move),
            .actions = {{Action::Interact, &Input::interact}},
            .setsOff = {ActorKit::On::Touch, ActorKit::On::Near},
            .parts = {HeroFighter()}};
}

ActorKit::Actor Readable(const Sign& sign) {
    return {.slot = std::string{kActorSlot},
            .box = {.x = 0, .y = 0, .width = kCellSize, .height = kCellSize},
            .scripts = {read(sign.text, sign.material, sign.style)}};
}

TopDownMovement::WalkerConfig GuardConfig(const Assets& assets) {
    TopDownMovement::WalkerConfig config = PlayerConfig(assets);
    config.walk = assets.guardWalk;
    return config;
}

ActorKit::Actor Guard(const Assets& assets) {
    return {.slot = std::string{kActorSlot},
            .solid = true,
            .ownValues = {{Heading, retropp::Dir::None}, {Pesters, 0}},
            .scripts = {&patrol, &blockTheGate, &guardTalk, &guardAlarm, &blockOnAlarm, &facePlayer},
            .mover = ActorKit::movedBy<TopDownMovement::Walker>(GuardConfig(assets), Heading)};
}

ActorKit::Actor Chest(const Assets& assets, ScriptKit::Value<bool> opened, std::string_view text,
                      ScriptKit::Entry gives) {
    const auto look = [&](ChestLook slot) {
        return ActorKit::lookOf(assets.chest, static_cast<std::size_t>(slot), assets.palettes.chest);
    };
    return {.slot = std::string{kActorSlot},
            .box = {.x = 0, .y = 0, .width = 16, .height = 16},
            .solid = true,
            .look = {{opened, look(ChestLook::Open)}, {look(ChestLook::Shut)}},
            .scripts = {chest(opened, text, std::move(gives))}};
}

ActorKit::Actor Plate(const Assets& assets) {
    const auto look = [&](PlateLook slot) {
        return ActorKit::lookOf(assets.plate, static_cast<std::size_t>(slot), assets.palettes.plate);
    };
    return {.slot = std::string{kUnderfootSlot},
            .box = {.x = 0, .y = 0, .width = 16, .height = 16},
            .ownValues = {{Pressed, false}},
            .look = {{Pressed, look(PlateLook::Pressed)}, {look(PlateLook::Up)}},
            .scripts = {pressWhile(Pressed, ActorKit::Touched), &raiseAlarm}};
}

ActorKit::Actor Gate(const Assets& assets) {
    const auto look = [&](GateLook slot) {
        return ActorKit::lookOf(assets.gate, static_cast<std::size_t>(slot), assets.palettes.gate);
    };
    return {.slot = std::string{kActorSlot},
            .box = {.x = 0, .y = 0, .width = 32, .height = 8},
            .solid = !GuardAside,
            .look = {{GuardAside, look(GateLook::Open)}, {look(GateLook::Shut)}}};
}

TopDownMovement::WalkerConfig EnemyConfig(const Assets& assets) {
    TopDownMovement::WalkerConfig config = PlayerConfig(assets);
    config.walk = assets.enemyWalk;
    return config;
}

ActorKit::Actor Enemy(const Assets& assets) {
    return {.slot = std::string{kActorSlot},
            .solid = false,
            .solidToPlayer = false,
            .ownValues = {{Heading, retropp::Dir::None}, {Health, kEnemyHealth}, {Payload, 0}},
            .scripts = {&wander, enemyHurt(HeartPickup(assets))},
            .mover = ActorKit::movedBy<SlowWalker>(EnemyConfig(assets), Heading),
            .parts = {EnemyFighter()}};
}

ActorKit::Actor HeartPickup(const Assets& assets) {
    return {.slot = std::string{kActorSlot},
            .box = {.x = 0, .y = 0, .width = 8, .height = 8},
            .look = {{ActorKit::lookOf(assets.hearts, static_cast<std::size_t>(Heart::Full), assets.palettes.hearts)}},
            .scripts = {&pickUpHeart}};
}

}  // namespace zorlduh
