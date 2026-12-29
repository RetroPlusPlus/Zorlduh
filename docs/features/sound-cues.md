# Sound cues

**Date:** 2026-12-29
**Status:** In testing — the fight, the game over, every menu, and the message box each sound, every sound
played from the tick's events.

## Concept

The game plays every sound from one place: after each tick, `playCues` plays the sound each of the tick's
events names. The fight's events and the game over name sounds of their own. A menu and the message box
report a sound for what each tick did, from ids the game hands them, and the tick adds that sound to its
events as a `MenuCue` or a `MessageCue`. So the simulation says what happened, and one call after the tick
turns it into sound.

## Design decisions

- **The sounds belong to the game and to the modules that report them.** The engine's audio is two calls:
  `AudioLibrary::registerAudio` once for each file, and `AudioSystem::play` for each sound. The game's
  `src/audio/` holds the ids and plays them. MenuKit and WindowKit each hold the ids the game gives them and
  report the one for what a tick did, and the game plays it, as the game draws what they report.
- **One event stream, one consumer.** Every sound reaches `playCues` through `GameState::events`, so a test
  reads what would sound from the events alone, headless.
- **A menu sounds at every step.** Each direction has a sound of its own, so moving up can rise and moving
  down fall; a direction that leaves the cursor in place, a choice, a refusal, a menu opening, a cancel,
  and the last window closing each have one too. An item's own sound takes the place of the menu's for the
  same thing: the most specific one sounds, one sound for each thing. A menu opened from another reads the
  sounds it leaves empty from the menus beneath it, so the title and pause menus each set one `MenuSounds`
  and every menu they open sounds alike. CONTINUE, START, and TITLE have sounds of their own.
- **A direction against an edge sounds once for each hold.** The press sounds it, and the repeats of the
  same held direction stay silent until the cursor moves again or another direction is pressed.
- **The message box sounds as it types.** Its box opening, each glyph coming into view, a page shown whole,
  a page turned, and the close beginning each have a sound. Spaces and line breaks type in silence, as
  they are blank on the page.
- **One sound a tick for each menu and the message box.** What the press did sounds first: Interact on a
  tick that also types a glyph sounds the page shown, turned, or closing, in place of the typing.
- **The fight's five events and the game over sound.** `SwordSwung`, `EnemyHit`, `EnemyDied`, `PlayerHurt`,
  and `PickupTaken` each name a sound, and `PlayerDied` sounds as the world holds still.
- **Entering an area is silent.** The area's name typing out in the HUD strip marks it.
- **A menu's or the message box's opening sounds on the tick after it opens.** The game opens each in its
  tick, and the module reports the opening on its next advance, one tick (16.7 ms) later, so every sound
  comes from one place.
- **The tones are placeholders.** `tools/placeholder_audio.py` writes them as the art script writes the art:
  deterministic, committed, and checked with `--check`. Each is a short square or triangle tone, a sweep,
  a run of notes, or a burst of noise, 24,000 samples a second, one channel, 16-bit.

## Implementation details

| Part | Where |
|---|---|
| `Cues`, `registerCues`, `cueOf`, `cuesOf`, and `playCues` | `src/audio/cues.{h,cpp}` |
| the events, with `MenuCue` and `MessageCue` | `src/game/events.h` |
| the menus' and the message box's sounds into the events | `src/game/sim.{h,cpp}` |
| the title and pause menus' sounds | `titleMenu` and `pauseMenu`, `src/game/menus.{h,cpp}` |
| the audio system, the sounds registered, and `playCues` after each tick | `src/main.cpp` |
| the tones | `tools/placeholder_audio.py`, writing `assets/audio/sfx/` |
| the tests | `tests/test_audio_cues.cpp`, with `tests/made_up_cues.h` |

Each sound is registered with `AssetPolicy::Embed`, so the 24 files are baked into the executable.
`gameConfig` takes the `Cues` as its last argument; a default `Cues` leaves every sound empty, and a
game over it is silent.

