#!/usr/bin/env python3
"""Two original seamless music loops, synthesized: the lobby theme and the match bed.

Mono 16 bits at 24 kHz. Each loop is rendered three times through the reverb and the
middle pass is kept, so the tail of the end flows into the start without a seam.
Notes and chords are written below; nothing is sampled.
"""
import wave
from pathlib import Path
import numpy as np
from scipy.signal import lfilter, butter

RATE = 24000
BANK = Path(__file__).resolve().parents[2] / 'assets/sound/bank'
NOTE = {n: i for i, n in enumerate('C C# D D# E F F# G G# A A# B'.split())}


def hz(name):
    """'D3' -> frequency. Sharps only."""
    pitch, octave = name[:-1], int(name[-1])
    return 440 * 2 ** ((NOTE[pitch] - 9) / 12 + octave - 4)


def lowpass(x, cutoff, order=2):
    b, a = butter(order, cutoff / (RATE / 2))
    return lfilter(b, a, x)


def highpass(x, cutoff, order=2):
    b, a = butter(order, cutoff / (RATE / 2), 'high')
    return lfilter(b, a, x)


def saw(f, t, phase=0.0):
    return 2 * ((f * t + phase) % 1) - 1


def adsr(n, a, d, s, r):
    t = np.arange(n) / RATE
    total = n / RATE
    env = np.where(t < a, t / max(a, 1e-4), 1 - (1 - s) * np.clip((t - a) / max(d, 1e-4), 0, 1))
    return env * np.clip((total - t) / max(r, 1e-4), 0, 1)


def place(buffer, at, sound):
    """Add sound at sample `at`, wrapping around the loop end."""
    n = len(buffer)
    at %= n
    end = min(n, at + len(sound))
    buffer[at:end] += sound[:end - at]
    rest = len(sound) - (end - at)
    while rest > 0:
        k = min(rest, n)
        buffer[:k] += sound[len(sound) - rest:len(sound) - rest + k]
        rest -= k


def pad(chord, seconds, cutoff=900, detune=.004, seed=0):
    rng = np.random.default_rng(seed)
    t = np.arange(int(seconds * RATE)) / RATE
    x = np.zeros_like(t)
    for name in chord:
        f = hz(name)
        for d in (-detune, 0, detune):
            x += saw(f * (1 + d), t, rng.random())
    x = lowpass(x / (3 * len(chord)), cutoff)
    return x * adsr(len(t), 2.2, 1.5, .85, 2.6)


def strings(chord, seconds, seed=0):
    """Bowed ensemble: slow vibrato, breathy bow noise, a gentle swell."""
    rng = np.random.default_rng(seed)
    t = np.arange(int(seconds * RATE)) / RATE
    x = np.zeros_like(t)
    for name in chord:
        f = hz(name)
        for k in range(4):
            vib = 1 + .0035 * np.sin(2 * np.pi * (5.1 + .3 * k) * t + rng.random() * 6)
            phase = np.cumsum(f * vib * (1 + .003 * (k - 1.5))) / RATE
            x += 2 * (phase % 1) - 1
    bow = highpass(rng.standard_normal(len(t)), 2000) * .04
    x = lowpass(x / (4 * len(chord)), 2400) + bow
    swell = np.sin(np.pi * np.clip(t / seconds, 0, 1)) ** 1.4
    return x * swell


def piano(name, seconds=4.0, velocity=1.0):
    t = np.arange(int(seconds * RATE)) / RATE
    f = hz(name)
    x = np.zeros_like(t)
    for k, (gain, decay) in enumerate(((1, 1.6), (.45, 2.4), (.22, 3.4), (.12, 4.6), (.06, 6))):
        x += gain * np.sin(2 * np.pi * f * (k + 1) * (1 + .0007 * k * k) * t) * np.exp(-t * decay)
    hammer = lowpass(np.random.default_rng(int(f)).standard_normal(len(t)), 3000) * np.exp(-t * 60) * .15
    return (x + hammer) * velocity * np.clip(t / .004, 0, 1)


def drum(seconds=1.6, low=58, high=110, gain=1.0, seed=0):
    """Low cinematic tom: pitch drop, skin noise, felt beater."""
    t = np.arange(int(seconds * RATE)) / RATE
    f = low + (high - low) * np.exp(-t * 18)
    body = np.sin(2 * np.pi * np.cumsum(f) / RATE) * np.exp(-t * 3.2)
    skin = lowpass(np.random.default_rng(seed).standard_normal(len(t)), 900) * np.exp(-t * 14) * .4
    return (body + skin) * gain


def pulse(name, seconds=.22, cutoff=1400):
    t = np.arange(int(seconds * RATE)) / RATE
    f = hz(name)
    x = saw(f, t) + .6 * saw(f * 1.005, t, .3)
    return lowpass(x, cutoff) * np.exp(-t * 16) * .5


def metal(seconds=2.5, seed=0):
    rng = np.random.default_rng(seed)
    t = np.arange(int(seconds * RATE)) / RATE
    x = np.zeros_like(t)
    for f in rng.uniform(300, 2400, 7):
        x += np.sin(2 * np.pi * f * t) * np.exp(-t * rng.uniform(1.5, 4))
    return x / 7


