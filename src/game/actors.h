// The game's actors as values: the hero the player moves, a readable thing, the guarded gate's cast — the
// guard, a chest, the pressure plate, and the gate —, an enemy, and the heart an enemy leaves. The world
// lists all but the heart (areas.h), which an enemy's script spawns, and the scene spawns and runs them.
//
//     WorldKit::WorldActor hero{.name = std::string{zorlduh::kHeroName}, .actor = zorlduh::Hero(walk),
//                               .in = {Overworld, Meadow}, .at = zorlduh::kPlayerStart};
//     WorldKit::AreaActor sign{.actor = zorlduh::Readable(zorlduh::signs()[0]), .at = {48, 32}};
#pragma once

#include <string_view>

#include "ActorKit/actor.h"
#include "ScriptKit/entry.h"
#include "ScriptKit/value.h"
#include "TopDownMovement/walker.h"

#include "assets/assets.h"
#include "game/signs.h"

namespace zorlduh {

// The name the world gives the hero, by which the game finds its id in the scene.
inline constexpr std::string_view kHeroName = "hero";

// The hero: solid, walked by the pad's directions through `walk`, drawn at the actor slot as its walker's
// frame. Pressing Interact acts on the actor it faces, and it sets off the touch and near triggers of the
// actors it meets. It fights as HeroFighter (combat.h): Attack swings the sword, and an enemy's touch takes
// half a heart (scripts/hero_hurt.h).
[[nodiscard]] ActorKit::Actor Hero(const TopDownMovement::WalkerConfig& walk);

// A readable thing: an unseen box one cell across, read with Interact from any side. The area's map draws
// the sign or the rock on its cell, and the collision map holds the cell solid.
[[nodiscard]] ActorKit::Actor Readable(const Sign& sign);

// How the guard walks: a pixel a tick, in the hero's collision box, through the guard sheet's walk.
[[nodiscard]] TopDownMovement::WalkerConfig GuardConfig(const Assets& assets);

// The guard before the gate: solid, walked by his own Heading through GuardConfig, drawn at the actor slot
// as his walker's frame. His scripts are his beat, blocking the hero, talking, the alarm, and turning to
// the hero (scripts/).
[[nodiscard]] ActorKit::Actor Guard(const Assets& assets);

// A chest one 16×16 slot across, solid, drawn shut until `opened` holds and open after. Read with Interact
// from the row below it, once: its script sets `opened`, shows `text`, and does `gives`.
[[nodiscard]] ActorKit::Actor Chest(const Assets& assets, ScriptKit::Value<bool> opened, std::string_view text,
                                    ScriptKit::Entry gives);

// The pressure plate: one 16×16 slot across, walked over, drawn at the underfoot slot — up, or pressed
// while the hero stands on it. Touched, it raises the alarm.
[[nodiscard]] ActorKit::Actor Plate(const Assets& assets);

// The gate across the field's forest path: four cells wide and one tall, at the actor slot, solid and shut
// until the guard stands aside, then open and walked through.
[[nodiscard]] ActorKit::Actor Gate(const Assets& assets);

// How an enemy walks: as a SlowWalker takes it, half a pixel a tick, in the hero's collision box, through
// the enemy sheet's animation.
[[nodiscard]] TopDownMovement::WalkerConfig EnemyConfig(const Assets& assets);

// An enemy: walked through by the hero and walking through it, wandering by its own Heading
// (scripts/wander.h) through EnemyConfig, drawn at the actor slot as its walker's frame. It fights as
// EnemyFighter (combat.h): its touch hurts the hero, and two sword hits take its kEnemyHealth and remove it,
// leaving a HeartPickup where it stood (scripts/enemy_hurt.h).
[[nodiscard]] ActorKit::Actor Enemy(const Assets& assets);

// The heart an enemy leaves: one 8×8 cell, walked over, drawn at the actor slot as the hearts sheet's full
// heart. The hero walking onto it takes it, which gives back one whole heart, up to kFullHearts
// (scripts/pick_up_heart.h); an enemy walking over it leaves it where it lies.
[[nodiscard]] ActorKit::Actor HeartPickup(const Assets& assets);

}  // namespace zorlduh
