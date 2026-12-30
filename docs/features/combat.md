# Combat

**Date:** 2026-12-18
**Status:** In testing — the hero's sword and the swish behind the sweep, two enemies in the lake, the hearts lost to a touch, the hero's
time out of reach and its flicker, and game over with the new game after it are in place, built on
CombatKit and run by the game's scene. The hearts are shown in the HUD strip, and each enemy that dies
leaves a heart the hero takes by walking onto it ([hud-and-pickup.md](hud-and-pickup.md)).

## Concept

The game's combat is CombatKit's primitives on the game's own actors. The hero carries a fighter with a
body and one move, the slash, started by Attack: a sweep of the sword from the hero's right-hand side round
to straight ahead. The lake holds two enemies, each a fighter with a body
and a hazard the size of its frame, its touch. The scene runs CombatKit's tick after ActorKit's, so a hit
is found, pushed, and reported by the scene alone. What a hit means is the game's: an enemy's
`Hurt` script takes the sword's payload off its health and dies at 0; the hero's takes the touch's payload
off the game's hearts; the tick ends the game when the hearts reach 0. Five events say what happened —
`SwordSwung`, `EnemyHit`, `EnemyDied`, `PlayerHurt`, and `PlayerDied` — for the HUD and the sounds to read.

## Design decisions

- **The hero's sword sweeps.** "slash" is one move of 12 ticks, the hero standing through it: the blade
  passes from beside the hero on its right-hand side, through 45°, to straight ahead over the first 8
  ticks, and is held ahead for the last 4. Each of the three positions is a strike of its own, out through
  its own ticks of the swing (`Strike::during`): beside on ticks 0–1, between on ticks 2–3, and ahead on
  ticks 4–7, reaching 8 pixels past the hero's frame. Each is the box the blade covers there while the hero
  faces down, turned with the hero by `Faced::turned`, so the sweep runs from the hero's right hand
  whichever way it faces. Every strike hits `Team::Enemy`, takes 1 health, and knocks the enemy 8 pixels
  away over 8 ticks.
- **Each swing hits each enemy once.** The move hits a body once each time it plays, with whichever of its
  strikes meets it first: an enemy that two positions reach is hit by the earlier.
- **The left-hand side is out of reach.** An enemy beside the hero on its left-hand side is past the start
  of the sweep and stays untouched; one behind it, too.
- **An enemy hurts by touch.** Its touch is a hazard the size of its frame that hits `Team::Hero`, takes half
  a heart, and knocks the hero 8 pixels away over 8 ticks. The hero's body is out of reach for the 48 ticks
  after a hit.
- **An enemy is walked through.** It is passable, and its own walk goes through the hero
  (`solidToPlayer = false`), so the hero walks into it, takes the touch, and the knockback parts them.
- **The bodies are the frames.** The hero's body and an enemy's are each its 16×16 frame, the box its sprite
  covers.
- **The payload is a value of each fighter's own.** A hit writes the strike's payload to the struck actor's
  `Payload`, and its `Hurt` script reads it: an enemy's `set(Health, Health - Payload)`, the hero's
  `set(Hearts, max(Hearts - Payload, 0))`. An enemy's script then tests `Health <= 0`; the test reads the
  health with the hit taken off, on the tick after the set, and the enemy asks for `died()`,
  `ActorKit::spawn(heart, {4, 4})`, and `ActorKit::remove()`.
- **A dead enemy leaves a heart.** Every enemy that dies leaves a `HeartPickup` centered where its frame
  stood, on the tick it leaves the world, the same at every kill. The hero walking onto it gets back one
  whole heart, up to three ([hud-and-pickup.md](hud-and-pickup.md)).
- **The enemies wander on a fixed round.** Each walks down, left, up, and right, round and round: each leg
  24 ticks of walking at half a pixel a tick, then 16 ticks standing, so each leg is 12 pixels and a round
  ends where it began. The round is the same every time, so a copied state wanders on exactly as the
  original does.
- **An enemy walks half a pixel a tick through a mover of the game's own.** `SlowWalker`
  (`src/game/slow_walker.h`) is a TopDownMovement `Walker` that steps on the first tick of a heading and on
  every other tick after, keeping its place and its animation frame between. Its walk animation advances
  on the ticks it steps, so the enemy's two frames play at half speed with it. The wander sets the heading
  once a leg.
- **The enemies wake with the lake.** Each is awake while the lake is on screen (`AwakeWhen::OnScreen`):
  off screen they hold where they are, mid-wander, and carry on from there when the lake comes back.
- **The sword, its swish, and the flicker are drawn by the game.** `Sword` returns the sword sprite for the
  swing's position, its grip at the hero's edge and its tip at the far end of that position's strike;
  `Swish` returns the swish's frame for the swing's tick; `HeroShown` is false on ticks 4–7, 12–15, … of the
  hero's time out of reach. `DressActors`, handed to the scene's `layers` as its dress function, puts the
  swish and then the sword in beside the hero's sprite, so the blade draws over the swish, and drops the
  hero's sprite on those ticks.
