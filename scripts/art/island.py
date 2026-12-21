"""Île de Meridian: the Grand Royale island, 576 x 792 m of play area, late afternoon.

A wooded island ringed by beaches and a shallow lagoon. Seven named places with
buildings you can walk into (the town houses from town.py, roofs listed in `roofs`),
dirt roads between them, pine woods, boulders, a farm with fields, a military base,
a lighthouse cape and a quarry. World geometry is model 113, a coarse copy 114 for
mid range and a far copy 119 for the view from the plane; the open sea is model 115.

The coastline is the curve `land(x, z)` below. src/play.cpp (Game::shore) repeats the
same formula to keep the player out of the sea: change both together.
"""
from math import atan2, sqrt, sin, cos, pi
import numpy as np
from random import Random
import geometry as g
import town
from geometry import box, tube, face, quad, CAST, WHITE, RUST, SHUTTER, SAND

GRASS, BEACH, WATER = 17, 18, 19
GRAVEL = 6
TIMBER = 12
HALF, NEAR, FAR = 288, -382, 410
walls = []
roofs = []
places = []        # (name, x, z) for the map and the docs
rnd = Random(5150)


def edge(theta):
    return 1 + .10 * sin(3 * theta + .7) + .07 * sin(5 * theta + 2.1) + .04 * sin(8 * theta + .3)


def reach(x, z):
    """Normalised distance from the centre, and the coast at that bearing."""
    dz = z - 14
    return sqrt((x / 228) ** 2 + (dz / 312) ** 2), edge(atan2(x, dz))


def land(x, z, margin=0.):
    q, e = reach(x, z)
    return q < e - margin


def coast(theta, offset=0.):
    """Point on the coastline at a bearing, pushed offset metres out to sea."""
    e = edge(theta)
    x, z = 228 * e * sin(theta), 14 + 312 * e * cos(theta)
    n = sqrt((x / 228 ** 2) ** 2 + ((z - 14) / 312 ** 2) ** 2) or 1
    return x + offset * (x / 228 ** 2) / n, z + offset * ((z - 14) / 312 ** 2) / n


def noise(x, z):
    return (sin(.031 * x + .7) * cos(.027 * z - .3) + .5 * sin(.083 * x - .061 * z + 1.3)
            + .25 * cos(.19 * x + .23 * z))


# ---------------------------------------------------------------- relief
# Rolling hills between the places: a high ground north-west (Mont du Pic, 24 m), a ridge
# east of the woods, low hills south. Beaches, places and their margins stay flat. The
# grid (4 m, bilinear) is written into field.bin; Arena::height in src reads the same grid.
HSTEP = 4
heights = None


def relief_raw(x, z):
    def bump(cx, cz, sigma, a):
        return a * np.exp(-((x - cx) ** 2 + (z - cz) ** 2) / (2 * sigma * sigma))
    h = (bump(-118, 178, 62, 24) + bump(-60, 230, 45, 10) + bump(196, 78, 50, 15) + bump(210, -10, 40, 8)
         + bump(-182, -60, 55, 13) + bump(70, -138, 46, 9) + bump(-60, -100, 40, 6) + bump(60, 110, 40, 7))
    h += 2.2 * (np.sin(.045 * x + .9) * np.cos(.038 * z - .4) + .6 * np.sin(.09 * x - .07 * z + 2.1))
    return np.maximum(h, 0)


def smooth(a, b, v):
    t = np.clip((v - a) / (b - a), 0, 1)
    return t * t * (3 - 2 * t)


def make_heights():
    global heights
    xs = np.arange(-HALF, HALF + .1, HSTEP)
    zs = np.arange(NEAR, FAR + .1, HSTEP)
    X, Z = np.meshgrid(xs, zs)
    h = relief_raw(X, Z)
    dz = Z - 14
    q = np.sqrt((X / 228) ** 2 + (dz / 312) ** 2)
    th = np.arctan2(X, dz)
    e = 1 + .10 * np.sin(3 * th + .7) + .07 * np.sin(5 * th + 2.1) + .04 * np.sin(8 * th + .3)
    h *= smooth(.93, .78, q / e)
    for name, px, pz, r in places:
        h *= smooth(r + 6, r + 40, np.sqrt((X - px) ** 2 + (Z - pz) ** 2))
    heights = h.astype(np.float32)


def H(x, z):
    """Ground height, bilinear on the 4 m grid (as in Arena::height)."""
    if heights is None:return 0.
    fx = min(max((x + HALF) / HSTEP, 0), heights.shape[1] - 1.001)
    fz = min(max((z - NEAR) / HSTEP, 0), heights.shape[0] - 1.001)
    i, j = int(fz), int(fx)
    a, b = fz - i, fx - j
    return float(heights[i, j] * (1 - a) * (1 - b) + heights[i, j + 1] * (1 - a) * b
                 + heights[i + 1, j] * a * (1 - b) + heights[i + 1, j + 1] * a * b)


def meadow(tri):
    """Ground or tuft triangle (stays in the near copy): hugs the relief within 0.7 m."""
    x = sum(v[0] for v in tri) / 3
    z = sum(v[2] for v in tri) / 3
    return max(v[1] for v in tri) - H(x, z) < .7


def lifted(dy, fn, *args, **kw):
    """Build fn's geometry, then raise every new vertex by dy (things standing on a slope)."""
    before = {k: len(v) for k, v in g.parts.items()}
    fn(*args, **kw)
    if abs(dy) < 1e-4:return
    for k, v in g.parts.items():
        start = before.get(k, 0)
        for i in range(start, len(v)):
            t = v[i]
            v[i] = (t[0], t[1] + dy, *t[2:])


def solid(x, z, w, d, h, c, mat=WHITE, scale=2, bevel=.02):
    walls.append((x, z, w, d, h))
    box(x, h / 2, z, w, h, d, c, mat, scale, bevel)


# ---------------------------------------------------------------- ground, beach, water
roads = []   # polylines, metres


def near_road(x, z, width):
    for line in roads:
        for (x0, z0), (x1, z1) in zip(line, line[1:]):
            dx, dz = x1 - x0, z1 - z0
            t = max(0, min(1, ((x - x0) * dx + (z - z0) * dz) / (dx * dx + dz * dz)))
            if (x - x0 - t * dx) ** 2 + (z - z0 - t * dz) ** 2 < width * width:return True
    return False


