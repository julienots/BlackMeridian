#!/usr/bin/env python3
"""Fire support: the whistle of an incoming mortar shell and the radio call that orders it.
Original synthesis, mono 16 bits 48 kHz, fixed seeds."""
import sys
from pathlib import Path
import numpy as np
sys.path.insert(0, str(Path(__file__).resolve().parent))
from elements import RATE, band, env, write


def whistle(seed):
    # A falling shell: a pure tone that slides down as it nears, airy rush underneath,
    # a slow wobble from the fins.
    rng = np.random.default_rng(seed)
    n = int(1.25 * RATE); t = np.arange(n) / RATE
    f = 1900 * (1 - .55 * (t / t[-1]) ** 1.6) * (1 + .006 * np.sin(2 * np.pi * (7 + seed) * t))
    tone = np.sin(2 * np.pi * np.cumsum(f) / RATE)
    tone += .25 * np.sin(4 * np.pi * np.cumsum(f) / RATE)
    rush = band(rng.standard_normal(n), 600, 5000) * .35
    grow = (t / t[-1]) ** 1.8
    return (tone * .8 + rush) * (.08 + .92 * grow) * env(n, .2, .015, 1)


def radio(seed):
    # Squelch, two short tones, a burst of static.
    rng = np.random.default_rng(seed)
    n = int(.62 * RATE); t = np.arange(n) / RATE
    x = band(rng.standard_normal(n), 900, 3200) * .45 * ((t < .07) | (t > .5))
    for at, f in ((.1, 1180 + 40 * seed), (.27, 1480)):
        on = (t > at) & (t < at + .12)
        x += np.sin(2 * np.pi * f * t) * on * .7
    return band(np.tanh(x * 2.2), 300, 3400) * env(n, .005, .06, 1)


if __name__ == '__main__':
    for name, make, takes in (('whistle', whistle, 2), ('radio', radio, 2)):
        for k in range(takes):
            write(name, k, make(k + 51))
    print('support: whistle 2, radio 2')
