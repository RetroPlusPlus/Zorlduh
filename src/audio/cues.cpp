#include "audio/cues.h"

#include <type_traits>
#include <variant>

#include "retropp/asset_policy.h"
#include "retropp/audio_system.h"

namespace zorlduh {

namespace {

using retropp::AssetPolicy;
using retropp::AudioType;

}  // namespace

Cues registerCues() {
    retropp::AudioLibrary& library = retropp::AudioLibrary::instance();
    Cues cues;
    cues.sword = library.registerAudio("assets/audio/sfx/sword.wav", AudioType::Sfx, AssetPolicy::Embed);
    cues.hit = library.registerAudio("assets/audio/sfx/hit.wav", AudioType::Sfx, AssetPolicy::Embed);
    cues.enemyDied = library.registerAudio("assets/audio/sfx/enemy-died.wav", AudioType::Sfx, AssetPolicy::Embed);
    cues.hurt = library.registerAudio("assets/audio/sfx/hurt.wav", AudioType::Sfx, AssetPolicy::Embed);
    cues.died = library.registerAudio("assets/audio/sfx/died.wav", AudioType::Sfx, AssetPolicy::Embed);
    cues.pickup = library.registerAudio("assets/audio/sfx/pickup.wav", AudioType::Sfx, AssetPolicy::Embed);

    cues.menu.up = library.registerAudio("assets/audio/sfx/menu-up.wav", AudioType::Sfx, AssetPolicy::Embed);
    cues.menu.down = library.registerAudio("assets/audio/sfx/menu-down.wav", AudioType::Sfx, AssetPolicy::Embed);
    cues.menu.left = library.registerAudio("assets/audio/sfx/menu-left.wav", AudioType::Sfx, AssetPolicy::Embed);
    cues.menu.right = library.registerAudio("assets/audio/sfx/menu-right.wav", AudioType::Sfx, AssetPolicy::Embed);
    cues.menu.stopped = library.registerAudio("assets/audio/sfx/menu-stopped.wav", AudioType::Sfx, AssetPolicy::Embed);
    cues.menu.chosen = library.registerAudio("assets/audio/sfx/menu-chosen.wav", AudioType::Sfx, AssetPolicy::Embed);
    cues.menu.refused = library.registerAudio("assets/audio/sfx/menu-refused.wav", AudioType::Sfx, AssetPolicy::Embed);
    cues.menu.opened = library.registerAudio("assets/audio/sfx/menu-opened.wav", AudioType::Sfx, AssetPolicy::Embed);
    cues.menu.cancelled =
        library.registerAudio("assets/audio/sfx/menu-cancelled.wav", AudioType::Sfx, AssetPolicy::Embed);
    cues.menu.closed = library.registerAudio("assets/audio/sfx/menu-closed.wav", AudioType::Sfx, AssetPolicy::Embed);

    cues.continueItem.landed =
        library.registerAudio("assets/audio/sfx/menu-dull.wav", AudioType::Sfx, AssetPolicy::Embed);
    cues.startItem.chosen = library.registerAudio("assets/audio/sfx/start.wav", AudioType::Sfx, AssetPolicy::Embed);
    cues.titleItem.chosen = library.registerAudio("assets/audio/sfx/to-title.wav", AudioType::Sfx, AssetPolicy::Embed);

    cues.message.opened =
        library.registerAudio("assets/audio/sfx/message-opened.wav", AudioType::Sfx, AssetPolicy::Embed);
    cues.message.typed = library.registerAudio("assets/audio/sfx/message-typed.wav", AudioType::Sfx, AssetPolicy::Embed);
    cues.message.shown = library.registerAudio("assets/audio/sfx/message-shown.wav", AudioType::Sfx, AssetPolicy::Embed);
    cues.message.turned =
        library.registerAudio("assets/audio/sfx/message-turned.wav", AudioType::Sfx, AssetPolicy::Embed);
    cues.message.closing =
        library.registerAudio("assets/audio/sfx/message-closing.wav", AudioType::Sfx, AssetPolicy::Embed);
    return cues;
}

std::optional<retropp::AudioId> cueOf(const GameEvent& event, const Cues& cues) {
    return std::visit(
        [&](const auto& happened) -> std::optional<retropp::AudioId> {
            using Event = std::decay_t<decltype(happened)>;
            if constexpr (std::is_same_v<Event, SwordSwung>) {
                return cues.sword;
            } else if constexpr (std::is_same_v<Event, EnemyHit>) {
                return cues.hit;
            } else if constexpr (std::is_same_v<Event, EnemyDied>) {
                return cues.enemyDied;
            } else if constexpr (std::is_same_v<Event, PlayerHurt>) {
                return cues.hurt;
            } else if constexpr (std::is_same_v<Event, PlayerDied>) {
                return cues.died;
            } else if constexpr (std::is_same_v<Event, PickupTaken>) {
                return cues.pickup;
            } else if constexpr (std::is_same_v<Event, MenuCue> || std::is_same_v<Event, MessageCue>) {
                return happened.sound;
            } else {
                static_assert(std::is_same_v<Event, AreaChanged>);
                return std::nullopt;
            }
        },
        event);
}

std::vector<retropp::AudioId> cuesOf(std::span<const GameEvent> events, const Cues& cues) {
    std::vector<retropp::AudioId> sounds;
    for (const GameEvent& event : events) {
        if (const std::optional<retropp::AudioId> sound = cueOf(event, cues)) {
            sounds.push_back(*sound);
        }
    }
    return sounds;
}

void playCues(std::span<const GameEvent> events, const Cues& cues, retropp::AudioSystem& audio) {
    for (const retropp::AudioId sound : cuesOf(events, cues)) {
        audio.play(sound);
    }
}

}  // namespace zorlduh
