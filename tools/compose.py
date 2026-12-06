"""Render the original Moon Door score as a looping 16-bit mono WAV."""

import argparse
from array import array
import math
from pathlib import Path
import sys
import wave

RATE = 24000
BEAT = 0.72
BARS = (
    (45, 52, 60, 64), (41, 48, 57, 64), (43, 50, 59, 62), (40, 47, 55, 62),
    (45, 52, 62, 67), (41, 48, 57, 60), (38, 45, 53, 60), (40, 47, 56, 59),
    (45, 52, 60, 64), (48, 55, 59, 64), (41, 48, 57, 65), (43, 50, 57, 62),
    (38, 45, 57, 60), (41, 48, 57, 64), (40, 47, 56, 62), (40, 47, 55, 59),
)
LENGTH = round(len(BARS) * 4 * BEAT * RATE)


def compose():
    track = [0.0] * LENGTH

    def note(start, pitch, beats, gain, bell):
        origin = round(start * BEAT * RATE)
        hz = 440.0 * 2.0 ** ((pitch - 69) / 12.0)
        samples = round(beats * BEAT * RATE)
        step = math.tau * hz / RATE
        for i in range(samples):
            t = i / RATE
            angle = step * i
            end = min(1.0, (samples - i) / (RATE * 0.3))
            if bell:
                envelope = min(1.0, t * 90.0) * math.exp(-2.7 * t) * end
                sample = (math.sin(angle) * 0.67 + math.sin(angle * 2.02) * 0.2 +
                          math.sin(angle * 3.01) * 0.13 * math.exp(-2.0 * t))
            else:
                envelope = min(1.0, t * 1.4) * min(1.0, (samples - i) / (RATE * 1.4))
                sample = (math.sin(angle) * 0.78 + math.sin(angle * 1.003) * 0.12 +
                          math.sin(angle * 2.005) * 0.1)
            track[(origin + i) % LENGTH] += sample * envelope * gain

    for bar, chord in enumerate(BARS):
        for i, pitch in enumerate(chord[:3]):
            note(bar * 4 + i * 0.16, pitch - (12 if i == 0 else 0), 5.0, 0.12 - i * 0.021, False)
        for offset, index in ((0.0, 2), (1.5, 3), (2.5, 1), (3.35, 2)):
            note(bar * 4 + offset, chord[index] + 12, 2.7, 0.13 if offset < 2 else 0.079, True)
        if bar % 4 == 2:
            note(bar * 4 + 0.6, chord[3] + 17, 3.2, 0.058, True)

    echo = round(0.31 * RATE)
    result = array("h", (round(math.tanh(1.12 * sample
                    + track[(i - echo) % LENGTH] * 0.21
                    + track[(i - 2 * echo) % LENGTH] * 0.10) * 26000)
                    for i, sample in enumerate(track)))
    if sys.byteorder != "little":
        result.byteswap()
    return result


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", nargs="?", type=Path,
                        default=Path(__file__).resolve().parents[1] / "assets/moon-door-suite.wav")
    destination = parser.parse_args().output
    with wave.open(str(destination), "wb") as stream:
        stream.setparams((1, 2, RATE, 0, "NONE", "not compressed"))
        stream.writeframes(compose().tobytes())