SUN = (1.125, .964)        # ground shift per metre of height, away from the sun (geometry.light)
trees = []                 # (x, z, crown radius, crown height) for the shadows
far_ground = []            # 12 m ground for the view from the plane (model 119)
mid_ground = []            # 6 m ground for the coarse copy (model 114)


def shade_maps():
    """1 m masks: cast shadows (soft) and contact darkening at the foot of things."""
    from PIL import Image, ImageDraw, ImageFilter
    W, H = 2 * HALF, FAR - NEAR
    cast = Image.new('L', (W, H), 0)
    foot = Image.new('L', (W, H), 0)
    dc, df = ImageDraw.Draw(cast), ImageDraw.Draw(foot)
    P = lambda x, z: (x + HALF, z - NEAR)
    for x, z, w, d, h in walls:
        if w < .7 and d < .7:continue          # trunks: the crown does the shadow
        corners = [(x - w / 2, z - d / 2), (x + w / 2, z - d / 2), (x + w / 2, z + d / 2), (x - w / 2, z + d / 2)]
        shifted = [(cx - SUN[0] * h, cz - SUN[1] * h) for cx, cz in corners]
        for k in range(4):
            a, b = corners[k], corners[(k + 1) % 4]
            dc.polygon([P(*a), P(*b), P(*shifted[(k + 1) % 4]), P(*shifted[k])], fill=255)
        dc.polygon([P(*c) for c in shifted], fill=255)
        df.polygon([P(*c) for c in corners], fill=255)
    for x, z, r, h in trees:
        cx, cz = x - SUN[0] * h, z - SUN[1] * h
        dc.ellipse([P(cx - r, cz - r * .8), P(cx + r, cz + r * .8)], fill=200)
        dc.line([P(x, z), P(cx, cz)], fill=170, width=1)
        df.ellipse([P(x - 1.2, z - 1.2), P(x + 1.2, z + 1.2)], fill=150)
    # Soft enough to be caught by the 3 m ground vertices without flicker.
    cast = cast.filter(ImageFilter.GaussianBlur(2.1))
    foot = foot.filter(ImageFilter.MaxFilter(5)).filter(ImageFilter.GaussianBlur(2.2))
    return np.asarray(cast, dtype=np.float32) / 255, np.asarray(foot, dtype=np.float32) / 255


def ground():
    """3 m cells shaded by the shadow masks; vertices outside the coast are pulled onto it.
    Grass tufts and a few flowers on the meadow (the coarse copies drop them)."""
    cast, foot = shade_maps()
    def mask(x, z):
        i, j = int(min(max(z - NEAR, 0), FAR - NEAR - 1)), int(min(max(x + HALF, 0), 2 * HALF - 1))
        return cast[i, j], foot[i, j]
    def shaded(c, x, z):
        s, f = mask(x, z)
        k = 1 - .3 * f
        s = min(1, s * 1.35)
        return (c[0] * k * (1 - .56 * s), c[1] * k * (1 - .52 * s), c[2] * k * (1 - .36 * s))
    step = 3
    def snap(x, z):
        q, e = reach(x, z)
        if q <= e:return x, z
        th = atan2(x, z - 14)
        return coast(th)
    def colour(x, z, sand):
        n = noise(x, z)
        if sand:
            wet = max(0, min(1, (reach(x, z)[0] / reach(x, z)[1] - .975) * 40))
            v = 1 + .05 * n
            return (v * (.98 - .3 * wet), v * (.9 - .28 * wet), v * (.74 - .2 * wet))
        dry = max(0, min(1, .5 + .45 * n))
        v = .93 + .07 * sin(.4 * x) * cos(.37 * z)
        return (v * (.56 + .26 * dry), v * (.66 + .07 * dry), v * (.4 + .03 * dry))
    tufts = 0
    for z0 in range(NEAR, FAR, step):
        for x0 in range(-HALF, HALF, step):
            corners = [(x0, z0), (x0 + step, z0), (x0 + step, z0 + step), (x0, z0 + step)]
            inside = [land(x, z) for x, z in corners]
            if not any(inside):continue
            cx, cz = x0 + step / 2, z0 + step / 2
            q, e = reach(cx, cz)
            sand = q > e - .045
            pts = [snap(x, z) for x, z in corners]
            quad(BEACH if sand else GRASS, [(x, H(x, z), z) for x, z in pts], [shaded(colour(x, z, sand), x, z) for x, z in pts],
                 [(x / 7, z / 7) for x, z in pts])
            if sand or not all(inside) or mask(cx, cz)[1] > .2 or near_road(cx, cz, 3.5):continue
            for _ in range(rnd.choice((0, 1, 1, 2))):
                tx, tz = x0 + rnd.uniform(0, step), z0 + rnd.uniform(0, step)
                ty = H(tx, tz) - .02
                base = shaded(colour(tx, tz, False), tx, tz)
                h = rnd.uniform(.3, .62)
                flower = rnd.random() < .06
                for b in range(2):
                    a = rnd.uniform(0, 2 * pi)
                    lean = rnd.uniform(.05, .16)
                    w = .09
                    tip = (tx + lean * cos(a), ty + h * rnd.uniform(.8, 1.1), tz + lean * sin(a))
                    left = (tx + w * cos(a + 1.57), ty, tz + w * sin(a + 1.57))
                    right = (tx - w * cos(a + 1.57), ty, tz - w * sin(a + 1.57))
                    top = (1.25, 1.15, .7) if flower and b == 0 else (base[0] * 1.32, base[1] * 1.3, base[2] * .8)
                    base = (base[0] * .78, base[1] * .8, base[2] * .78)
                    g.parts[g.model, GRASS].extend([(*left, *base, tx / 7, tz / 7), (*right, *base, tx / 7 + .01, tz / 7),
                                                     (*tip, *top, tx / 7, tz / 7 + .02)])
                tufts += 1
    # Coarser grounds: 6 m cells for mid range, 12 m for the view from the plane.
    for size, out in ((6, mid_ground), (12, far_ground)):
        for z0 in range(NEAR, FAR, size):
            for x0 in range(-HALF, HALF, size):
                corners = [(x0, z0), (x0 + size, z0), (x0 + size, z0 + size), (x0, z0 + size)]
                if not any(land(x, z) for x, z in corners):continue
                q, e = reach(x0 + size / 2, z0 + size / 2)
                sand = q > e - .045
                pts = [snap(x, z) for x, z in corners]
                v = [(x, H(x, z), z, *shaded(colour(x, z, sand), x, z), x / 7, z / 7) for x, z in pts]
                out.append((BEACH if sand else GRASS, [v[i] for i in (0, 1, 2, 0, 2, 3)]))
    for line in roads:paint_road(line, shaded)
    print('island ground:', tufts, 'tufts')
    # The lagoon: a shallow band from the shore out to 40 m, turquoise fading to the sea,
    # with a line of foam on the sand.
    n = 420
    for k in range(n):
        a, b = 2 * pi * k / n, 2 * pi * (k + 1) / n
        # The thin sheet of water over wet sand; the moving foam is model 125.
        for (o0, y0, c0), (o1, y1, c1) in (((0, -.04, (.82, 1.0, .98)), (2.2, -.05, (.7, 1.0, 1.0))),
                                         ((2.2, -.08, (.62, 1.02, 1.0)), (16, -.1, (.42, .78, .82))),
                                         ((16, -.1, (.42, .78, .82)), (46, -.12, (.3, .5, .6)))):
            p = [coast(a, o0), coast(b, o0), coast(b, o1), coast(a, o1)]
            quad(WATER, [(p[0][0], y0, p[0][1]), (p[1][0], y0, p[1][1]), (p[2][0], y1, p[2][1]), (p[3][0], y1, p[3][1])],
                 [c0, c0, c1, c1], [(x / 9, z / 9) for x, z in p])


