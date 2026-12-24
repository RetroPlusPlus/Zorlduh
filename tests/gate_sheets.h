// Made-up sheets for the guarded gate's cast, the lake's enemies, and the hearts, for a test that builds the
// game's assets headless: the guard's, the chests', the plate's, the gate's, the enemy's, and the hearts',
// each carved as loadAssets carves the real one, under handles the test makes up; the guard's walk over his
// sheet, two frames of 8 ticks a facing at 60 Hz; and the enemy's walk, its sheet's two frames on every
// facing.
//
//     zorlduh::Assets assets;
//     addGateSheets(assets);
#pragma once

#include <chrono>
#include <cstddef>

#include "retropp/animation.h"
#include "retropp/atlas_manifest.h"
#include "retropp/geometry.h"
#include "retropp/image.h"

#include "assets/assets.h"

inline retropp::AtlasManifest madeUpSheet(retropp::AtlasId id, retropp::PixelSize sheet,
                                          retropp::AssetDimensions slot, retropp::ContentKind kind,
                                          int framesPerAnimation = 0) {
    return retropp::AtlasManifest{
        .atlasId = id,
        .slots = retropp::sliceLayout(sheet, slot, kind, retropp::ReadOrder::LeftRightThenDown),
        .framesPerAnimation = framesPerAnimation,
        .kind = kind,
    };
}

inline void addGateSheets(zorlduh::Assets& assets) {
    assets.guard = madeUpSheet(retropp::AtlasId{41}, {.width = 32, .height = 64}, {.width = 16, .height = 16},
                               retropp::ContentKind::AnimationSeries, 2);
    assets.chest = madeUpSheet(retropp::AtlasId{43}, {.width = 32, .height = 16}, {.width = 16, .height = 16},
                               retropp::ContentKind::Tileset);
    assets.plate = madeUpSheet(retropp::AtlasId{45}, {.width = 32, .height = 16}, {.width = 16, .height = 16},
                               retropp::ContentKind::Tileset);
    assets.gate = madeUpSheet(retropp::AtlasId{47}, {.width = 64, .height = 8}, {.width = 32, .height = 8},
                              retropp::ContentKind::Tileset);
    assets.palettes.guard = retropp::PaletteId{41};
    assets.palettes.chest = retropp::PaletteId{43};
    assets.palettes.plate = retropp::PaletteId{45};
    assets.palettes.gate = retropp::PaletteId{47};
    const auto row = [&](zorlduh::PlayerWalk facing) {
        const std::size_t first = static_cast<std::size_t>(facing) * 2;
        constexpr std::chrono::nanoseconds kFrame{8 * 16'666'667};
        return retropp::Animation{{
            {.label = "step0", .sheet = assets.guard.atlasId, .tileIndex = first, .palette = assets.palettes.guard,
             .duration = kFrame},
            {.label = "step1", .sheet = assets.guard.atlasId, .tileIndex = first + 1,
             .palette = assets.palettes.guard, .duration = kFrame},
        }};
    };
    assets.guardWalk = TopDownMovement::DirectionalAnimations{
        .up = row(zorlduh::PlayerWalk::Up),
        .down = row(zorlduh::PlayerWalk::Down),
        .left = row(zorlduh::PlayerWalk::Left),
        .right = row(zorlduh::PlayerWalk::Right),
    };

    assets.enemy = madeUpSheet(retropp::AtlasId{49}, {.width = 32, .height = 16}, {.width = 16, .height = 16},
                               retropp::ContentKind::SingleAnimation);
    assets.palettes.enemy = retropp::PaletteId{49};
    constexpr std::chrono::nanoseconds kEnemyFrame{8 * 16'666'667};
    const retropp::Animation enemyFrames{{
        {.label = "step0", .sheet = assets.enemy.atlasId, .tileIndex = 0, .palette = assets.palettes.enemy,
         .duration = kEnemyFrame},
        {.label = "step1", .sheet = assets.enemy.atlasId, .tileIndex = 1, .palette = assets.palettes.enemy,
         .duration = kEnemyFrame},
    }};
    assets.enemyWalk = TopDownMovement::DirectionalAnimations{
        .up = enemyFrames, .down = enemyFrames, .left = enemyFrames, .right = enemyFrames};

    assets.hearts = madeUpSheet(retropp::AtlasId{53}, {.width = 24, .height = 8}, {.width = 8, .height = 8},
                                retropp::ContentKind::SpriteSeries);
    assets.palettes.hearts = retropp::PaletteId{53};
}
