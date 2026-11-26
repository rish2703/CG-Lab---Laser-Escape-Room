#!/usr/bin/env python3
"""Generates the game's sound effects as WAV files (standard library only).

Run from the project root:   python tools/gen_sounds.py
Output: assets/sounds/*.wav   (22,050 Hz, mono, 16-bit)

  ambient.wav        4.0 s  seamless loop  low hum of the lab (55 / 110 / 165 Hz)
  laser_hum.wav      2.0 s  seamless loop  electric hum (220 / 330 / 440 Hz) with a slow wobble
  mirror_click.wav   0.05 s one-shot       short noise click
  door_slide.wav     1.8 s  one-shot       rumble and filtered noise, fades in and out
  success_chime.wav  1.2 s  one-shot       C5, E5, G5 arpeggio with decay
  slide.wav          0.18 s one-shot       a mirror gliding one step along its rail (Level 2)
  terminal_open.wav  0.14 s one-shot       two quick blips when the terminal opens
  terminal_wrong.wav 0.30 s one-shot       low buzzer for a wrong answer
  power_up.wav       0.9 s  one-shot       rising sweep and a crackle: the laser powers on

SEAMLESS LOOPS: a loop sounds clean when the last sample flows into the first one.
Every sine used in a loop has a WHOLE number of cycles in the loop length
(for example 55 Hz x 4 s = 220 cycles), and so does every slow wobble, so the
waveform at the end is exactly the waveform at the start.
"""
import math
import os
import random
import struct
import wave

RATE = 22050                                   # samples per second
OUT_DIR = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "assets", "sounds")


def count(seconds):
    """Number of samples in the given time."""
    return int(round(RATE * seconds))


def sine(freq, t):
    return math.sin(2.0 * math.pi * freq * t)


def normalise(samples, peak):
    """Scales the sound so its loudest sample is `peak` (0..1)."""
    loudest = max(abs(s) for s in samples) or 1.0
    return [s * peak / loudest for s in samples]


def write_wav(name, samples):
    os.makedirs(OUT_DIR, exist_ok=True)
    path = os.path.join(OUT_DIR, name)
    with wave.open(path, "wb") as w:
        w.setnchannels(1)                      # mono
        w.setsampwidth(2)                      # 16 bit
        w.setframerate(RATE)
        frames = b"".join(struct.pack("<h", int(max(-1.0, min(1.0, s)) * 32767)) for s in samples)
        w.writeframes(frames)
    print("wrote %-18s %5.2f s  %6d bytes" % (name, len(samples) / RATE, os.path.getsize(path)))


def ambient():
    # 4 s loop. 55 Hz x 4 s = 220 cycles, 110 Hz = 440, 165 Hz = 660, slow swell = 1 cycle: all whole.
    n = count(4.0)
    out = []
    for i in range(n):
        t = i / RATE
        swell = 0.85 + 0.15 * sine(1.0 / 4.0, t)                   # very slow breathing, one cycle per loop
        out.append(swell * (0.22 * sine(55, t) + 0.12 * sine(110, t) + 0.04 * sine(165, t)))
    return normalise(out, 0.5)


def laser_hum():
    # 2 s loop. 220 Hz x 2 s = 440 cycles, 330 -> 660, 440 -> 880, wobble 4 Hz x 2 s = 8 cycles.
    n = count(2.0)
    out = []
    for i in range(n):
        t = i / RATE
        wobble = 0.85 + 0.15 * sine(4.0, t)
        out.append(wobble * (0.20 * sine(220, t) + 0.14 * sine(330, t) + 0.05 * sine(440, t)))
    return normalise(out, 0.5)


def mirror_click():
    # 0.05 s: a burst of noise plus a short high tone, dying away very quickly.
    rng = random.Random(1)                     # fixed seed: the same file every time
    n = count(0.05)
    out = []
    for i in range(n):
        t = i / RATE
        envelope = math.exp(-t / 0.007)        # drops to ~0 well before the end: no click at the end
        out.append(envelope * (0.7 * (rng.random() * 2.0 - 1.0) + 0.4 * sine(1800, t)))
    return normalise(out, 0.7)