def road(points, width=5.):
    roads.append(points)


def paint_road(points, shaded, width=5.):
    for (x0, z0), (x1, z1) in zip(points, points[1:]):
        dx, dz = x1 - x0, z1 - z0
        L = sqrt(dx * dx + dz * dz)
        nx, nz = -dz / L * width / 2, dx / L * width / 2
        steps = max(1, int(L / 6))
        for k in range(steps):
            a, b = k / steps, (k + 1) / steps
            ax, az, bx, bz = x0 + dx * a, z0 + dz * a, x0 + dx * b, z0 + dz * b
            v = .92 + .06 * noise(ax, az)
            c = shaded((v * .74, v * .66, v * .55), ax, az)
            p = [(ax - nx, .025, az - nz), (bx - nx, .025, bz - nz), (bx + nx, .025, bz + nz), (ax + nx, .025, az + nz)]
            p = [(x, y + H(x, z), z) for x, y, z in p]
            quad(GRAVEL, p, [c] * 4, [(x / 5, z / 5) for x, _, z in p])
            # Grass verges, slightly darker, so the track sinks into the field.
            for s in (-1, 1):
                q = [(ax + s * nx, .02, az + s * nz), (bx + s * nx, .02, bz + s * nz),
                     (bx + s * nx * 1.45, .015, bz + s * nz * 1.45), (ax + s * nx * 1.45, .015, az + s * nz * 1.45)]
                q = [(x, y + H(x, z), z) for x, y, z in q]
                quad(GRASS, q, [shaded((.5, .6, .36), ax, az)] * 2 + [shaded((.62, .74, .42), ax, az)] * 2, [(x / 7, z / 7) for x, _, z in q])


# ---------------------------------------------------------------- vegetation and rocks
def free(x, z, r):
    if not land(x, z, .06):return False
    if near_road(x, z, 4 + r):return False
    for wx, wz, w, d, h in walls:
        if abs(x - wx) < w / 2 + r + 1.5 and abs(z - wz) < d / 2 + r + 1.5:return False
    for name, px, pz, radius in places:
        if (x - px) ** 2 + (z - pz) ** 2 < radius * radius:return False
    return True


def pine(x, z, collide=True):
    h = rnd.uniform(9, 14)
    if collide:walls.append((x, z, .5, .5, 6))
    tube((x, 0, z), (x, h * .9, z), .26, (.36, .26, .18), TIMBER, 6, r2=.08)
    trees.append((x, z, 3.2, h * .55))
    tiers = 4
    for k in range(tiers):
        y0 = h * (.28 + .17 * k)
        r = (3.2 - .62 * k) * rnd.uniform(.85, 1.1)
        top = y0 + h * .3
        green = (rnd.uniform(.16, .22), rnd.uniform(.34, .42) - .02 * k, rnd.uniform(.17, .22))
        seg = 7
        for j in range(seg):
            a, b = 2 * pi * j / seg, 2 * pi * (j + 1) / seg
            p0, p1 = (x + r * cos(a), y0, z + r * sin(a)), (x + r * cos(b), y0 - .5, z + r * sin(b))
            face([p0, p1, (x, top, z), (x, top, z)], green, SAND, 1)


def oak(x, z, collide=True):
    h = rnd.uniform(5, 7.5)
    if collide:walls.append((x, z, .55, .55, 5))
    tube((x, 0, z), (x + rnd.uniform(-.3, .3), h, z), .3, (.33, .26, .2), TIMBER, 6, r2=.16)
    trees.append((x, z, 3.2, h + .4))
    for k in range(3):
        r = rnd.uniform(1.8, 2.7)
        cx, cy, cz = x + rnd.uniform(-1.3, 1.3), h + rnd.uniform(-.3, 1.2), z + rnd.uniform(-1.3, 1.3)
        green = (rnd.uniform(.3, .42), rnd.uniform(.46, .58), rnd.uniform(.18, .26))
        lat, lon = 4, 6
        for i in range(lat):
            for j in range(lon):
                def p(a, b):
                    t, f = pi * a / lat, 2 * pi * b / lon
                    return (cx + r * sin(t) * cos(f), cy + r * .75 * cos(t), cz + r * sin(t) * sin(f))
                face([p(i, j), p(i, j + 1), p(i + 1, j + 1), p(i + 1, j)], tuple(c * (1.08 - .35 * i / lat) for c in green), SAND, 1)


def bush(x, z):
    r = rnd.uniform(.7, 1.3)
    green = (rnd.uniform(.3, .4), rnd.uniform(.45, .55), rnd.uniform(.2, .26))
    for j in range(5):
        a, b = 2 * pi * j / 5, 2 * pi * (j + 1) / 5
        face([(x + r * cos(a), 0, z + r * sin(a)), (x + r * cos(b), 0, z + r * sin(b)), (x, r * 1.1, z), (x, r * 1.1, z)], green, SAND, 1)


