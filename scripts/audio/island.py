#!/usr/bin/env python3
"""Île de Meridian: the surf bed (waves on the beach, wind in the pines) and gull calls.
Original synthesis, mono 16 bits 48 kHz, fixed seeds. The bed loops seamlessly."""
import sys
from pathlib import Path
import numpy as np
sys.path.insert(0, str(Path(__file__).resolve().parent))
from elements import RATE, band, env, write


def surf(seed, seconds=24.):
    rng = np.random.default_rng(seed)
    n = int(seconds * RATE); t = np.arange(n) / RATE
    x = np.zeros(n)
    # Breakers: a swell rises, crashes (bright), then the wash drains back over sand.
    at = 0.
    while at < seconds:
        period = rng.uniform(6.5, 9.5)
        L = int(period * RATE)
        i0 = int(at * RATE)
        seg = np.arange(L) / RATE
        crash = np.exp(-((seg - 1.6) / .55) ** 2)
        wash = np.clip((seg - 1.8) / 4.5, 0, 1) * np.exp(-np.clip(seg - 1.8, 0, None) / 2.4)
        rise = np.clip(seg / 1.6, 0, 1) ** 2 * (seg < 1.6)
        noise = rng.standard_normal(L)
        body = band(noise, 120, 900) * (1.1 * crash + .35 * rise)
        hiss = band(noise, 1500, 7000) * (.7 * crash + .45 * wash)
        idx = (i0 + np.arange(L)) % n
        x[idx] += body + hiss
        at += period
    # Wind in the trees, slowly breathing, always under the waves.
    wind = band(rng.standard_normal(n), 250, 1800) * (.18 + .1 * np.sin(2 * np.pi * t / seconds * 3 + 1))
    x += wind
    # Seamless loop: cross-fade the last second into the first.
    f = RATE
    ramp = np.linspace(0, 1, f)
    x[:f] = x[:f] * ramp + x[-f:] * (1 - ramp)
    return x[:-f]


def gull(seed):
    # Two or three falling cries, nasal, with a little vibrato.
    rng = np.random.default_rng(seed)
    out = []
    for k in range(2 + seed % 2):
        n = int(rng.uniform(.28, .4) * RATE); t = np.arange(n) / RATE
        f0 = rng.uniform(1900, 2300)
        f = f0 * (1 - .35 * t / t[-1]) * (1 + .02 * np.sin(2 * np.pi * 28 * t))
        ph = 2 * np.pi * np.cumsum(f) / RATE
        voice = np.sin(ph) + .5 * np.sin(2 * ph) + .25 * np.sin(3 * ph)
        voice = band(voice * env(n, .02, .12, 1.2), 900, 6000)
        out.append(voice)
        out.append(np.zeros(int(rng.uniform(.06, .14) * RATE)))
    return np.concatenate(out)


if __name__ == '__main__':
    write('surf', 0, surf(61), .7)
    for k in range(3):write('gull', k, gull(71 + k), .6)
    print('island: surf 1, gull 3')
