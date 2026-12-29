# HUD and pickup

**Date:** 2026-12-23
**Status:** In testing — the hero's hearts are shown in the HUD strip in half-heart steps, and every enemy
that dies leaves a heart the hero takes by walking onto it.

## Concept

The HUD strip shows the hero's hearts beside the area's name, with the coin count beneath them. The meter is
a component like the strip's other two: `HeartMeter` reads `GameState::hearts` and returns three sprites,
each heart full, half, or empty. The heart an enemy leaves is an actor: the enemy's death script spawns it
where the enemy stood, the scene draws it among the actors, and its own script, started by the hero's touch,
gives back one whole heart and removes it. The tick reports each heart taken as `PickupTaken`.

## Design decisions

- **The strip has two rows of 8 px.** The top row holds the three hearts from x 8 and the area's name
  right-aligned to x 152; the bottom row holds "COINS" and the count under the hearts. Three hearts (24 px),
  "COINS 20" (64 px), and "West Wing" (72 px), the longest name, are 160 px together, the strip's whole
  width, so on one row they would touch. On two rows the longest name, from x 80, is 48 px clear of the
  hearts.
- **The hearts fill from the left in half-heart steps.** Heart `i` (0, 1, 2) is full at 2(i + 1) halves or
  more, half at 2i + 1, and empty at 2i or fewer:

  | `hearts` | `heart:0` | `heart:1` | `heart:2` |
  |---|---|---|---|
  | 6 | full | full | full |
  | 5 | full | full | half |
  | 4 | full | full | empty |
  | 3 | full | half | empty |
  | 2 | full | empty | empty |
  | 1 | half | empty | empty |
  | 0 | empty | empty | empty |

- **Every enemy that dies leaves a heart.** The simulation is deterministic, and a copied state runs on
  exactly as the original does, so the drop is the same every time. Two enemies leave two hearts.
- **The heart lies where the enemy stood.** The enemy's `Hurt` script, at 0 health, asks for `died()`,
  `ActorKit::spawn(heart, {4, 4})`, and `ActorKit::remove()` in that order: the 8×8 heart is spawned
  centered in the enemy's 16×16 frame, on the tick the enemy leaves the world.
- **The hero alone takes it.** The heart's script starts on `Touch`, and the hero is the one actor that sets
  off `Touch`, so an enemy walking over a heart leaves it lying. The heart is passable, so the hero walks
  onto it.
- **A heart gives back one whole heart, up to three.** Its script is
  `set(Hearts, min(Hearts + kHeartPickupHalves, kFullHearts))`, `taken()`, and `ActorKit::remove()`: one
  expression writes the capped value.
- **A heart is taken at full hearts.** It is removed and reported as `PickupTaken`, and the hearts stay at
  six.
- **A new game clears every heart.** A new game is a new scene made from the world's entries, so after game
  over, TITLE, or a new game of any kind, the lake holds its two enemies alone.
- **The meter shows on every screen but the title.** On the game-over screen it stands at three empty
  hearts through the held second, and the new game shows three full.

## Implementation details

| Part | Where |
|---|---|
| `HeartMeter` | `src/render/heart_meter.{h,cpp}` |
| the strip's rows and where each of its three components sits | `kHudTopRowY`, `kHudBottomRowY`, `kHeartsAt`, `kCoinsAt`, `kAreaNameAt`, `kAreaNameWidth`, `src/render/layout.h` |
| the HUD layer: `AreaName`, `CoinCount`, and `HeartMeter` | `src/main.cpp` |
| `kHeartPickupHalves` and `kHeartDropOffset` | `src/game/combat.h` |
| the `taken` command and its handler | `src/game/scripting.{h,cpp}` |
| `HeartPickup`, and `Enemy` leaving it | `src/game/actors.{h,cpp}` |
| the heart's script, `pickUpHeart`, and the enemy's, `enemyHurt(drop)` | `src/game/scripts/pick_up_heart.h`, `src/game/scripts/enemy_hurt.h` |
| `PickupTaken` | `src/game/sim.h` |
| the tests | `tests/test_hud.cpp`; the name's row in `tests/test_area_name.cpp` |

| Name | Value | What |
|---|---|---|
| `kHudTopRowY`, `kHudBottomRowY` | 0, 8 | the strip's two rows |
| `kHeartsAt` | (8, 0) | the first heart; each next one 8 px to the right |
| `kCoinsAt` | (8, 8) | "COINS" and the count |
| `kAreaNameAt`, `kAreaNameWidth` | (0, 0), 152 | the run the name is right-aligned in |
| `kHeartPickupHalves` | 2 | what a heart gives back, in halves |
| `kHeartDropOffset` | (4, 4) | where the heart lies, from the enemy's position |
| `kFullHearts` | 6 | the most the hearts go up to |

The heart is drawn from the HUD's hearts sheet: the full heart's 8×8 slot through the hearts palette, at the
actor slot, sorted among the other actors by the bottom of its box.

## Playing it

| Do this | What you see |
|---|---|
| Start a game | Three full hearts at the top-left of the strip, COINS 0 beneath them, and "Meadow" typed out at the top-right. |
| Walk east into the lake | "Lake" types out in the top-right corner; the hearts and the coins stay where they are. |
| Walk into an enemy | The third heart drops to half. Each touch after takes another half, right to left. |
| Swing twice at an enemy | It disappears, and a heart lies where it stood. |
| Walk onto the heart with a heart or more missing | The heart is gone, and one whole heart fills back in the strip. |
| Kill the second enemy and walk onto its heart at full hearts | The heart is gone, and the hearts stay full. |
| Leave a heart lying and wait for the other enemy to wander over it | The heart stays where it lies. |
| Be touched until the last half goes | Three empty hearts while the world holds still, then a new game: three full hearts, both enemies back, and the hearts that lay in the lake gone. |
| Pause, choose WARP, then West Wing | "West Wing" at the top-right, clear of the hearts. |
| Open the coin chest in the field | COINS 20 beneath the hearts. |

## Open questions / future work

- **`PickupTaken` sounds,** with the other events, played from the event stream after each tick
  (`sound-cues`).
