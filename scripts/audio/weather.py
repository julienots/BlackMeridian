#!/usr/bin/env python3
"""Rain bed for the Vieux Port (seamless 20 s loop at 24 kHz) and two takes of a
winded breath after a long sprint (48 kHz). Original synthesis, fixed seeds."""
import wave
from pathlib import Path
import numpy as np
from scipy.signal import lfilter, butter

BANK = Path(__file__).resolve().parents[2] / 'assets/sound/bank'


def filt(x, rate, lo=None, hi=None, order=2):
    if hi:
        b, a = butter(order, hi / (rate / 2))
        x = lfilter(b, a, x)
    if lo:
        b, a = butter(order, lo / (rate / 2), 'high')
        x = lfilter(b, a, x)
    return x


def write(name, take, x, rate, peak):
    x = x / (np.max(np.abs(x)) or 1) * peak
    with wave.open(str(BANK / f'{name}_{take}.wav'), 'wb') as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(rate)
        w.writeframes((x * 32767).astype('<i2').tobytes())


def rain():
    rate, seconds = 24000, 20
    n = rate * seconds
    rng = np.random.default_rng(5150)
    # Render three loops and keep the middle one so filters and drops wrap cleanly.
    total = 3 * n
    hiss = filt(rng.standard_normal(total), rate, 400, 7000) * .5
    body = filt(rng.standard_normal(total), rate, 120, 900) * .35
    swell = 1 + .18 * np.sin(2 * np.pi * np.arange(total) / n * 3) + .1 * np.sin(2 * np.pi * np.arange(total) / n * 7)
    drops = np.zeros(total)
    for _ in range(9000):
        at = rng.integers(0, total - 400)
        f = rng.uniform(1800, 5200)
        k = np.arange(300) / rate
        drops[at:at + 300] += np.sin(2 * np.pi * f * k) * np.exp(-k * rng.uniform(150, 400)) * rng.uniform(.05, .3)
    gutter = np.zeros(total)
    for _ in range(500):
        at = rng.integers(0, total - 2400)
        k = np.arange(2400) / rate
        gutter[at:at + 2400] += np.sin(2 * np.pi * rng.uniform(300, 700) * k * (1 + 2 * k)) * np.exp(-k * 18) * .25
    x = (hiss + body) * swell + drops + filt(gutter, rate, 200, 2500)
    write('rain', 0, x[n:2 * n], rate, .7)


def breath():
    rate = 48000
    for take in range(2):
        rng = np.random.default_rng(80 + take)
        n = int(2.4 * rate)
        t = np.arange(n) / rate
        x = np.zeros(n)
        # Two in-out cycles, the out-breath rougher and a little voiced.
        for start, dur, voiced in ((0.0, .45, 0), (.5, .6, 1), (1.2, .4, 0), (1.65, .65, 1)):
            a, b = int(start * rate), int((start + dur) * rate)
            k = np.arange(b - a) / rate
            env = np.sin(np.pi * k / dur) ** 1.5
            air = filt(rng.standard_normal(b - a), rate, 300, 3200 if voiced else 4500) * env
            if voiced:
                air += .12 * np.sin(2 * np.pi * (115 + 20 * take) * k) * env * (1 + .5 * rng.standard_normal(b - a) * .1)
            x[a:b] += air * (1 if voiced else .6)
        write('breath', take, x, rate, .6)


if __name__ == '__main__':
    rain()
    breath()
    print('weather: rain loop, breath x 2')
