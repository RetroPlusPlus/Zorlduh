// madeUpCues(): a zorlduh::Cues whose every sound registerCues fills holds an id of its own, 1 to 24 in
// the order the struct declares them, made up so a test runs headless, on the ids alone.
//
//     const zorlduh::Config config = zorlduh::gameConfig(assets, kView, kAreaDepths, kDialogBox, kMenuBoxes,
//                                                        madeUpCues());
#pragma once

#include <cstdint>

#include "retropp/audio_library.h"

#include "audio/cues.h"

inline retropp::AudioId madeUpId(std::uint32_t n) {
    return static_cast<retropp::AudioId>(n);
}

inline zorlduh::Cues madeUpCues() {
    zorlduh::Cues cues;
    cues.sword = madeUpId(1);
    cues.hit = madeUpId(2);
    cues.enemyDied = madeUpId(3);
    cues.hurt = madeUpId(4);
    cues.died = madeUpId(5);
    cues.pickup = madeUpId(6);
    cues.menu = {
        .up = madeUpId(7),
        .down = madeUpId(8),
        .left = madeUpId(9),
        .right = madeUpId(10),
        .stopped = madeUpId(11),
        .chosen = madeUpId(12),
        .refused = madeUpId(13),
        .opened = madeUpId(14),
        .cancelled = madeUpId(15),
        .closed = madeUpId(16),
    };
    cues.continueItem.landed = madeUpId(17);
    cues.startItem.chosen = madeUpId(18);
    cues.titleItem.chosen = madeUpId(19);
    cues.message = {
        .opened = madeUpId(20),
        .typed = madeUpId(21),
        .shown = madeUpId(22),
        .turned = madeUpId(23),
        .closing = madeUpId(24),
    };
    return cues;
}
