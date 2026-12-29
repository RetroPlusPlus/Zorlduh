// The game's sounds: every id it plays, which sound each of the tick's events names, and the one call that
// plays a tick's sounds.
//
//     retropp::AudioSystem audio{retropp::AudioKind::Pcm};   // after the platform, which starts SDL's audio
//     const zorlduh::Cues cues = zorlduh::registerCues();
//     zorlduh::tick(state, input, config);
//     zorlduh::playCues(state.events, cues, audio);           // after each tick
//
// The fight's events and the game over each name a sound of their own; a menu's sound and the message
// box's arrive as MenuCue and MessageCue, carrying the id the menu or the message box reported. Entering
// an area is silent: the area's name typing out in the HUD strip marks it.
#pragma once

#include <optional>
#include <span>
#include <vector>

#include "retropp/audio_library.h"

#include "MenuKit/menu_config.h"
#include "WindowKit/dialog.h"

#include "game/events.h"

namespace retropp {
class AudioSystem;
}

namespace zorlduh {

// Every sound the game plays. A default Cues leaves each empty, and a game built over it is silent.
struct Cues {
    std::optional<retropp::AudioId> sword;      // SwordSwung
    std::optional<retropp::AudioId> hit;        // EnemyHit
    std::optional<retropp::AudioId> enemyDied;  // EnemyDied
    std::optional<retropp::AudioId> hurt;       // PlayerHurt
    std::optional<retropp::AudioId> died;       // PlayerDied
    std::optional<retropp::AudioId> pickup;     // PickupTaken
    MenuKit::MenuSounds menu;                   // the title and pause menus, and every menu they open
    MenuKit::ItemSounds continueItem;           // CONTINUE's `landed`
    MenuKit::ItemSounds startItem;              // START's `chosen`
    MenuKit::ItemSounds titleItem;              // TITLE's `chosen`
    WindowKit::DialogSounds message;            // the message box
};

// Registers the 24 sounds under assets/audio/sfx/, each baked into the binary, and returns their ids.
[[nodiscard]] Cues registerCues();

// The sound `event` names in `cues`: the fight's events and PlayerDied their own, MenuCue and MessageCue
// the id they carry, and AreaChanged std::nullopt.
[[nodiscard]] std::optional<retropp::AudioId> cueOf(const GameEvent& event, const Cues& cues);

// The sounds `events` name, in the events' order: one for each event that names a sound.
[[nodiscard]] std::vector<retropp::AudioId> cuesOf(std::span<const GameEvent> events, const Cues& cues);

// Plays each sound `events` name on `audio`, in the events' order. Called once after each tick, with the
// tick's events.
void playCues(std::span<const GameEvent> events, const Cues& cues, retropp::AudioSystem& audio);

}  // namespace zorlduh