| Event | Sound | File |
|---|---|---|
| `SwordSwung` | a square sweep from 880 to 440 Hz, 80 ms | `sword.wav` |
| `EnemyHit` | a burst of noise, 60 ms | `hit.wav` |
| `EnemyDied` | three falling notes, 660, 494, and 330 Hz, 40 ms each | `enemy-died.wav` |
| `PlayerHurt` | 220 Hz, 150 ms | `hurt.wav` |
| `PlayerDied` | four falling notes, 523, 440, 349, and 262 Hz, 150 ms each | `died.wav` |
| `PickupTaken` | two rising triangle notes, 784 and 1047 Hz, 50 ms each | `pickup.wav` |
| `AreaChanged` | silent | |

| A menu | Sound | File |
|---|---|---|
| the cursor moves up | 523 then 659 Hz, 30 ms each | `menu-up.wav` |
| the cursor moves down | 659 then 523 Hz, 30 ms each | `menu-down.wav` |
| the cursor moves left | 659 Hz, 30 ms | `menu-left.wav` |
| the cursor moves right | 784 Hz, 30 ms | `menu-right.wav` |
| a direction leaves the cursor in place | 110 Hz, 50 ms | `menu-stopped.wav` |
| an item chosen | 784 then 1047 Hz, 50 ms each | `menu-chosen.wav` |
| a disabled item refused | 147 Hz, 100 ms | `menu-refused.wav` |
| a menu opening | a sweep from 440 to 880 Hz, 100 ms | `menu-opened.wav` |
| a menu cancelled | a sweep from 880 to 440 Hz, 100 ms | `menu-cancelled.wav` |
| the last window closed | 440 Hz, 20 ms | `menu-closed.wav` |
| the cursor arriving on CONTINUE | a 196 Hz triangle, 60 ms | `menu-dull.wav` |
| START chosen | four rising notes, 523, 659, 784, and 1047 Hz, 80 ms each | `start.wav` |
| TITLE chosen | 659 then 440 Hz, 80 ms each | `to-title.wav` |

| The message box | Sound | File |
|---|---|---|
| the box opening | a sweep from 330 to 660 Hz, 80 ms | `message-opened.wav` |
| a glyph typed | 1047 Hz, 15 ms | `message-typed.wav` |
| a page shown whole | 880 Hz, 30 ms | `message-shown.wav` |
| a page turned | 660 then 880 Hz, 40 ms each | `message-turned.wav` |
| the close beginning | a sweep from 660 to 330 Hz, 80 ms | `message-closing.wav` |

Every tone is a square wave but the two the tables name as triangles. Every tone falls in a straight line from its peak at its
first sample toward silence at its last.

## Playing it

| Do this | What you hear |
|---|---|
| Start the game | The title menu's opening as it grows. |
| Press Down from START | CONTINUE's dull note as the cursor arrives on it. |
| Press Down again, then Up twice | The falling two notes onto OPTIONS, CONTINUE's dull note, then the rising two notes onto START. |
| Press Left or Right on the title menu | A low thud, once; held, silent after. |
| Press X on CONTINUE | The refusal. |
| Press Z on the title menu | Silence: the title menu stays. |
| Choose OPTIONS, then WINDOWS | Each menu's opening as it grows. |
| Press Right twice in WINDOWS | A note for the move onto CLIP, then the thud at the edge. |
| Press Z in WINDOWS | The cancel, as the window closes. |
| Press X on START | START's four rising notes, then the closing note as the window goes. |
| Press Return in play, then X on RESUME | The pause menu's opening, the choice, then the closing note as the window goes. |
| Pause, choose TITLE | TITLE's two falling notes. |
| Read the meadow's sign | The box's opening, a blip for each letter, and silence for each space. |
| Press X while a page types, on a whole page, and on the last page | The page shown, the page turned, and the close, each in place of that tick's blip. |
| Swing the sword | The sweep, every swing. |
| Hit an enemy, and hit it again | A burst of noise each hit; with the second, the three falling notes as it dies. |
| Walk onto the heart it leaves | The two rising notes. |
| Walk into an enemy | The low hurt tone. |
| Lose the last half heart | The hurt tone, then the four falling notes as the world holds still. |
| Walk from the meadow into the lake | Silence, and the lake's name typing out. |

## Open questions / future work

- **Music**, through the engine's chiptune or PCM music, with the game's own design.
- **The game's own sounds** in place of the placeholder tones.
