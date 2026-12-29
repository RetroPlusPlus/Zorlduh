#!/usr/bin/env python3
"""Writes Zorlduh's placeholder sounds under assets/audio/sfx/: one short tone for each thing the game
plays.

    assets/audio/sfx/{sword,hit,enemy-died,hurt,died,pickup}.wav
                                                  the fight's sounds and the game over
    assets/audio/sfx/menu-*.wav                   the menus': a sound for each direction, a direction
                                                  that leaves the cursor in place, a choice, a refusal,
                                                  a menu opening, a cancel, and the last window closing
    assets/audio/sfx/{menu-dull,start,to-title}.wav
                                                  the sounds of the items with their own: CONTINUE's
                                                  arrival, START's choice, and TITLE's choice
    assets/audio/sfx/message-*.wav                the message box's: its opening, each glyph typed, a
                                                  page shown whole, a page turned, and the close

Each file is a WAV of 24,000 samples a second, one channel, 16-bit signed little-endian PCM: a RIFF
header, a 16-byte fmt chunk of format 1, and the data chunk. The engine resamples a sound to its output
rate as it decodes it.

A sound is one of four kinds, each under an envelope that falls in a straight line from the peak at its
first sample toward silence at its last:

    tone    one note: a square wave, or a triangle wave
    notes   notes one after another, each with its own envelope and its phase from 0
    sweep   one square note whose frequency runs in a straight line from the first frequency to the second
    noise   samples of a linear congruential generator

The peak is a quarter of full scale for a square, a sweep, and noise, and 0.40 of full scale for a
triangle. Every sample is rounded to the nearest integer.

The output is deterministic: running the script again writes identical files.

    python3 tools/placeholder_audio.py            write every file under assets/audio/sfx/
    python3 tools/placeholder_audio.py --check    compare the committed files with what the script
                                                  writes; exit 1 and name each one that differs

Standard library only.
"""

import math
import struct
import sys
from pathlib import Path

ASSET_DIR = Path(__file__).resolve().parent.parent / "assets"

RATE = 24000
FULL_SCALE = 32767
SQUARE_PEAK = 0.25
TRIANGLE_PEAK = 0.40

# ── Waves ────────────────────────────────────────────────────────────────────────────────────────


def _square(phase):
    """+1 through the first half of each cycle, -1 through the second."""
    return 1.0 if phase % 1.0 < 0.5 else -1.0


def _triangle(phase):
    """Rises from -1 to +1 through the first half of each cycle and falls back through the second."""
    p = phase % 1.0
    return -1.0 + 4.0 * p if p < 0.5 else 3.0 - 4.0 * p


WAVES = {"square": (_square, SQUARE_PEAK), "triangle": (_triangle, TRIANGLE_PEAK)}


def _count(seconds):
    """The samples in `seconds`."""
    return int(math.floor(RATE * seconds + 0.5))


def _sample(value, n, count, peak):
    """`value` at sample n of count, under the envelope, at `peak` of full scale, as a 16-bit integer."""
    return int(math.floor(value * (1.0 - n / count) * peak * FULL_SCALE + 0.5))


# ── Sounds ───────────────────────────────────────────────────────────────────────────────────────


def tone(frequency, seconds, wave="square"):
    """One note of `frequency` Hz lasting `seconds`, as a list of samples."""
    shape, peak = WAVES[wave]
    count = _count(seconds)
    return [_sample(shape(frequency * n / RATE), n, count, peak) for n in range(count)]


def notes(frequencies, seconds, wave="square"):
    """A note of each frequency in turn, each lasting `seconds`."""
    out = []
    for frequency in frequencies:
        out += tone(frequency, seconds, wave)
    return out


def sweep(start, end, seconds):
    """One square note running from `start` Hz to `end` Hz in a straight line over `seconds`. Its phase is
    the running sum of each sample's frequency over the sample rate, from 0."""
    count = _count(seconds)
    out = []
    phase = 0.0
    for n in range(count):
        out.append(_sample(_square(phase), n, count, SQUARE_PEAK))
        phase += (start + (end - start) * n / count) / RATE
    return out


def noise(seconds):
    """`seconds` of noise: x <- (1103515245 x + 12345) mod 2^31 from x = 1, one step a sample, each sample
    x / 2^30 - 1."""
    count = _count(seconds)
    out = []
    x = 1
    for n in range(count):
        x = (1103515245 * x + 12345) % (1 << 31)
        out.append(_sample(x / (1 << 30) - 1.0, n, count, SQUARE_PEAK))
    return out


# ── WAV writing ──────────────────────────────────────────────────────────────────────────────────


def wav_bytes(samples):
    """A WAV file of `samples`: 24 kHz, one channel, 16-bit signed little-endian PCM."""
    data = struct.pack(f"<{len(samples)}h", *samples)
    fmt = struct.pack("<HHIIHH", 1, 1, RATE, RATE * 2, 2, 16)
    body = b"WAVE" + b"fmt " + struct.pack("<I", len(fmt)) + fmt + b"data" + struct.pack("<I", len(data)) + data
    return b"RIFF" + struct.pack("<I", len(body)) + body


# ── The sounds ───────────────────────────────────────────────────────────────────────────────────

MS = 0.001

SOUNDS = {
    # The fight, and the game over.
    "sword": sweep(880, 440, 80 * MS),
    "hit": noise(60 * MS),
    "enemy-died": notes([660, 494, 330], 40 * MS),
    "hurt": tone(220, 150 * MS),
    "died": notes([523, 440, 349, 262], 150 * MS),
    "pickup": notes([784, 1047], 50 * MS, wave="triangle"),
    # Every menu.
    "menu-up": notes([523, 659], 30 * MS),
    "menu-down": notes([659, 523], 30 * MS),
    "menu-left": tone(659, 30 * MS),
    "menu-right": tone(784, 30 * MS),
    "menu-stopped": tone(110, 50 * MS),
    "menu-chosen": notes([784, 1047], 50 * MS),
    "menu-refused": tone(147, 100 * MS),
    "menu-opened": sweep(440, 880, 100 * MS),
    "menu-cancelled": sweep(880, 440, 100 * MS),
    "menu-closed": tone(440, 20 * MS),
    # The items with sounds of their own: CONTINUE's arrival, START's choice, and TITLE's choice.
    "menu-dull": tone(196, 60 * MS, wave="triangle"),
    "start": notes([523, 659, 784, 1047], 80 * MS),
    "to-title": notes([659, 440], 80 * MS),
    # The message box.
    "message-opened": sweep(330, 660, 80 * MS),
    "message-typed": tone(1047, 15 * MS),
    "message-shown": tone(880, 30 * MS),
    "message-turned": notes([660, 880], 40 * MS),
    "message-closing": sweep(660, 330, 80 * MS),
}

# ── Output ───────────────────────────────────────────────────────────────────────────────────────


def files():
    """Every file the script writes, by path under assets/."""
    return {f"audio/sfx/{name}.wav": wav_bytes(samples) for name, samples in SOUNDS.items()}


def write(name, data, check, differing):
    """Writes `data` to assets/`name`, or with `check` adds `name` to `differing` when the file holds
    other bytes."""
    path = ASSET_DIR / name
    if check:
        if not path.is_file() or path.read_bytes() != data:
            differing.append(name)
    else:
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(data)


def main(argv):
    check = "--check" in argv[1:]
    differing = []
    for name, data in files().items():
        write(name, data, check, differing)
    if differing:
        print("differs from what tools/placeholder_audio.py writes: " + ", ".join(differing))
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
