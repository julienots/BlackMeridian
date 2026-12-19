#!/usr/bin/env python3
"""Original synthesized cues for the Pouvoirs mode, written next to the foley bank.

Each event gets two takes. Mono, 16 bits, 48 kHz. Re-running overwrites only these
files: foley.py does not touch them.
"""
import wave
from pathlib import Path
import numpy as np

RATE = 48000
OUT = Path(__file__).resolve().parents[2] / 'assets/sound/bank'


def t(seconds):
    return np.arange(int(seconds * RATE)) / RATE


def lowpass(x, cutoff):
    """One-pole low-pass, cutoff may be an array (Hz)."""
    cutoff = np.broadcast_to(np.asarray(cutoff, dtype=float), x.shape)
    a = 1 - np.exp(-2 * np.pi * cutoff / RATE)
    y = np.empty_like(x)
    acc = 0.0
    for i in range(len(x)):
        acc += a[i] * (x[i] - acc)
        y[i] = acc
    return y


def highpass(x, cutoff):
    return x - lowpass(x, cutoff)


def envelope(n, attack, release, shape=3.0):
    k = np.arange(n) / RATE
    up = np.clip(k / max(attack, 1e-4), 0, 1)
    down = np.clip(1 - (k - attack) / max(release, 1e-4), 0, 1) ** shape
    return np.where(k < attack, up, down)


def reverb(x, size=0.11, decay=0.45, taps=7, seed=0):
    rng = np.random.default_rng(seed)
    y = x.copy()
    pad = np.zeros(int(RATE * size * taps * 1.3) + 1)
    y = np.concatenate([y, pad])
    for k in range(1, taps + 1):
        d = int(RATE * size * k * (0.8 + 0.4 * rng.random()))
        g = decay ** k
        y[d:d + len(x)] += g * lowpass(x, 5000 / k)
    return y


def finish(x, peak=0.89):
    x = x - np.mean(x[: min(len(x), 64)])
    fade = min(len(x), 480)
    x[-fade:] *= np.linspace(1, 0, fade)
    m = np.max(np.abs(x)) or 1
    return (x / m * peak * 32767).astype('<i2')


def write(name, take, data):
    with wave.open(str(OUT / f'{name}_{take}.wav'), 'wb') as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(RATE)
        w.writeframes(data.tobytes())


def dash(seed):
    rng = np.random.default_rng(seed)
    k = t(0.55)
    noise = rng.standard_normal(len(k))
    sweep = 400 + 5200 * np.exp(-((k - 0.09) / 0.07) ** 2)
    air = lowpass(highpass(noise, 220), sweep) * envelope(len(k), 0.05, 0.45, 2.2)
    thump = np.sin(2 * np.pi * (70 - 30 * k) * k) * envelope(len(k), 0.004, 0.14, 4)
    cloth = highpass(rng.standard_normal(len(k)), 1800) * envelope(len(k), 0.002, 0.05, 5) * 0.25
    return finish(air * 1.2 + thump * 0.7 + cloth)


def slam(seed):
    rng = np.random.default_rng(seed)
    k = t(2.2)
    boom = np.sin(2 * np.pi * (52 * np.exp(-k * 1.3) + 26) * k) * envelope(len(k), 0.003, 1.4, 3)
    crack = lowpass(rng.standard_normal(len(k)), 3500) * envelope(len(k), 0.001, 0.09, 4)
    debris = lowpass(highpass(rng.standard_normal(len(k)), 600), 2400)
    grit = np.zeros(len(k))
    for _ in range(46):
        at = int(RATE * (0.05 + 0.9 * rng.random() ** 1.6))
        n = int(RATE * 0.012)
        if at + n < len(k):
            grit[at:at + n] += debris[at:at + n] * np.hanning(n) * (1.2 - at / len(k))
    dust = lowpass(rng.standard_normal(len(k)), 900) * envelope(len(k), 0.06, 1.6, 2) * 0.5
    x = boom * 1.4 + crack * 0.9 + grit * 0.6 + dust
    return finish(reverb(x, 0.09, 0.38, seed=seed)[: int(RATE * 2.4)])