- **The sword art is the upright blade and that blade turned.** One 16×16 frame points up; the second is
  the first turned 45° clockwise by the art script, in the 24×24 frame the turn needs (`SwordLook`, two
  sheets). Quarter turns of the two give every way the blade points through a sweep in any facing:
  a position's quarter turns facing down, plus one for each quarter turn clockwise from facing down to the
  hero's facing, as the strikes turn.
- **A swish trails the blade.** On ticks 2–7 of the swing a translucent white arc round the hero — from its
  right-hand side round to straight ahead, inside the blade's tip — is drawn beneath the blade: the arc to
  the diagonal on ticks 2–3, the whole arc on 4–5, and the arc thinner and fainter on 6–7. Its three frames
  are one sheet through a palette of white at three opacities, turned with the hero as the strikes are; the
  blur is the palette's alpha, so each frame is one plain sprite.
- **Each event sounds,** played from the event stream after each tick ([sound-cues.md](sound-cues.md)).
- **Game over holds the world still, then starts a new game.** On the tick the last half heart goes, the
  tick reports `PlayerDied` and the game-over screen begins: for 60 ticks the world holds still, and Start
  and Interact are passed over. Then `restart` makes a new game in play — the hero in the meadow with full hearts,
  both enemies back, the chests and the gate shut — keeping how fast messages type and how the menus open.
- **The events come from the module's report and from a command.** `SwordSwung` is the tick's read of the
  hero's move on its first tick; `EnemyHit` and `PlayerHurt` come from the tick's contacts; `EnemyDied` is
  the `died` command's, whose handler adds the event; `PlayerDied` is the tick's own.

## Implementation details