def door_slide():
    # 1.8 s: low rumble plus noise run through a simple low-pass filter, faded in and out.
    rng = random.Random(2)
    n = count(1.8)
    out = []
    low = 0.0
    for i in range(n):
        t = i / RATE
        low += 0.15 * ((rng.random() * 2.0 - 1.0) - low)           # one-pole low-pass of white noise
        fade_in = min(1.0, t / 0.3)
        fade_out = min(1.0, (1.8 - t) / 0.5)
        out.append(fade_in * fade_out * (0.9 * low + 0.15 * sine(70, t)))
    return normalise(out, 0.6)


def success_chime():
    # 1.2 s: three notes (C5, E5, G5) one after another, each with a quick attack and a decay.
    notes = [(523.25, 0.00), (659.25, 0.15), (783.99, 0.30)]
    n = count(1.2)
    out = []
    for i in range(n):
        t = i / RATE
        s = 0.0
        for freq, start in notes:
            tt = t - start
            if tt < 0.0:
                continue
            envelope = min(1.0, tt / 0.005) * math.exp(-tt / 0.35)
            s += envelope * (sine(freq, tt) + 0.3 * sine(2.0 * freq, tt))
        end_fade = min(1.0, (1.2 - t) / 0.1)                      # 0.1 s fade at the very end: no click
        out.append(s * end_fade)
    return normalise(out, 0.7)


def slide():
    # 0.18 s: a short low rumble (filtered noise + 90 Hz) that fades in and out: a carriage rolling one step.
    rng = random.Random(3)
    n = count(0.18)
    out = []
    low = 0.0
    for i in range(n):
        t = i / RATE
        low += 0.12 * ((rng.random() * 2.0 - 1.0) - low)
        env = min(1.0, t / 0.02) * min(1.0, (0.18 - t) / 0.05)
        out.append(env * (0.9 * low + 0.25 * sine(90, t)))
    return normalise(out, 0.5)


def terminal_open():
    # 0.14 s: two short blips (880 Hz then 1320 Hz), each with a quick attack and decay.
    n = count(0.14)
    out = []
    for i in range(n):
        t = i / RATE
        s = 0.0
        for freq, start in ((880.0, 0.0), (1320.0, 0.06)):
            tt = t - start
            if tt >= 0.0:
                s += min(1.0, tt / 0.004) * math.exp(-tt / 0.025) * sine(freq, tt)
        out.append(s * min(1.0, (0.14 - t) / 0.02))
    return normalise(out, 0.5)


def terminal_wrong():
    # 0.30 s: a low buzzer (140 Hz with strong odd harmonics, like a square wave) that fades away.
    n = count(0.30)
    out = []
    for i in range(n):
        t = i / RATE
        tone = sine(140, t) + 0.5 * sine(420, t) + 0.3 * sine(700, t)
        env = min(1.0, t / 0.01) * math.exp(-t / 0.18) * min(1.0, (0.30 - t) / 0.05)
        out.append(env * tone)
    return normalise(out, 0.55)


def power_up():
    # 0.9 s: a sine that sweeps upwards from 200 Hz to 900 Hz, then a short electric crackle at the end.
    rng = random.Random(4)
    n = count(0.9)
    out = []
    phase = 0.0
    for i in range(n):
        t = i / RATE
        freq = 200.0 + 700.0 * (t / 0.9) ** 2                    # accelerating sweep
        phase += 2.0 * math.pi * freq / RATE                      # integrate the frequency to get a clean phase
        env = min(1.0, t / 0.03) * min(1.0, (0.9 - t) / 0.15)
        tone = math.sin(phase) + 0.3 * math.sin(2.0 * phase)
        crackle = 0.0
        if t > 0.62 and rng.random() < 0.06:                      # random clicks late in the sound
            crackle = (rng.random() * 2.0 - 1.0) * 1.5
        out.append(env * tone + crackle * min(1.0, (0.9 - t) / 0.1))
    return normalise(out, 0.6)


if __name__ == "__main__":
    write_wav("ambient.wav", ambient())
    write_wav("laser_hum.wav", laser_hum())
    write_wav("mirror_click.wav", mirror_click())
    write_wav("door_slide.wav", door_slide())
    write_wav("success_chime.wav", success_chime())
    write_wav("slide.wav", slide())
    write_wav("terminal_open.wav", terminal_open())
    write_wav("terminal_wrong.wav", terminal_wrong())
    write_wav("power_up.wav", power_up())