def warp(seed):
    rng = np.random.default_rng(seed)
    k = t(2.0)
    # A deep fall in pitch with a reversed swell, the world dragging to a crawl.
    f = 180 * np.exp(-k * 1.6) + 38
    phase = 2 * np.pi * np.cumsum(f) / RATE
    tone = (np.sin(phase) + 0.35 * np.sin(2.01 * phase) + 0.18 * np.sin(3.03 * phase))
    swell = lowpass(rng.standard_normal(len(k)), 300 + 2600 * np.exp(-k * 2.5))
    env = envelope(len(k), 0.12, 1.85, 1.8)
    beat = np.sin(2 * np.pi * 47 * k) * (np.exp(-((k % 0.75) / 0.05)) + 0.7 * np.exp(-(((k - 0.22) % 0.75) / 0.05)))
    x = (tone * 0.8 + swell * 0.9) * env + beat * 0.55 * np.clip(1 - k / 2, 0, 1)
    return finish(reverb(x, 0.13, 0.5, seed=seed)[: int(RATE * 2.3)])


def thermal(seed):
    rng = np.random.default_rng(seed)
    k = t(1.6)
    # Sonar-like sweep then a soft electric settle.
    chirp = np.sin(2 * np.pi * (900 * k + 1100 * k * k)) * envelope(len(k), 0.01, 0.35, 2)
    ping = np.sin(2 * np.pi * 1760 * k) * np.exp(-k * 6) * (k > 0.32)
    hum = np.sin(2 * np.pi * 120 * k) * 0.25 * envelope(len(k), 0.3, 1.2, 1)
    fizz = highpass(rng.standard_normal(len(k)), 4000) * 0.06 * envelope(len(k), 0.25, 1.2, 2)
    x = chirp * 0.6 + np.roll(ping, int(0.32 * RATE) * 0) * 0.7 + hum + fizz
    return finish(reverb(x, 0.07, 0.42, seed=seed)[: int(RATE * 1.8)])


def shield(seed):
    rng = np.random.default_rng(seed)
    k = t(1.3)
    f = 80 + 140 * np.clip(k / 0.35, 0, 1)
    phase = 2 * np.pi * np.cumsum(f) / RATE
    buzz = np.sign(np.sin(phase)) * 0.3 + np.sin(phase * 2)
    buzz = lowpass(buzz, 1800) * envelope(len(k), 0.2, 1.0, 1.6)
    crackle = highpass(rng.standard_normal(len(k)), 2500) * (rng.random(len(k)) > 0.994) * 2
    shimmer = np.sin(2 * np.pi * 2400 * k + 3 * np.sin(2 * np.pi * 7 * k)) * 0.12 * envelope(len(k), 0.25, 1.0, 2)
    return finish(buzz + lowpass(crackle, 6000) * 0.4 + shimmer)


def thrust(seed):
    rng = np.random.default_rng(seed)
    k = t(0.7)
    hiss = lowpass(highpass(rng.standard_normal(len(k)), 300), 1800 + 2500 * np.exp(-k * 8))
    pop = np.sin(2 * np.pi * (110 - 60 * k) * k) * envelope(len(k), 0.002, 0.12, 4)
    x = hiss * envelope(len(k), 0.01, 0.55, 2.5) + pop * 0.8
    return finish(x)


def ready(seed):
    k = t(0.5)
    base = 660 if seed % 2 else 740
    x = (np.sin(2 * np.pi * base * k) + 0.5 * np.sin(2 * np.pi * base * 1.5 * k)) * np.exp(-k * 9)
    x += 0.6 * np.sin(2 * np.pi * base * 2 * k) * np.exp(-np.clip(k - 0.07, 0, None) * 11) * (k > 0.07)
    return finish(x, 0.6)


if __name__ == '__main__':
    OUT.mkdir(parents=True, exist_ok=True)
    for name, make in (('dash', dash), ('slam', slam), ('warp', warp), ('thermal', thermal),
                       ('shield', shield), ('thrust', thrust), ('ready', ready)):
        for take in range(2):
            write(name, take, make(take + 11))
    print('powers: 14 takes in', OUT)
