#!/usr/bin/env python3
"""Sounds of the Éléments mode: flame roar, fireball, lightning, ice shard, enemy cast.
Original synthesis, mono 16 bits 48 kHz, fixed seeds."""
import wave
from pathlib import Path
import numpy as np
from scipy.signal import lfilter, butter

RATE = 48000
BANK = Path(__file__).resolve().parents[2] / 'assets/sound/bank'


def band(x, lo=None, hi=None, order=2):
    if hi:
        b, a = butter(order, min(hi, RATE / 2 - 100) / (RATE / 2)); x = lfilter(b, a, x)
    if lo:
        b, a = butter(order, lo / (RATE / 2), 'high'); x = lfilter(b, a, x)
    return x


def env(n, attack, release, shape=2.0):
    t = np.arange(n) / RATE
    return np.clip(t / attack, 0, 1) * np.clip((n / RATE - t) / release, 0, 1) ** shape


def write(name, take, x, peak=.88):
    fade = 480
    x = x.copy(); x[-fade:] *= np.linspace(1, 0, fade)
    x = x / (np.max(np.abs(x)) or 1) * peak
    with wave.open(str(BANK / f'{name}_{take}.wav'), 'wb') as w:
        w.setnchannels(1); w.setsampwidth(2); w.setframerate(RATE)
        w.writeframes((x * 32767).astype('<i2').tobytes())


def flame(seed):
    rng = np.random.default_rng(seed)
    n = int(.9 * RATE); t = np.arange(n) / RATE
    roar = band(rng.standard_normal(n), 80, 1400) * (1 + .4 * band(rng.standard_normal(n), None, 12, 1) * 20)
    hiss = band(rng.standard_normal(n), 2500, 9000) * .35
    crackle = np.zeros(n)
    for _ in range(70):
        at = rng.integers(0, n - 200)
        crackle[at:at + 200] += rng.standard_normal(200) * np.exp(-np.arange(200) / 30)
    return (roar + hiss + .5 * band(crackle, 1500, 8000)) * env(n, .05, .3, 1)


def fireball(seed):
    rng = np.random.default_rng(seed)
    n = int(1.1 * RATE); t = np.arange(n) / RATE
    whoosh = band(rng.standard_normal(n), 100, 600 + 3000 * np.exp(-t * 3)[0]) * env(n, .02, .9, 1.5)
    thump = np.sin(2 * np.pi * (90 * np.exp(-t * 4) + 40) * t) * np.exp(-t * 5)
    tail = np.zeros(n); f = flame(seed + 9); tail[:len(f)] = f
    return whoosh + .8 * thump + .5 * tail * np.exp(-t * 3)


def zap(seed):
    rng = np.random.default_rng(seed)
    n = int(1.4 * RATE); t = np.arange(n) / RATE
    crack = band(rng.standard_normal(n), 800, 12000) * np.exp(-t * 45)
    buzz = np.sign(np.sin(2 * np.pi * (180 + 60 * seed % 3) * t)) * np.exp(-t * 12) * .3
    tear = band(rng.standard_normal(n), 3000, 11000) * (np.random.default_rng(seed).random(n) > .97) * np.exp(-t * 8)
    roll = band(rng.standard_normal(n), 30, 300) * np.exp(-((t - .35) / .35) ** 2) * .9
    return crack * 1.3 + band(buzz, None, 5000) + tear + roll


def ice(seed):
    rng = np.random.default_rng(seed)
    n = int(.7 * RATE); t = np.arange(n) / RATE
    air = band(rng.standard_normal(n), 1500, 9000) * env(n, .01, .4, 2) * .6
    chime = sum(np.sin(2 * np.pi * f * t) * np.exp(-t * d) for f, d in ((2637, 9), (3520, 11), (4186, 14), (5274, 18))) * .25
    crunch = band(rng.standard_normal(n), 2000, 8000) * np.exp(-t * 30)
    return air + chime + crunch


def cast(seed):
    rng = np.random.default_rng(seed)
    n = int(.5 * RATE); t = np.arange(n) / RATE
    pop = np.sin(2 * np.pi * (140 * np.exp(-t * 10) + 60) * t) * np.exp(-t * 14)
    swish = band(rng.standard_normal(n), 400, 5000) * np.exp(-t * 9)
    return pop + .7 * swish


if __name__ == '__main__':
    for name, make, takes in (('flame', flame, 2), ('fireball', fireball, 2), ('zap', zap, 3), ('ice', ice, 2), ('cast', cast, 3)):
        for k in range(takes):
            write(name, k, make(k + 31))
    print('elements: flame 2, fireball 2, zap 3, ice 2, cast 3')
