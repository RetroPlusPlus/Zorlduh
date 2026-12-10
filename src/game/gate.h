// The guarded gate across the field's forest path: where the guard, the two chests, the pressure plate,
// and the gate stand in the field, in the field's pixels, the names the world gives them, and what each
// one says. The field is 30×16 cells of 8 pixels; its forest path is the doorway in its south wall,
// columns 13 to 16 of row 15.
//
//     WorldKit::AreaActor guard{.name = std::string{zorlduh::kGuardName}, .actor = zorlduh::Guard(assets),
//                               .at = zorlduh::kGuardStart};
#pragma once

#include <chrono>
#include <string_view>

#include "retropp/geometry.h"

namespace zorlduh {

// The gate's pixel columns, from its left edge up to one past its right, and the top of its row: the
// four doorway cells of the forest path.
inline constexpr int kGateLeft = 104;
inline constexpr int kGateRight = 136;
inline constexpr int kGateY = 120;

// Where the guard's position runs on his beat, left to right: his 16-pixel frame stays over the gate.
inline constexpr int kBeatLeft = 104;
inline constexpr int kBeatRight = 120;

// The guard's start: on his beat's left end, his feet on the row above the gate.
inline constexpr retropp::Vec2i kGuardStart{.x = kBeatLeft, .y = 104};

// The two places the guard steps aside to, along his beat's row: his frame and his box clear of the
// gate's columns on either side.
inline constexpr int kAsideLeft = 88;
inline constexpr int kAsideRight = 136;

// The hero's box coming within this many pixels of the guard's sets him blocking the hero's way to the
// gate.
inline constexpr int kNearGuard = 48;

// He keeps blocking while the hero's position is within this many pixels of his on both axes. Both boxes
// are 10×8, so every position kNearGuard's trigger fires from lies within kNearGuard + 16 of his on each
// axis, and the blocking holds from the trigger until the hero walks away.
inline constexpr int kBlockReach = kNearGuard + 16;

// The pressure plate: on the rows above the guard's beat, two cells left of the gate's columns, so the
// hero walks onto it by choice.
inline constexpr retropp::Vec2i kPlateAt{.x = 64, .y = 96};

// The two chests, in the field's north corners, each opened from the row below it.
inline constexpr retropp::Vec2i kPassChestAt{.x = 16, .y = 8};
inline constexpr retropp::Vec2i kCoinChestAt{.x = 208, .y = 8};

// How long the alarm stays up once the plate raises it.
inline constexpr std::chrono::seconds kAlarmTime{5};

// The coins in the coin chest.
inline constexpr int kCoinsInTheChest = 20;

// The names the world gives the gate's cast, by which the game and its tests find each one's id.
inline constexpr std::string_view kGuardName = "guard";
inline constexpr std::string_view kPassChestName = "pass chest";
inline constexpr std::string_view kCoinChestName = "coin chest";
inline constexpr std::string_view kPlateName = "plate";
inline constexpr std::string_view kGateName = "gate";

// What the chests and the guard say. Every character is in the game's font.
inline constexpr std::string_view kPassChestText = "You found a pass.";
inline constexpr std::string_view kCoinChestText = "Twenty coins!";
inline constexpr std::string_view kPassText = "A pass! Go on through.";
inline constexpr std::string_view kMoveAlongText = "Move along.";
inline constexpr std::string_view kLouderText = "I SAID MOVE ALONG!";
inline constexpr std::string_view kAlarmText = "Not now! The alarm is up!";

}  // namespace zorlduh