def reverb(x, size=1.0, mix=.32):
    """Schroeder hall: four combs into two allpasses."""
    out = np.zeros_like(x)
    for delay, fb in ((1557, .84), (1617, .83), (1491, .85), (1422, .86)):
        d = int(delay * size * RATE / 44100)
        b = np.zeros(d + 1); b[d] = 1
        a = np.zeros(d + 1); a[0] = 1; a[d] = -fb
        out += lfilter(b, a, lowpass(x, 5000, 1))
    out /= 4
    for delay, g in ((225, .5), (556, .5)):
        d = int(delay * size * RATE / 44100)
        b = np.zeros(d + 1); b[0] = -g; b[d] = 1
        a = np.zeros(d + 1); a[0] = 1; a[d] = -g
        out = lfilter(b, a, out)
    return (1 - mix) * x + mix * out


def seamless(loop, size, mix, cut=0):
    tiled = np.tile(loop, 3)
    if cut:
        tiled = highpass(tiled, cut)
    wet = reverb(tiled, size, mix)
    n = len(loop)
    return wet[n:2 * n]


def lobby():
    """Dusk on the quay, D minor, 70 bpm: Dm  Bb  F  C, eight bars each two."""
    bpm = 70
    beat = 60 / bpm
    bar = 4 * beat
    bars = 16
    n = int(round(bars * bar * RATE))
    x = np.zeros(n)
    chords = [('D3', 'A3', 'D4', 'F4'), ('A#2', 'F3', 'A#3', 'D4'), ('F2', 'C3', 'F3', 'A3'), ('C3', 'G3', 'C4', 'E4')]
    for k in range(4):
        start = int(k * 4 * bar * RATE)
        place(x, start, .55 * pad(chords[k], 4 * bar + 3, 800, seed=k))
        place(x, start, .30 * strings(tuple(c[:-1] + str(int(c[-1]) + 1) for c in chords[k][1:]), 4 * bar + 2.5, seed=10 + k))
        root = chords[k][0][:-1] + str(int(chords[k][0][-1]) - 1)
        place(x, start, .45 * lowpass(pad((root,), 4 * bar + 2, 260, .002, seed=20 + k), 200))
    # Heartbeat toms on 1 and the 'and' of 2, a deeper hit every fourth bar.
    for b in range(bars):
        t0 = b * bar
        place(x, int(t0 * RATE), .55 * drum(seed=b))
        place(x, int((t0 + 1.5 * beat) * RATE), .32 * drum(1.2, 64, 120, seed=50 + b))
        if b % 4 == 3:
            place(x, int((t0 + 3 * beat) * RATE), .5 * drum(2.4, 42, 80, seed=90 + b))
    # A sparse piano line over the progression.
    melody = [(0, 'A4'), (1.5, 'F4'), (2, 'D4'), (6, 'E4'), (7.5, 'F4'),
              (16, 'D5'), (17.5, 'A#4'), (18, 'F4'), (22, 'A4'), (23, 'G4'),
              (32, 'C5'), (33.5, 'A4'), (34, 'F4'), (38, 'G4'), (39.5, 'A4'),
              (48, 'E5'), (49.5, 'C5'), (50, 'G4'), (54, 'E4'), (56, 'D4'), (60, 'A3')]
    for at, name in melody:
        place(x, int(at * beat * RATE), .28 * piano(name, 5, .9))
    x = seamless(x, 1.25, .38)
    return x


def match():
    """Low tension bed for combat, E minor, 100 bpm. Quiet, leaves room for steps."""
    bpm = 100
    beat = 60 / bpm
    bar = 4 * beat
    bars = 20
    n = int(round(bars * bar * RATE))
    x = np.zeros(n)
    roots = ['E2', 'E2', 'C2', 'D2', 'E2']
    for k in range(5):
        start = int(k * 4 * bar * RATE)
        r = roots[k]
        fifth = {'E2': 'B2', 'C2': 'G2', 'D2': 'A2'}[r]
        place(x, start, .5 * pad((r, fifth, r[:-1] + '3'), 4 * bar + 3, 420, .003, seed=30 + k))
        place(x, start, .16 * strings((fifth[:-1] + '4', r[:-1] + '5'), 4 * bar + 2, seed=40 + k))
        # Muted ostinato in eighths with an accent pattern that shifts each phrase.
        for s in range(32):
            accent = 1.0 if s % 8 in (0, 3, 6) else .55
            note = r[:-1] + '3' if s % 8 != 6 else fifth[:-1] + '3'
            place(x, int(start + s * beat / 2 * RATE), .3 * accent * pulse(note))
    for b in range(bars):
        if b % 2 == 0:
            place(x, int(b * bar * RATE), .5 * drum(1.8, 46, 96, seed=200 + b))
        if b % 4 == 3:
            place(x, int((b * bar + 2.5 * beat) * RATE), .4 * drum(1.4, 60, 120, seed=300 + b))
            place(x, int((b * bar + 3 * beat) * RATE), .4 * drum(1.4, 52, 110, seed=310 + b))
        if b % 8 == 5:
            place(x, int((b * bar + beat) * RATE), .12 * metal(seed=b))
    x = seamless(x, 1.0, .3, 35)
    return x


def write(name, x, peak=.8):
    x = x / (np.max(np.abs(x)) or 1) * peak
    with wave.open(str(BANK / f'{name}_0.wav'), 'wb') as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(RATE)
        w.writeframes((x * 32767).astype('<i2').tobytes())
    print(name, f'{len(x) / RATE:.1f} s', len(x), 'samples')


if __name__ == '__main__':
    write('music0', lobby())
    write('music1', match())
