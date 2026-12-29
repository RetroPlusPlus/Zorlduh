// What the tick says happened. Presentation and audio read these; the tick clears them first (sim.h).
//
//     for (const zorlduh::GameEvent& event : state.events) {
//         if (std::holds_alternative<zorlduh::PlayerHurt>(event)) { /* the hero was touched */ }
//     }
//
// A menu's sound and the message box's arrive here as MenuCue and MessageCue, beside the fight's events,
// so the game plays every sound from this one list (audio/cues.h).
#pragma once

#include <variant>

#include "retropp/audio_library.h"

#include "ActorKit/actor.h"

#include "game/areas.h"

namespace zorlduh {

struct AreaChanged {
    Layout layout;  // the layout the player is now in
    int area;       // the area in it: an Area in the overworld, a Room in DungeonOne, a Woods in
                    // SeamlessForest
};
struct SwordSwung {};  // the hero began a swing
struct EnemyHit {
    ActorKit::Id enemy = ActorKit::kNoId;  // the enemy the sword met
};
struct EnemyDied {};    // an enemy's last health was taken; it leaves the world
struct PlayerHurt {};   // an enemy's touch met the hero
struct PlayerDied {};   // the hero's last heart was taken
struct PickupTaken {};  // the hero walked onto a heart an enemy left, and took it
struct MenuCue {
    retropp::AudioId sound;  // the sound a menu reported for what the tick did
};
struct MessageCue {
    retropp::AudioId sound;  // the sound the message box reported for what the tick did
};
using GameEvent = std::variant<AreaChanged, SwordSwung, EnemyHit, EnemyDied, PlayerHurt, PlayerDied, PickupTaken,
                               MenuCue, MessageCue>;

}  // namespace zorlduh
