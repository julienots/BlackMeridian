#!/usr/bin/env python3
"""Reports for the six 0.4.1 weapons, layered from the project's own shot takes.

Each event gets four takes: resampled layers of the existing shots, a synthesized
pressure thump and mechanical transient. Mono 16 bits at 48 kHz. foley.py does not
touch these files; re-running this script rewrites them identically.
"""
import wave
from pathlib import Path
import numpy as np

RATE = 48000
BANK = Path(__file__).resolve().parents[2] / 'assets/sound/bank'


def load(name):
    with wave.open(str(BANK / name)) as w:
        x = np.frombuffer(w.readframes(w.getnframes()), '<i2').astype(float) / 32768
        if w.getframerate() != RATE:
            x = np.interp(np.arange(0, len(x), w.getframerate() / RATE), np.arange(len(x)), x)
    return x


def resample(x, rate):
    """rate > 1 raises pitch and shortens."""
    return np.interp(np.arange(0, len(x) - 1, rate), np.arange(len(x)), x)


def lowpass(x, cutoff):
    a = 1 - np.exp(-2 * np.pi * cutoff / RATE)
    y = np.empty_like(x)
    acc = 0.0
    for i, v in enumerate(x):
        acc += a * (v - acc)
        y[i] = acc
    return y


def mix(*layers, length):
    out = np.zeros(length)
    for x, gain, at in layers:
        n = min(len(x), length - at)
        if n > 0:
            out[at:at + n] += gain * x[:n]
    return out


def thump(freq, decay, length, seed):
    rng = np.random.default_rng(seed)
    t = np.arange(length) / RATE
    body = np.sin(2 * np.pi * freq * np.exp(-t * 3) * t) * np.exp(-t * decay)
    crack = lowpass(rng.standard_normal(length), 6000) * np.exp(-t * 90)
    return body + .6 * crack


def finish(x, peak=.92):
    fade = min(len(x), 960)
    x = x.copy()
    x[-fade:] *= np.linspace(1, 0, fade)
    x = x / (np.max(np.abs(x)) or 1) * peak
    return (x * 32767).astype('<i2')


def write(name, take, data):
    with wave.open(str(BANK / f'{name}_{take}.wav'), 'wb') as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(RATE)
        w.writeframes(data.tobytes())


def build():
    shots = [[load(f'shot{g}_{k}.wav') for k in range(5)] for g in range(6)]
    recipes = {
        # name: (layers [(source gun, rate, gain, delay ms)], thump hz, decay, length s)
        'shot6': ([(2, .72, 1.0, 0), (4, .66, .55, 2), (3, .8, .35, 0)], 38, 7, 1.1),
        'shot7': ([(2, .96, 1.0, 0), (0, .9, .45, 1)], 62, 14, .7),
        'shot8': ([(4, .9, .9, 0), (0, .82, .6, 1)], 55, 13, .7),
        'shot9': ([(1, 1.18, .9, 0), (0, 1.3, .35, 0)], 95, 24, .45),
        'shot10': ([(2, .86, .85, 0), (3, 1.05, .5, 1)], 48, 10, .8),
        'shot11': ([(3, .6, .7, 0), (4, .5, .5, 6)], 30, 4, 1.3),
    }
    for index, (name, (layers, freq, decay, seconds)) in enumerate(recipes.items()):
        length = int(seconds * RATE)
        for take in range(4):
            parts = []
            for gun, rate, gain, delay in layers:
                source = shots[gun][(take + gun) % 5]
                parts.append((resample(source, rate * (1 + .012 * (take - 1.5))), gain, int(delay * RATE / 1000)))
            parts.append((thump(freq * (1 + .03 * take), decay, length, 100 * index + take), .55, 0))
            if name == 'shot11':
                # Launcher: a hiss that rides the report as the motor burns.
                rng = np.random.default_rng(take + 7)
                t = np.arange(length) / RATE
                hiss = lowpass(rng.standard_normal(length), 2600) * np.exp(-((t - .25) / .35) ** 2)
                parts.append((hiss, .5, 0))
            write(name, take, finish(mix(*parts, length=length)))
    # Explosion: a deep blast, a sharp crack, debris falling back and a long rumble.
    for take in range(3):
        rng = np.random.default_rng(900 + take)
        length = int(2.6 * RATE)
        t = np.arange(length) / RATE
        blast = np.sin(2 * np.pi * (44 + 6 * take) * np.exp(-t * 1.5) * t) * np.exp(-t * 2.2)
        crack = lowpass(rng.standard_normal(length), 7000) * np.exp(-t * 40)
        roar = lowpass(rng.standard_normal(length), 700) * np.exp(-t * 1.4)
        debris = np.zeros(length)
        grit = lowpass(rng.standard_normal(length), 3000)
        for _ in range(60):
            at = int(RATE * (.2 + 1.6 * rng.random() ** 1.5))
            n = int(RATE * .01)
            if at + n < length:
                debris[at:at + n] += grit[at:at + n] * np.hanning(n) * (1.3 - at / length)
        layers = [(blast, 1.2, 0), (crack, .8, 0), (roar, .9, 0), (debris, .45, 0)]
        layers.append((resample(shots[3][take], .45), .5, 0))
        write('boom', take, finish(mix(*layers, length=length)))
    # Flash ringing: a high tone that slowly comes back down with a little beating.
    length = int(3.4 * RATE)
    t = np.arange(length) / RATE
    tone = (np.sin(2 * np.pi * 3520 * t) + .5 * np.sin(2 * np.pi * 3537 * t)) * np.exp(-t * .9)
    write('ring', 0, finish(tone, .7))
    # Pin and spoon: two small metal clicks and a spring.
    for take in range(2):
        rng = np.random.default_rng(70 + take)
        length = int(.35 * RATE)
        t = np.arange(length) / RATE
        click = np.zeros(length)
        for at, f in ((0.0, 4200 + 300 * take), (.11, 3100), (.16, 5200)):
            n = int(at * RATE)
            k = t[: length - n]
            click[n:] += np.sin(2 * np.pi * f * k) * np.exp(-k * 90) * (1 + .3 * rng.standard_normal(len(k)) * np.exp(-k * 200))
        write('pin', take, finish(click, .8))
    print('arsenal: 6 reports x 4 takes, boom x 3, ring, pin x 2')


if __name__ == '__main__':
    build()