def boulder(x, z, size, collide=True):
    """An irregular rock: a squashed octagonal prism with a jittered crown."""
    if collide:walls.append((x, z, size * 1.5, size * 1.5, size * .9))
    grey = rnd.uniform(.62, .78)
    c = (grey, grey * .97, grey * .9)
    n = 7
    rim = [(x + size * rnd.uniform(.8, 1.05) * cos(2 * pi * k / n), z + size * rnd.uniform(.8, 1.05) * sin(2 * pi * k / n)) for k in range(n)]
    top = [(x + (px - x) * .55 + rnd.uniform(-.2, .2), size * rnd.uniform(.8, 1.1), z + (pz - z) * .55 + rnd.uniform(-.2, .2)) for px, pz in rim]
    for k in range(n):
        a, b = rim[k], rim[(k + 1) % n]
        face([(a[0], -.1, a[1]), (b[0], -.1, b[1]), top[(k + 1) % n], top[k]], c, CAST, 2)
    apex = (x, size * 1.15, z)
    for k in range(n):face([top[k], top[(k + 1) % n], apex, apex], tuple(v * 1.06 for v in c), CAST, 2)


# ---------------------------------------------------------------- buildings
def with_town(fn, *args, **kw):
    """Build with the town.py kit, collecting its obstacles and roofs here."""
    saved = town.walls, town.roofs, town.entries
    town.walls, town.roofs, town.entries = walls, roofs, []
    try:fn(*args, **kw)
    finally:town.walls, town.roofs, town.entries = saved


def house(x, z, w, d, front, storeys=1, shop=False):
    with_town(town.house, x, z, w, d, front, storeys, shop)


def shed(x, z, w, d):
    with_town(town.warehouse, x, z, w, d)


def silo(x, z, r=2.6, h=13):
    walls.append((x, z, r * 1.6, r * 1.6, h))
    tube((x, 0, z), (x, h, z), r, (.78, .78, .76), SHUTTER, 14, caps=False, scale=2)
    for k in range(14):
        a, b = 2 * pi * k / 14, 2 * pi * (k + 1) / 14
        face([(x + r * cos(a), h, z + r * sin(a)), (x + r * cos(b), h, z + r * sin(b)), (x, h + 2, z), (x, h + 2, z)], (.6, .6, .6), SHUTTER, 2)
    for y in (3, 6.5, 10):tube((x, y, z), (x, y + .12, z), r + .06, (.4, .4, .4), segments=14, caps=False)


def tower_light(x, z):
    """The lighthouse: white and red bands, a lantern room and a gallery."""
    walls.append((x, z, 4.4, 4.4, 24))
    for k in range(6):
        y0, y1 = k * 4, (k + 1) * 4
        r0, r1 = 2.6 - .12 * k, 2.6 - .12 * (k + 1)
        tube((x, y0, z), (x, y1, z), r0, (1.3, 1.28, 1.22) if k % 2 == 0 else (1.1, .3, .22), CAST, 14, r2=r1, caps=False, scale=2)
    tube((x, 24, z), (x, 24.3, z), 2.4, (.25, .25, .26), segments=14)
    for k in range(8):tube((x + 2.2 * cos(k * pi / 4), 24.3, z + 2.2 * sin(k * pi / 4)), (x + 2.2 * cos(k * pi / 4), 25.3, z + 2.2 * sin(k * pi / 4)), .04, (.2, .2, .2), segments=4)
    tube((x, 24.3, z), (x, 26.8, z), 1.4, (1.6, 1.5, 1.1), segments=10)
    tube((x, 26.8, z), (x, 28, z), 1.6, (.8, .2, .15), segments=10, r2=.2)


def church(x, z):
    solid(x, z, 11, 20, 9, (1.05, 1.0, .9), CAST, 3)
    ridge = 14
    for s in (-1, 1):
        face([(x + s * 6, 9, z - 10.4), (x + s * 6, 9, z + 10.4), (x, ridge, z + 10.4), (x, ridge, z - 10.4)][::(1 if s < 0 else -1)],
             (.55, .3, .24), RUST, 2)
    for s in (-1, 1):face([(x - 5.5, 9, z + s * 10), (x + 5.5, 9, z + s * 10), (x, ridge, z + s * 10), (x, ridge, z + s * 10)], (1.05, 1.0, .9))
    solid(x, z - 12.5, 4.5, 4.5, 20, (1.0, .96, .88), CAST, 3)
    for s in (-1, 1):
        face([(x - 2.4, 20, z - 12.5 + s * 2.4), (x + 2.4, 20, z - 12.5 + s * 2.4), (x, 26, z - 12.5), (x, 26, z - 12.5)], (.35, .38, .4), SHUTTER, 2)
        face([(x + s * 2.4, 20, z - 14.9), (x + s * 2.4, 20, z - 10.1), (x, 26, z - 12.5), (x, 26, z - 12.5)], (.35, .38, .4), SHUTTER, 2)
    for k in range(4):
        box(x - 5.53, 4.5, z - 7 + k * 4.5, .08, 3.4, 1.3, (.2, .3, .45))
        box(x + 5.53, 4.5, z - 7 + k * 4.5, .08, 3.4, 1.3, (.2, .3, .45))
    box(x, 1.4, z + 10.03, 2.2, 2.8, .08, (.32, .22, .14), TIMBER, 1)


def watchtower(x, z):
    walls.append((x, z, 3.2, 3.2, 1.2))
    for sx in (-1, 1):
        for sz in (-1, 1):tube((x + sx * 1.4, 0, z + sz * 1.4), (x + sx * 1.1, 7, z + sz * 1.1), .12, (.42, .32, .22), TIMBER, 6)
    box(x, 7.1, z, 3.2, .2, 3.2, (.45, .34, .24), TIMBER, 1)
    for s in (-1, 1):
        box(x, 7.7, z + s * 1.55, 3.2, 1, .08, (.45, .34, .24), TIMBER, 1)
        box(x + s * 1.55, 7.7, z, .08, 1, 3.2, (.45, .34, .24), TIMBER, 1)
    face([(x - 1.9, 9.6, z - 1.9), (x + 1.9, 9.6, z - 1.9), (x, 10.8, z), (x, 10.8, z)], (.3, .32, .28), SHUTTER, 1)
    face([(x + 1.9, 9.6, z + 1.9), (x - 1.9, 9.6, z + 1.9), (x, 10.8, z), (x, 10.8, z)], (.3, .32, .28), SHUTTER, 1)
    face([(x - 1.9, 9.6, z + 1.9), (x - 1.9, 9.6, z - 1.9), (x, 10.8, z), (x, 10.8, z)], (.3, .32, .28), SHUTTER, 1)
    face([(x + 1.9, 9.6, z - 1.9), (x + 1.9, 9.6, z + 1.9), (x, 10.8, z), (x, 10.8, z)], (.3, .32, .28), SHUTTER, 1)
    for sx in (-1, 1):
        for sz in (-1, 1):tube((x + sx * 1.5, 7.2, z + sz * 1.5), (x + sx * 1.5, 9.6, z + sz * 1.5), .06, (.42, .32, .22), TIMBER, 4)