| Part | Where |
|---|---|
| `Input::attack`, set from Attack (Z, the pad's B) | `src/game/controls.h`, `src/input/input.cpp` |
| the teams, the numbers, the enemies' names and starts, `HeroFighter`, and `EnemyFighter` | `src/game/combat.h` |
| `Hearts`, `Health`, `Payload`, `Hit`, `Hurt`, and the `died` command | `src/game/scripting.{h,cpp}` |
| the scripts: `wander`, `enemyHurt`, and `heroHurt`, one to a file | `src/game/scripts/` |
| `SlowWalker` | `src/game/slow_walker.h` |
| `Hero` with its fighter, `EnemyConfig`, `Enemy`, and the `HeartPickup` it leaves | `src/game/actors.{h,cpp}` |
| the lake's two enemies in the world | `gameWorld`, `src/game/areas.cpp` |
| `Assets::enemyWalk`, the enemy sheet's two frames on every facing; `Assets::sword`, the upright 16×16 frame, and `Assets::swordDiagonal`, the turned 24×24 one, chosen by `SwordLook`; `Assets::swish`, the swish's three 24×24 frames, and `Palettes::swish` | `src/assets/assets.{h,cpp}` |
| the sword's two frames, the diagonal one the upright turned 45°, and the swish's three frames and palette | `tools/placeholder_art.py`, `assets/gfx/sprites/{sword,sword-diagonal,swish}.png`, `assets/palettes/sprites/swish.png` |
| `Screen::GameOver`, `GameState::hearts` and `gameOverTicks`, the five events, `restart`, and the tick | `src/game/sim.{h,cpp}` |
| `Sword` with the sweep's poses, `Swish`, `HeroShown`, and `DressActors` | `src/render/combat.{h,cpp}` |
| the dress function handed to the scene | `src/main.cpp` |
| the tests | `tests/test_combat.cpp`; the sword's and the swish's sheets and the swish's palette in `tests/test_assets.cpp` |

| Name | Value | What |
|---|---|---|
| `kSwordSweep` | ticks 0–1 {−12, 6, 12, 8}; ticks 2–3 {−10, 12, 12, 12}; ticks 4–7 {0, 16, 16, 8} | the sweep's three positions: the ticks of each and the box the blade covers there facing down |
| `kSwordSweepTicks`, `kSwordRecoveryTicks` | 8, 4 | the sweep, and the ticks after it with the blade held ahead |
| `kSwordPayload`, `kTouchPayload` | 1, 1 | an enemy's health a hit takes; the half hearts a touch takes |
| `kKnockbackPixels`, `kKnockbackTicks` | 8, 8 | the push of a hit or a touch |
| `kInvincibleTicks` | 48 | the hero's time out of reach after a touch |
| `kEnemyHealth` | 2 | |
| `kFullHearts` | 6 | three whole hearts, in halves |
| `kGameOverTicks` | 60 | |
| `kEnemyStarts` | (80, 32), (240, 72) | `enemy-1` west of the pond, `enemy-2` east of it, in the lake's pixels |
| `kWanderWalkTicks`, `kWanderStandTicks` | 24, 16 | a leg of the wander |

The sword's sprite at each position while the hero faces down (`kSwordPoses`, `src/render/combat.cpp`):

| Position | Top-left, in the hero's pixels | Frame | Quarter turns clockwise | Points |
|---|---|---|---|---|
| beside | (−12, 2) | up (16×16) | 3 | left |
| between | (−16, 6) | diagonal (24×24) | 2 | down and left |
| ahead | (0, 8) | up (16×16) | 2 | down |

The swish's frame by tick of the swing (`kSwishFrames`, `src/render/combat.cpp`). The frame stands at
(−12, 4) in the hero's pixels while the hero faces down (`kSwishBox`) and turns with the hero:

| Ticks | Frame | What shows |
|---|---|---|
| 0–1 | — | the blade alone |
| 2–3 | 0 | the arc from the hero's right-hand side to the diagonal, brightest nearest the blade |
| 4–5 | 1 | the whole arc, round to straight ahead, brightest nearest the blade |
| 6–7 | 2 | the whole arc, thinner and fainter |
| 8–11 | — | the blade alone |

A swing, tick by tick, from the press:

| Tick | The blade | What happens |
|---|---|---|
| 0–1 | beside the hero, on its right-hand side | the slash starts on tick 0; `SwordSwung`; the hero takes tick 0's step and stands from the next; an enemy beside the hero there is hit on tick 0 |
| 2–3 | between, at 45°, the swish trailing it to the diagonal | an enemy straight ahead and to the hero's right is hit on tick 2 |
| 4–7 | straight ahead, the whole swish behind it on 4–5 and fading on 6–7 | an enemy ahead and to the hero's left is hit on tick 4 |
| 8–11 | held ahead, out of play | the swing's last tick is 11; the hero walks again from tick 13 |

A hit, from the tick of its contact, `EnemyHit`:

| Ticks after | What happens |
|---|---|
| 1–8 | the enemy is pushed a pixel a tick away from the hero, stopped by a wall |
| 2 | the enemy's health is 1, or 0 on the second hit |
| 3 | on the second hit, `EnemyDied`, the enemy is gone, and a heart lies where it stood |

A touch, from the tick the enemy's frame meets the hero's:

| Tick | What happens |
|---|---|
| 0 | `PlayerHurt`; the hero is out of reach |
| 1–8 | the hero is pushed a pixel a tick away from the enemy, stopped by a wall |
| 2 | the hearts are one half heart fewer |
| 4–7, 12–15, … 44–47 | the hero's sprite is dropped |
| 49 | the hero is in reach again; a touch still overlapping hurts again |

## Playing it

From the meadow, walk east through the door into the lake.

| Do this | What you see |
|---|---|
| Walk into the lake | Two horned blobs wander, one west of the pond and one east of it, each down, left, up, and right in a small square, pausing at each corner. |
| Press Z facing each way | The sword sweeps from your right-hand side round to straight ahead, in every facing, a white swish trails the blade and fades, and you stand still for the swing. |
| Swing with an enemy beside you on your right, then ahead of you | Each is hit, knocked back a little, away from you. |
| Swing with an enemy beside you on your left, or behind you | It is untouched. |
| Swing at an enemy | It is knocked back a little, away from you. |
| Swing at it again | It disappears, and a heart lies where it stood. |
| Walk onto the heart with a heart or more missing | The heart is gone, and one whole heart fills back in the HUD strip. |
| Walk onto a heart at full hearts | The heart is gone, and the hearts stay full. |
| Swing at an enemy against a wall | It is knocked back only as far as the wall. |
| Walk into an enemy | You are knocked back away from it and flicker for under a second; walking into it again while you flicker leaves you as you are. |
| Stay against it after the flicker | You are knocked back and flicker again. |
| Be touched six times | The world stops for a second, then a new game starts in the meadow: both enemies back in the lake, the chests and the gate shut. |
| Leave the lake and come back | The enemies stand where they were while you were away and carry on. |
| Pause, choose WARP or TITLE | As before; TITLE then START brings back every enemy. |
| Press Z in the pause menu | It cancels, as before: back a menu, or closed from the first. |

## Open questions / future work

- **What CombatKit does that the game leaves to its example**, the boxing gym, for the game's own design:
  hitstop, stun, a cancel window from one move into another, a strike or a body switched by a value, a
  move started by a script, a projectile, a `Hit` script, a hazard of its own such as spikes, and `Hurt`
  scripts by the side the hit came from.
- **A direction pressed during the swing** is left out of the order of presses the hero's walker keeps, so
  a diagonal held through the swing turns by the presses before it.
