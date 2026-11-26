#!/usr/bin/env python3
"""Checks the generated WAV files: format, length, loudness, and that the loops are seamless.

Run from the project root:   python tools/check_sounds.py
Exit code 0 = everything is fine.
"""
import os
import struct
import sys
import wave

SOUNDS = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "assets", "sounds")

# name: (seconds, is_loop)
EXPECTED = {
    "ambient.wav": (4.0, True),
    "laser_hum.wav": (2.0, True),
    "mirror_click.wav": (0.05, False),
    "door_slide.wav": (1.8, False),
    "success_chime.wav": (1.2, False),
    "slide.wav": (0.18, False),
    "terminal_open.wav": (0.14, False),
    "terminal_wrong.wav": (0.30, False),
    "power_up.wav": (0.9, False),
}

problems = 0


def fail(message):
    global problems
    problems += 1
    print("  PROBLEM:", message)


for name, (seconds, is_loop) in EXPECTED.items():
    path = os.path.join(SOUNDS, name)
    print(name)
    if not os.path.exists(path):
        fail("file is missing")
        continue
    with wave.open(path, "rb") as w:
        rate, width, channels, frames = w.getframerate(), w.getsampwidth(), w.getnchannels(), w.getnframes()
        raw = w.readframes(frames)
    samples = struct.unpack("<%dh" % frames, raw)
    peak = max(abs(s) for s in samples) / 32767.0
    print("  %d Hz, %d channel(s), %d bit, %.3f s, peak %.2f" % (rate, channels, width * 8, frames / rate, peak))

    if (rate, width, channels) != (22050, 2, 1):
        fail("expected 22050 Hz, mono, 16 bit")
    if abs(frames / rate - seconds) > 0.002:
        fail("expected a length of %.3f s" % seconds)
    if peak > 0.95:
        fail("too loud (peak %.2f): it may clip" % peak)
    if peak < 0.2:
        fail("very quiet (peak %.2f)" % peak)

    if is_loop:
        # Seamless loop: the step from the last sample to the first must be no bigger than
        # a normal step between neighbouring samples inside the sound.
        steps = [abs(samples[i + 1] - samples[i]) for i in range(len(samples) - 1)]
        biggest_inside = max(steps)
        join = abs(samples[0] - samples[-1])
        print("  loop join step %d, biggest normal step %d" % (join, biggest_inside))
        if join > biggest_inside:
            fail("the loop would click where it repeats")
    else:
        # One-shots must start and end quietly, otherwise they click.
        end_level = abs(samples[-1]) / 32767.0
        print("  last sample level %.4f" % end_level)
        if end_level > 0.02:
            fail("does not fade out at the end (it would click)")

print("OK: all sounds are fine" if problems == 0 else "%d problem(s) found" % problems)
sys.exit(0 if problems == 0 else 1)
