// The game's combat: the two teams, the hero's sword, the enemies' touch, and the numbers that time them,
// with the CombatKit fighters the hero and the enemies carry as parts (actors.h).
//
//     const ActorKit::Actor hero{.ownValues = {{Payload, 0}}, .parts = {zorlduh::HeroFighter()}};
//
// Attack swings the sword in a sweep from the hero's right-hand side round to straight ahead, over 8 ticks,
// and 4 ticks after, the hero standing through all 12. An enemy the blade meets loses 1 health and is
// knocked back 8 pixels over 8 ticks, once a swing; two hits kill it. An enemy that touches the hero takes
// half a heart, knocks the hero back the same way, and the hero is out of reach for the 48 ticks after.
#pragma once

#include <array>
#include <cstdint>
#include <string_view>
#include <utility>
#include <vector>

#include "retropp/geometry.h"

#include "CombatKit/faced.h"
#include "CombatKit/fighter.h"
#include "CombatKit/move.h"

#include "game/controls.h"
#include "game/scripting.h"

namespace zorlduh {

// Whose bodies a strike hits: the sword hits Enemy, an enemy's touch hits Hero.
enum class Team : std::uint8_t { Hero, Enemy };

// The 16×16 frame of the hero's and the enemies' sprites, in their own pixels: the box of every body and
// of an enemy's touch.
inline constexpr retropp::IntRect kFrame{.x = 0, .y = 0, .width = 16, .height = 16};

// One position of the sword's sweep: the ticks of the swing the blade is there, and the box it covers there
// while the hero faces down, in the hero's pixels. Faced::turned makes the box for the other three facings.
struct SwordPosition {
    int from = 0;
    int to = 0;
    retropp::IntRect strike{};
};

// The sweep, in the order the blade passes: beside the hero on its right-hand side (the left of the screen
// while it faces down), between that and straight ahead at 45°, and straight ahead, reaching 8 pixels past
// the hero's frame.
inline constexpr std::array<SwordPosition, 3> kSwordSweep{{
    {.from = 0, .to = 2, .strike = {.x = -12, .y = 6, .width = 12, .height = 8}},
    {.from = 2, .to = 4, .strike = {.x = -10, .y = 12, .width = 12, .height = 12}},
    {.from = 4, .to = 8, .strike = {.x = 0, .y = 16, .width = 16, .height = 8}},
}};

// The swing, in ticks: the sweep, and the ticks after it with the blade held ahead.
inline constexpr int kSwordSweepTicks = 8;
inline constexpr int kSwordRecoveryTicks = 4;

// What a hit takes: the sword 1 of an enemy's health, a touch half of one of the hero's hearts.
inline constexpr int kSwordPayload = 1;
inline constexpr int kTouchPayload = 1;

// How far a hit pushes the struck away from the striker, and over how many ticks: the sword's and the
// touch's alike.
inline constexpr int kKnockbackPixels = 8;
inline constexpr int kKnockbackTicks = 8;

// How long the hero is out of reach after a hit, in ticks.
inline constexpr int kInvincibleTicks = 48;

// An enemy's health at the start: two sword hits.
inline constexpr int kEnemyHealth = 2;

// The hero's hearts at the start, in halves: three whole hearts. A heart taken raises them to this at most.
inline constexpr int kFullHearts = 6;

// What the heart an enemy leaves gives back, in halves: one whole heart.
inline constexpr int kHeartPickupHalves = 2;

// Where an enemy's heart is left, from the enemy's position: the 8×8 heart centered in its 16×16 frame.
inline constexpr retropp::Vec2i kHeartDropOffset{.x = 4, .y = 4};

// How long the world holds still after the hero's last heart is gone, in ticks, before a new game starts.
inline constexpr int kGameOverTicks = 60;

// The lake's two enemies: their names, and where each starts, in the lake's pixels.
inline constexpr std::array<std::string_view, 2> kEnemyNames{"enemy-1", "enemy-2"};
inline constexpr std::array<retropp::Vec2i, 2> kEnemyStarts{{{.x = 80, .y = 32}, {.x = 240, .y = 72}}};

// An enemy's wander, in ticks: each leg walks this long, then stands this long.
inline constexpr int kWanderWalkTicks = 24;
inline constexpr int kWanderStandTicks = 16;

// The hero's fighter: a body the size of its frame on Team::Hero, out of reach for kInvincibleTicks after a
// hit; the move "slash", started by Attack, standing the hero through its 12 ticks, a strike for each
// position of the sweep out in that position's ticks, each hitting Team::Enemy and knocking it back; and
// its own Payload, which a hit on it writes.
[[nodiscard]] inline CombatKit::Fighter HeroFighter() {
    std::vector<CombatKit::Strike> sweep;
    for (const SwordPosition& position : kSwordSweep) {
        sweep.push_back({.box = CombatKit::Faced::turned(position.strike, kFrame),
                         .hits = {Team::Enemy},
                         .payload = kSwordPayload,
                         .knockback = {.pixels = kKnockbackPixels, .ticks = kKnockbackTicks},
                         .during = {.from = position.from, .to = position.to}});
    }
    return CombatKit::Fighter{
        .bodies = {{.box = kFrame, .team = Team::Hero, .invincible = kInvincibleTicks}},
        .moves = {{.name = "slash",
                   .active = kSwordSweepTicks,
                   .recovery = kSwordRecoveryTicks,
                   .strikes = std::move(sweep),
                   .holds = true}},
        .starts = {{&Input::attack, "slash"}},
        .payload = Payload,
    };
}

// An enemy's fighter: a body the size of its frame on Team::Enemy; a touch the same size, out on every
// tick, that hits Team::Hero and knocks it back; and its own Payload, which a hit on it writes.
[[nodiscard]] inline CombatKit::Fighter EnemyFighter() {
    return CombatKit::Fighter{
        .bodies = {{.box = kFrame, .team = Team::Enemy}},
        .strikes = {{.box = kFrame,
                     .hits = {Team::Hero},
                     .payload = kTouchPayload,
                     .knockback = {.pixels = kKnockbackPixels, .ticks = kKnockbackTicks}}},
        .payload = Payload,
    };
}

}  // namespace zorlduh