def container(x, z, along_z, colour):
    w, d = (2.44, 6.06) if along_z else (6.06, 2.44)
    solid(x, z, w, d, 2.59, colour, RUST, 1.5, .03)
    for k in range(8):
        if along_z:box(x + w / 2 + .01, 1.3, z - 2.6 + k * .74, .03, 2.3, .1, tuple(c * .8 for c in colour))
        else:box(x - 2.6 + k * .74, 1.3, z + d / 2 + .01, .1, 2.3, .03, tuple(c * .8 for c in colour))


def fence(points, h=1.1):
    for (x0, z0), (x1, z1) in zip(points, points[1:]):
        L = sqrt((x1 - x0) ** 2 + (z1 - z0) ** 2)
        n = max(1, int(L / 2.5))
        for k in range(n + 1):
            px, pz = x0 + (x1 - x0) * k / n, z0 + (z1 - z0) * k / n
            tube((px, 0, pz), (px, h, pz), .06, (.45, .36, .26), TIMBER, 4)
        for y in (h * .45, h * .9):tube((x0, y, z0), (x1, y, z1), .04, (.5, .4, .3), TIMBER, 4)


def haystack(x, z):
    walls.append((x, z, 2.2, 2.2, 1.6))
    tube((x - 1.1, .8, z), (x + 1.1, .8, z), .85, (1.15, .95, .52), SAND, 10)


def boat(x, z, yaw, colour):
    c, s = cos(yaw), sin(yaw)
    def P(u, y, v):return (x + u * c - v * s, y, z + u * s + v * c)
    hull = [(-3, 1.1), (-1.5, 1.3), (1.5, 1.2), (3.2, 0)]
    for (u0, w0), (u1, w1) in zip(hull, hull[1:]):
        for side in (-1, 1):
            face([P(u0, .5, side * w0), P(u1, .5, side * w1), P(u1, -.3, side * w1 * .6), P(u0, -.3, side * w0 * .6)][::side], colour, WHITE, 2)
        face([P(u0, .45, -w0), P(u1, .45, -w1), P(u1, .45, w1), P(u0, .45, w0)], (.55, .42, .3), TIMBER, 1)
    box(*P(-1, 1.0, 0), 1.4, 1, 1.4, (1.2, 1.2, 1.15))


def dock(x0, z0, x1, z1, width=3.):
    dx, dz = x1 - x0, z1 - z0
    L = sqrt(dx * dx + dz * dz)
    n = int(L / 2.5)
    nx, nz = -dz / L, dx / L
    for k in range(n):
        a = (k + .5) / n
        cx, cz = x0 + dx * a, z0 + dz * a
        if abs(dx) > abs(dz):box(cx, .45, cz, L / n - .06, .12, width, (.55, .42, .3), TIMBER, 1)
        else:box(cx, .45, cz, width, .12, L / n - .06, (.55, .42, .3), TIMBER, 1)
        if k % 2 == 0:
            for s in (-1, 1):tube((cx + s * nx * width / 2, -1.5, cz + s * nz * width / 2), (cx + s * nx * width / 2, .8, cz + s * nz * width / 2), .14, (.4, .32, .24), TIMBER, 6)


def helipad(x, z):
    box(x, .03, z, 18, .06, 18, (.5, .52, .5), CAST, 4)
    n = 24
    for k in range(n):
        a, b = 2 * pi * k / n, 2 * pi * (k + 1) / n
        for r0, r1 in ((6.6, 7.2),):
            face([(x + r0 * cos(a), .07, z + r0 * sin(a)), (x + r0 * cos(b), .07, z + r0 * sin(b)),
                  (x + r1 * cos(b), .07, z + r1 * sin(b)), (x + r1 * cos(a), .07, z + r1 * sin(a))][::-1], (1.5, 1.45, 1.3))
    box(x - 1.6, .075, z, .6, .02, 5, (1.5, 1.45, 1.3))
    box(x + 1.6, .075, z, .6, .02, 5, (1.5, 1.45, 1.3))
    box(x, .075, z, 2.6, .02, .6, (1.5, 1.45, 1.3))


def crops(x, z, w, d, colour):
    rows = int(w / 1.6)
    for k in range(rows):
        cx = x - w / 2 + (k + .5) * w / rows
        box(cx, .12, z, .7, .24, d, tuple(v * (.92 + .1 * (k % 2)) for v in colour), SAND, 1)


# ---------------------------------------------------------------- the island
def place(name, x, z, radius):
    places.append((name, x, z, radius))


def build():
    g.model = 113
    # Named places: harbour village, town, base, lighthouse, farm, woods, quarry.
    PORT, BOURG, BASE, PHARE, FERME, PINS, CARRIERE = (20, -214), (-6, 22), (110, 190), (-20, 300), (-156, 58), (150, -44), (-110, -168)
    for name, (x, z), r in (('PORT-AUX-SELS', PORT, 46), ('BOURG-MERIDIAN', BOURG, 52), ('BASE ORION', BASE, 48),
                            ('LE PHARE', PHARE, 26), ('FERME DU PIC', FERME, 44), ('LES PINS', PINS, 30), ('LA CARRIÈRE', CARRIERE, 34)):
        assert land(x, z, .12), name
        place(name, x, z, r)
    make_heights()
    road([PORT, (8, -150), (2, -90), (-4, -40), BOURG])
    road([BOURG, (40, 80), (86, 150), BASE])
    road([BOURG, (-60, 40), (-110, 52), FERME])
    road([BOURG, (60, 0), (110, -30), PINS])
    road([BOURG, (-14, 110), (-26, 210), PHARE])
    road([PORT, (-40, -196), (-80, -184), CARRIERE, (-140, -90), FERME])
    road([PINS, (160, 60), (150, 150), BASE])
    # Port-aux-Sels: houses around a quay, docks and boats.
    x, z = PORT
    for k, (dx, dz, w, d, f) in enumerate(((-26, 14, 8, 7, 'S'), (-14, 16, 7, 8, 'S'), (14, 15, 8, 7, 'S'), (26, 12, 7, 7, 'S'),
                                           (-24, 32, 8, 7, 'N'), (24, 30, 7, 8, 'N'), (-4, 38, 9, 7, 'S'))):
        house(x + dx, z + dz, w, d, f, 2 if k in (1, 4) else 1, k == 6)
    for k, dx in enumerate((-20, 0, 20)):
        th = atan2(x + dx, z - 14)
        cx, cz = coast(th, -3)
        ex, ez = coast(th, 26)
        dock(cx, cz, ex, ez)
        boat(ex + 4, ez - 3, .3 + k, ((.9, .25, .2), (.2, .4, .8), (1.1, 1.05, .95))[k])
    for k in range(4):
        town_car = ((.6, .1, .1), (.2, .3, .5), (.8, .8, .78), (.3, .32, .2))[k]
        with_town(town.car, x - 30 + k * 18, z + 4, False, town_car, k == 2)
    # Bourg-Meridian: a square, the church and houses on four sides.
    x, z = BOURG
    church(x, z + 26)
    box(x, .03, z, 26, .06, 26, (.78, .74, .68), CAST, 3)
    tube((x, 0, z), (x, .8, z), 2.2, (.75, .72, .66), CAST, 14)
    tube((x, .8, z), (x, 2.4, z), .3, (.7, .68, .62), CAST, 8)
    for dx, dz, w, d, f, st in ((-24, -6, 8, 9, 'E', 2), (-24, 10, 8, 8, 'E', 1), (24, -8, 8, 9, 'W', 1), (24, 8, 9, 8, 'W', 2),
                                (-10, -24, 9, 8, 'N', 1), (10, -24, 8, 8, 'N', 2), (-20, -26, 7, 7, 'N', 1), (22, -26, 7, 8, 'N', 1),
                                (-34, 26, 8, 8, 'E', 1), (34, 24, 8, 8, 'W', 1)):
        house(x + dx, z + dz, w, d, f, st, (dx, dz) == (24, -8))
    for k in range(6):
        with_town(town.lamp, x + (-12 if k % 2 else 12), z - 10 + k * 5, (1 if k % 2 else -1, 0))
    for k, (dx, dz, a) in enumerate(((-14, 13, True), (15, -14, False), (-30, -14, True))):
        with_town(town.car, x + dx, z + dz, a, ((.3, .3, .32), (.55, .1, .08), (.1, .25, .2))[k], k == 1)
    # Base Orion: hangar, barracks, containers, towers, a helipad, a perimeter.
    x, z = BASE
    shed(x - 14, z + 10, 22, 16)
    shed(x + 16, z + 14, 14, 12)
    for k in range(3):house(x - 20 + k * 13, z - 18, 9, 7, 'N')
    for k, (dx, dz, a, c) in enumerate(((10, -4, False, (.32, .4, .28)), (10, -7, False, (.6, .3, .18)), (24, -2, True, (.25, .3, .45)),
                                        (-2, -2, True, (.32, .4, .28)), (30, 2, True, (.6, .58, .5)))):
        container(x + dx, z + dz, a, c)
    for dx, dz in ((-38, -32), (38, -32), (-38, 34), (38, 34)):watchtower(x + dx, z + dz)
    helipad(x + 26, z - 24)
    for k in range(5):
        with_town(town.sandbags, x - 30 + k * 6, z - 34, False, 5)
    fence([(x - 40, z - 36), (x + 40, z - 36), (x + 40, z + 36), (x - 40, z + 36), (x - 40, z - 36)], 2.2)
    # Le Phare: the light, the keeper's house, rocks round the cape.
    x, z = PHARE
    tower_light(x, z + 6)
    house(x + 10, z - 4, 8, 7, 'S')
    for k in range(5):boulder(x - 16 + k * 7, z + 18 - (k % 2) * 4, rnd.uniform(1.4, 2.4))
    # Ferme du Pic: farmhouse, barn, silos, haystacks, fields and fences.
    x, z = FERME
    house(x + 10, z + 12, 9, 8, 'S', 2)
    shed(x - 12, z + 14, 16, 12)
    silo(x - 26, z + 4)
    silo(x - 26, z - 4, 2.2, 11)
    for k in range(5):haystack(x - 6 + k * 5, z - 8 - (k % 2) * 3)
    crops(x - 2, z - 34, 40, 22, (.6, .7, .3))
    crops(x + 34, z, 20, 40, (.95, .78, .36))
    fence([(x - 22, z - 46), (x + 18, z - 46), (x + 18, z - 22), (x - 22, z - 22), (x - 22, z - 46)])
    # Les Pins: three cabins in the woods.
    x, z = PINS
    for dx, dz, f in ((-12, 6, 'E'), (8, -10, 'N'), (14, 12, 'W')):house(x + dx, z + dz, 7, 6, f)
    # La Carrière: sheds, a crane, piles of stone, big boulders.
    x, z = CARRIERE
    shed(x + 6, z + 14, 14, 10)
    house(x - 16, z + 10, 7, 6, 'E')
    box(x, .03, z - 6, 50, .06, 30, (.75, .72, .66), CAST, 4)
    for k in range(10):boulder(x - 22 + (k % 5) * 11, z - 16 + (k // 5) * 14, rnd.uniform(2, 3.6))
    tube((x + 18, 0, z - 10), (x + 18, 16, z - 10), .5, (.9, .6, .15), RUST, 6)
    tube((x + 18, 15.5, z - 10), (x - 6, 15.5, z - 10), .35, (.9, .6, .15), RUST, 6)
    walls.append((x + 18, z - 10, 1.2, 1.2, 16))
    for k in range(3):container(x - 6 + k * 7, z + 26, True, ((.6, .3, .18), (.3, .35, .4), (.32, .4, .28))[k])
    # Woods: dense pines in Les Pins and around the base, oaks and bushes elsewhere.
    built = len(walls)
    budget = 1300 - built     # trunks that block; past that the trees are scenery only
    planted = solid_trees = 0
    def plant(kind, x, z):
        nonlocal planted, solid_trees
        big = solid_trees < budget
        lifted(H(x, z) - .15, pine if kind == 'pine' else oak, x, z, big)
        planted += 1
        solid_trees += big
    for _ in range(4000):
        if planted >= 420:break
        cx, cz = PINS if rnd.random() < .45 else (rnd.uniform(-HALF, HALF), rnd.uniform(NEAR, FAR))
        if (cx, cz) == PINS:
            a, r = rnd.uniform(0, 2 * pi), rnd.uniform(14, 70)
            x, z = cx + r * cos(a), cz + r * sin(a)
            kind = 'pine'
        else:
            x, z = cx, cz
            kind = 'pine' if noise(x, z) > .2 else 'oak'
            if noise(x * 1.7, z * 1.7) < -.4:continue
        if free(x, z, 2):plant(kind, x, z)
    for _ in range(2500):
        x, z = rnd.uniform(-HALF, HALF), rnd.uniform(NEAR, FAR)
        if free(x, z, 1):lifted(H(x, z) - .1, bush, x, z)
    rocks = 0
    for _ in range(3000):
        if rocks >= 70 or len(walls) >= 1390:break
        x, z = rnd.uniform(-HALF, HALF), rnd.uniform(NEAR, FAR)
        if free(x, z, 3):
            lifted(H(x, z), boulder, x, z, rnd.uniform(1, 2.6))
            rocks += 1
    ground()
    for k, (x, z, w, d, h) in enumerate(walls):
        base = H(x, z)
        if base > .05:walls[k] = (x, z, w, d, h + base)
    assert len(walls) <= 1400 and len(roofs) <= 48, (len(walls), len(roofs))
    print('island:', len(walls), 'obstacles,', built, 'from buildings,', len(roofs), 'roofs,', planted, 'trees,', solid_trees, 'solid,', rocks, 'rocks')


SUN_DIR = (.63, .56, .54)   # towards the sun, as geometry.light
FOG = (.78, .71, .63)        # the shader's haze colour: the sky meets it at the horizon


def sky():
    """Model 121: the island's sky, a dome of vertex colours (no photograph, so no seam):
    haze at the horizon, warm toward the low sun, deep blue at the zenith; below the
    horizon, haze. Model 122: high cirrus and a few cumulus, soft sprites lit by the sun."""
    g.model = 121
    s = SUN_DIR
    def colour(d):
        elev = d[1]
        if elev <= 0:return FOG
        sun = max(0., d[0] * s[0] + d[1] * s[1] + d[2] * s[2])
        t = min(1., elev / .9) ** .55
        h = (1.02, .84, .66)
        z = (.30, .46, .74)
        c = [h[i] + (z[i] - h[i]) * t for i in range(3)]
        glow = sun ** 6 * .55 + sun ** 40 * .9
        c = [c[0] + glow * 1.0, c[1] + glow * .72, c[2] + glow * .42]
        low = max(0., 1 - elev / .06)          # melt into the haze over the last few degrees
        return tuple(c[i] + (FOG[i] - c[i]) * low for i in range(3))
    az, rows = 48, [-.5, -.05, 0, .02, .05, .1, .18, .28, .4, .55, .72, .9, 1.0]
    for i in range(az):
        a0, a1 = 2 * pi * i / az, 2 * pi * (i + 1) / az
        for e0, e1 in zip(rows, rows[1:]):
            def P(a, e):
                c = sqrt(max(0, 1 - e * e))
                return (c * cos(a), e, c * sin(a))
            pts = [P(a0, e0), P(a1, e0), P(a1, e1), P(a0, e1)]
            quad(0, pts, [colour(p) for p in pts], [(.5, .5)] * 4)
    g.model = 122
    r = Random(122)
    for k in range(70):
        a = r.uniform(0, 2 * pi)
        cirrus = k < 30
        e = r.uniform(.05, .32) if cirrus else r.uniform(.03, .14)
        c = sqrt(1 - e * e)
        centre = (c * cos(a), e, c * sin(a))
        sun = max(0., centre[0] * s[0] + centre[1] * s[1] + centre[2] * s[2])
        tone = (1.0 + .3 * sun, .86 + .18 * sun, .74 + .05 * sun)
        w = r.uniform(.12, .3) if cirrus else r.uniform(.05, .11)
        hgt = w * (r.uniform(.08, .16) if cirrus else r.uniform(.35, .55))
        # A flat sprite facing the centre of the dome.
        ux, uz = -sin(a), cos(a)
        for j in range(1 if cirrus else 3):
            ox = r.uniform(-.5, .5) * w * (0 if cirrus else 1)
            oy = r.uniform(0, .4) * hgt * (0 if cirrus else 1)
            cx, cy, cz = centre[0] + ux * ox, centre[1] + oy, centre[2] + uz * ox
            pts = [(cx - ux * w, cy - hgt, cz - uz * w), (cx + ux * w, cy - hgt, cz + uz * w),
                   (cx + ux * w, cy + hgt, cz + uz * w), (cx - ux * w, cy + hgt, cz - uz * w)]
            dim = .55 if cirrus else .9
            quad(15, pts, [tuple(v * dim for v in tone)] * 4, [(0, 1), (1, 1), (1, 0), (0, 0)])


def wildlife():
    """Model 123: a gull, wings spread, 1.3 m span. Model 125: the line of foam on the beach."""
    g.model = 123
    white, grey, dark = (1.25, 1.25, 1.22), (.7, .72, .75), (.15, .15, .16)
    tube((0, 0, -.22), (0, 0, .2), .055, white, segments=6, r2=.03)
    for s in (-1, 1):
        face([(0, 0, -.05), (s * .32, .06, -.02), (s * .3, .06, .1), (0, 0, .08)][::s], grey, WHITE, 1, (0, 1, 0))
        face([(s * .32, .06, -.02), (s * .65, .02, .04), (s * .6, .02, .1), (s * .3, .06, .1)][::s], dark, WHITE, 1, (0, 1, 0))
    face([(0, 0, .18), (-.07, 0, .3), (.07, 0, .3), (0, 0, .18)], white, WHITE, 1, (0, 1, 0))
    box(0, 0, -.27, .025, .025, .07, (1.2, .9, .2))
    g.model = 125
    n = 420
    for k in range(n):
        a, b = 2 * pi * k / n, 2 * pi * (k + 1) / n
        for o0, o1, c0, c1 in ((-.4, .8, (0, 0, 0), (1, 1, 1)), (.8, 2.6, (1, 1, 1), (0, 0, 0))):
            p = [coast(a, o0), coast(b, o0), coast(b, o1), coast(a, o1)]
            quad(WATER, [(p[0][0], -.02, p[0][1]), (p[1][0], -.02, p[1][1]), (p[2][0], -.02, p[2][1]), (p[3][0], -.02, p[3][1])],
                 [c0, c0, c1, c1], [(x / 3, z / 3) for x, z in p])


def extras():
    """Sea (115), storm wall (116), the plane (117) and the canopy (118)."""
    sky()
    wildlife()
    g.model = 115
    c = (.3, .5, .6)
    # 100 m cells out to 1.6 km (the haze is worked out at the vertices, so they must be
    # close enough together), then 2 km cells to the horizon seen from the plane.
    for k in range(-1600, 1600, 100):
        for j in range(-1600, 1600, 100):
            p = [(k, -.16, j), (k + 100, -.16, j), (k + 100, -.16, j + 100), (k, -.16, j + 100)]
            quad(WATER, p, [c] * 4, [(x / 14, z / 14) for x, _, z in p])
    for k in range(-6000, 6000, 2000):
        for j in range(-6000, 6000, 2000):
            if -1600 <= k and k + 2000 <= 1600 and -1600 <= j and j + 2000 <= 1600:continue
            for a0, a1, b0, b1 in ((k, k + 2000, j, j + 2000),):
                cells = [(a0, a1, b0, b1)]
                if a0 < 1600 and a1 > -1600 and b0 < 1600 and b1 > -1600:
                    # Ring around the fine square: split so nothing overlaps it.
                    cells = [(x0, x1, z0, z1) for x0, x1 in ((a0, max(a0, -1600)), (max(a0, -1600), min(a1, 1600)), (min(a1, 1600), a1))
                             for z0, z1 in ((b0, max(b0, -1600)), (max(b0, -1600), min(b1, 1600)), (min(b1, 1600), b1))
                             if x1 > x0 and z1 > z0 and not (x0 >= -1600 and x1 <= 1600 and z0 >= -1600 and z1 <= 1600)]
                for x0, x1, z0, z1 in cells:
                    p = [(x0, -.16, z0), (x1, -.16, z0), (x1, -.16, z1), (x0, -.16, z1)]
                    quad(WATER, p, [c] * 4, [(x / 14, z / 14) for x, _, z in p])
    g.model = 116
    n = 96
    for k in range(n):
        a, b = 2 * pi * k / n, 2 * pi * (k + 1) / n
        for y0, y1, c0, c1 in ((0, .25, (1, 1, 1), (.75, .75, .75)), (.25, 1, (.75, .75, .75), (0, 0, 0))):
            quad(15, [(cos(a), y0, sin(a)), (cos(b), y0, sin(b)), (cos(b), y1, sin(b)), (cos(a), y1, sin(a))],
                 [c0, c0, c1, c1], [(.5, .5)] * 4)
    # The plane: a high-wing transport, grey with a blue stripe, four engines.
    g.model = 117
    body, stripe, dark = (.72, .75, .78), (.2, .35, .62), (.2, .22, .24)
    L = 26
    seg = 10
    for k in range(seg):
        a, b = 2 * pi * k / seg, 2 * pi * (k + 1) / seg
        for z0, z1, r0, r1 in ((-L / 2, -L / 2 + 3, .4, 2), (-L / 2 + 3, L / 2 - 5, 2, 2), (L / 2 - 5, L / 2, 2, .8)):
            col = stripe if k in (2, 7) else body
            face([(r0 * cos(a), r0 * sin(a) + 1.2 * (z0 > L / 2 - 6), z0), (r0 * cos(b), r0 * sin(b) + 1.2 * (z0 > L / 2 - 6), z0),
                  (r1 * cos(b), r1 * sin(b) + 1.2 * (z1 > L / 2 - 6), z1), (r1 * cos(a), r1 * sin(a) + 1.2 * (z1 > L / 2 - 6), z1)], col, WHITE, 3)
    for s in (-1, 1):
        face([(0, 2, -2), (s * 18, 2.3, -.5), (s * 18, 2.3, 2), (0, 2, 3)][::s], body, WHITE, 3)
        face([(0, 1.9, 3), (s * 18, 2.2, 2), (s * 18, 2.2, -.5), (0, 1.9, -2)][::s], tuple(v * .8 for v in body), WHITE, 3)
        for e in (5, 11):
            tube((s * e, 1.6, -3), (s * e, 1.6, 1.2), .7, dark, segments=8)
            box(s * e, 1.6, -3.15, 3.2, .2, .08, (.1, .1, .1))
        face([(0, 2.4, L / 2 - 1), (s * 6, 2.6, L / 2), (s * 6, 2.6, L / 2 + 1.6), (0, 2.4, L / 2 + 1.2)][::s], body, WHITE, 3)
    face([(0, 2, L / 2 - 4), (0, 7.5, L / 2 + .5), (0, 7.5, L / 2 + 2), (0, 2, L / 2 + 1)], stripe, WHITE, 3)
    face([(0, 2, L / 2 + 1), (0, 7.5, L / 2 + 2), (0, 7.5, L / 2 + .5), (0, 2, L / 2 - 4)], stripe, WHITE, 3)
    for k in range(4):box(1.85, .8, -L / 2 + 5 + k * 2.6, .1, .6, .8, (.12, .14, .18))
    box(0, .8, -L / 2 + 1.4, 2.2, .7, .1, (.12, .14, .18))
    # Canopy: a curved ram-air wing in orange and white cells, lines down to the harness.
    g.model = 118
    cells = 9
    span, chord = 8.4, 2.8
    for k in range(cells):
        a0, a1 = -.62 + 1.24 * k / cells, -.62 + 1.24 * (k + 1) / cells
        col = (1.25, .55, .15) if k % 2 == 0 else (1.25, 1.22, 1.15)
        def Q(a, z, lift=0):return (4.6 * sin(a), 4.6 * cos(a) + 3 + lift, z)
        face([Q(a0, -chord / 2), Q(a1, -chord / 2), Q(a1, chord / 2), Q(a0, chord / 2)], col, WHITE, 2, (0, 1, 0))
        face([Q(a0, chord / 2, -.35), Q(a1, chord / 2, -.35), Q(a1, -chord / 2, -.25), Q(a0, -chord / 2, -.25)], tuple(v * .7 for v in col), WHITE, 2, (0, -1, 0))
        face([Q(a0, -chord / 2), Q(a1, -chord / 2), Q(a1, -chord / 2, -.25), Q(a0, -chord / 2, -.25)], tuple(v * .5 for v in col), WHITE, 2, (0, 0, -1))
    for k in range(0, cells + 1, 2):
        a = -.62 + 1.24 * k / cells
        for zz in (-chord / 3, chord / 3):tube((4.6 * sin(a), 4.6 * cos(a) + 2.8, zz), (0, 0, 0), .006, (.9, .9, .9), segments=3, caps=False)
