"""Vieux Port: a fought-over harbour town, 192 x 264 m, morning light.

Streets on a grid around a main avenue and a square, about fifteen houses and shops
you can walk into (thin walls, doors, low window sills, roofs listed in `roofs`),
solid facades for the skyline, parked and burnt cars, trees, lamps, poles and cables,
garden walls and barricades. World geometry is model 100; distant tiles get a coarse
copy (model 102) from compile.py. Every obstacle is (x, z, width, depth, height).
"""
from random import Random
import numpy as np
import geometry as g
from surfaces import panel
from geometry import box, tube, face, quad, cable, sin, cos, pi, CAST, WHITE, ROAD, RUST, BLUE, SHUTTER, SAND

walls = []
roofs = []
entries = []   # walk-in buildings: (x, z, width, depth, kind)
HALF, NEAR, FAR = 96, -118, 146
rnd = Random(1907)

TIMBER = 12
plasters = [(1.18, 1.1, .92), (1.2, .98, .72), (.98, 1.02, 1.04), (1.1, 1.06, 1.0), (1.16, .9, .78), (.92, .95, .86)]
shade = (.5, .52, .5)
trim = (.24, .24, .25)
stone = (.78, .76, .7)
tile = (.86, .42, .28)
glass = (.16, .2, .24)
wood = (.48, .33, .2)
asphalt = (.95, .97, 1.0)
kerb = (.86, .86, .83)


def solid(x, z, w, d, h, c, mat=WHITE, scale=2, bevel=.02):
    walls.append((x, z, w, d, h))
    box(x, h / 2, z, w, h, d, c, mat, scale, bevel)


# ---------------------------------------------------------------- ground and streets
def ground():
    """2 m asphalt grid with colour drift, then sidewalks, kerbs and markings."""
    step = 2
    xs = list(range(-HALF, HALF + 1, step))
    zs = list(range(NEAR, FAR + 1, step))
    # Soft directional shade under buildings, vehicles and street furniture.
    X,Z = np.meshgrid(xs,zs)
    shade = np.ones_like(X,dtype=float)
    for cx,cz,w,d,h in walls:
        if h<.6:continue
        near = np.maximum(0,np.maximum((cx-X-w/2)/.67,(cz-Z-d/2)/.52))
        far = np.minimum(h,np.minimum((cx-X+w/2)/.67,(cz-Z+d/2)/.52))
        shade = np.minimum(shade,1-.34*np.clip((far-near)*1.8,0,1))
    def col(x, z):
        v = 1 + .06 * cos(.21 * x + .37 * z) + .05 * sin(.9 * x - .4 * z) + .04 * cos(1.7 * z)
        v *= shade[(z-NEAR)//step,(x+HALF)//step]
        return (v * .74, v * .76, v * .8)
    for z0 in zs[:-1]:
        for x0 in xs[:-1]:
            c = [(x0, z0), (x0 + step, z0), (x0 + step, z0 + step), (x0, z0 + step)]
            quad(ROAD, [(x, 0, z) for x, z in c], [col(x, z) for x, z in c], [(x / 6, z / 6) for x, z in c])


AVENUE = 7          # half width of the main avenue, along z at x=0
CROSS = [-80, -30, 20, 70, 120]   # cross streets, along x
SIDE = [-50, 50]    # side streets, along z


def pavement(x0, x1, z0, z1):
    """Low sidewalk slab (5 cm, walked over), kerb line, a few cracks."""
    box((x0 + x1) / 2, .025, (z0 + z1) / 2, x1 - x0, .05, z1 - z0, (1.05, 1.04, 1.0), CAST, 1.5)


def streets():
    # Sidewalks along the avenue and the side streets.
    for s in (-1, 1):
        pavement(s * AVENUE + (0 if s > 0 else -3), s * AVENUE + (3 if s > 0 else 0), NEAR + 6, FAR - 6)
        for x in SIDE:
            pavement(x + s * 4 + (0 if s > 0 else -2.5), x + s * 4 + (2.5 if s > 0 else 0), NEAR + 6, FAR - 6)
    for z in CROSS:
        for s in (-1, 1):
            pavement(-HALF + 6, HALF - 6, z + s * 5 + (0 if s > 0 else -2.5), z + s * 5 + (2.5 if s > 0 else 0))
    # Avenue centre line and crossings.
    for z in range(NEAR + 8, FAR - 8, 6):
        if any(abs(z - c) < 9 for c in CROSS):continue
        box(0, .006, z, .14, .005, 3, (1.5, 1.45, 1.3), CAST, 1)
    for c in CROSS:
        for s in (-1, 1):
            for k in range(6):box(-5 + 2 * k, .007, c + s * 7.5, 1.1, .005, 2.6, (1.55, 1.52, 1.45), CAST, 1)
    # Manholes, drains, oil stains and puddles.
    for _ in range(46):
        x = rnd.choice([rnd.uniform(-6, 6), rnd.choice(SIDE) + rnd.uniform(-3, 3)])
        z = rnd.uniform(NEAR + 10, FAR - 10)
        kind = rnd.random()
        if kind < .3:tube((x, 0, z), (x, .012, z), .34, (.32, .32, .32), RUST, 12, scale=.5)
        else:
            # Jagged wet fringes, with a brighter strip where the sky catches the water.
            w,d = (rnd.uniform(.8,2.2),rnd.uniform(.6,1.6)) if kind<.6 else (rnd.uniform(1.2,3.5),rnd.uniform(.8,2.4))
            def point(i):
                a = i*2*pi/19
                r = .48+.083*sin(5*a+x)+.072*cos(8*a+z)
                return (x+w*r*sin(a),.007,z+d*r*cos(a))
            for i in range(19):
                a,b = point(i),point(i+1)
                c = (x,.007,z)
                edge = (.19,.21,.23)
                center = (.21,.23,.26) if kind<.6 else (.43,.49,.59)
                quad(ROAD,[a,b,c,c],[edge,edge,center,center],[(u/9,v/9) for u,_,v in (a,b,c,c)])


# ---------------------------------------------------------------- buildings
def openings(axis, fixed, a0, a1, gaps, H, t, colour, inner=None, sgn=1):
    """Wall line with gaps (centre, width, sill, head). Collision for solid parts and sills."""
    cuts = sorted(gaps)
    edges = [a0] + [v for c, w, _, _ in cuts for v in (c - w / 2, c + w / 2)] + [a1]
    for i in range(0, len(edges), 2):
        lo, hi = edges[i], edges[i + 1]
        if hi - lo < .02:continue
        mid, span = (lo + hi) / 2, hi - lo
        if axis == 0:
            walls.append((mid, fixed, span, t, H))
            box(mid, H / 2, fixed, span, H, t, colour, CAST, 3, .02)
            box(mid, .35, fixed, span + .02, .7, t + .04, stone, CAST, 2)
        else:
            walls.append((fixed, mid, t, span, H))
            box(fixed, H / 2, mid, t, H, span, colour, CAST, 3, .02)
            box(fixed, .35, mid, t + .04, .7, span + .02, stone, CAST, 2)
    for c, w, sill, head in cuts:
        # Lintel, frame, sill and mullions; door leaves left ajar for a few.
        def at(u, y, along, across, h):
            if axis == 0:box(c + u, y, fixed, along, h, across, trim if h < H else colour)
            else:box(fixed, y, c + u, across, h, along, trim if h < H else colour)
        if axis == 0:box(c, (head + H) / 2, fixed, w, H - head, t, colour, CAST, 3)
        else:box(fixed, (head + H) / 2, c, t, H - head, w, colour, CAST, 3)
        at(0, head + .04, w + .1, t + .06, .08)
        for s in (-1, 1):at(s * w / 2, head / 2, .07, t + .06, head)
        if sill > 0:
            if axis == 0:
                walls.append((c, fixed, w, t, sill))
                box(c, sill / 2, fixed, w, sill, t, colour, CAST, 3)
            else:
                walls.append((fixed, c, t, w, sill))
                box(fixed, sill / 2, c, t, sill, w, colour, CAST, 3)
            at(0, sill + .03, w + .14, t + .14, .06)
            at(0, (sill + head) / 2, .05, .05, head - sill)
            # Shutters, one closed in three, the others folded back.
            for s in (-1, 1):
                if rnd.random() < .33:continue
                for side in (-1, 1):
                    off = s * (w / 2 + .3)
                    if axis == 0:box(c + off, (sill + head) / 2, fixed + side * (t / 2 + .03), .55, head - sill, .03, (.3, .42, .32), TIMBER, 1)
                    else:box(fixed + side * (t / 2 + .03), (sill + head) / 2, c + off, .03, head - sill, .55, (.3, .42, .32), TIMBER, 1)
    if inner:
        # Painted dado and shaded plaster inside, so rooms read as indoors.
        spans = [(edges[i], edges[i + 1], 0, H - .2) for i in range(0, len(edges), 2)]
        spans += [(c - w / 2, c + w / 2, head, H - .2) for c, w, _, head in cuts]
        spans += [(c - w / 2, c + w / 2, 0, sill) for c, w, sill, _ in cuts if sill > 0]
        for lo, hi, y0, y1 in spans:
            if hi - lo < .02 or y1 - y0 < .02:continue
            mid, span = (lo + hi) / 2, hi - lo
            for ya, yb, col in ((y0, min(y1, 1.05), inner[0]), (max(y0, 1.05), y1, inner[1])):
                if yb - ya < .01:continue
                if axis == 0:box(mid, (ya + yb) / 2, fixed + sgn * (t / 2 + .01), span, yb - ya, .02, col, CAST, 2)
                else:box(fixed + sgn * (t / 2 + .01), (ya + yb) / 2, mid, .02, yb - ya, span, col, CAST, 2)


def roof(cx, cz, W, D, H, pitched, colour):
    """Ceiling, slab, then a tiled pitched roof or a flat roof with parapet."""
    box(cx, H - .1, cz, W - .5, .2, D - .5, (.58, .57, .54), CAST, 4)
    box(cx, H + .08, cz, W + .2, .16, D + .2, (.6, .6, .58), CAST, 4)
    if pitched:
        ridge = H + .16 + min(W, D) * .32
        if W >= D:
            for s in (-1, 1):
                a, b = (cx - W / 2 - .35, H + .16, cz + s * (D / 2 + .35)), (cx + W / 2 + .35, H + .16, cz + s * (D / 2 + .35))
                face([a, b, (b[0], ridge, cz), (a[0], ridge, cz)], tile, RUST, 2, (0, .8, s * .6))
                for k in range(int(W / .5)):
                    x = cx - W / 2 + .25 + .5 * k
                    tube((x, H + .2, cz + s * (D / 2 + .3)), (x, ridge - .02, cz), .03, (.74, .36, .24), segments=4)
            for s in (-1, 1):face([(cx + s * W / 2, H + .16, cz - D / 2), (cx + s * W / 2, H + .16, cz + D / 2), (cx + s * W / 2, ridge, cz)][:3] + [(cx + s * W / 2, ridge, cz)], colour)
        else:
            for s in (-1, 1):
                a, b = (cx + s * (W / 2 + .35), H + .16, cz - D / 2 - .35), (cx + s * (W / 2 + .35), H + .16, cz + D / 2 + .35)
                face([a, b, (cx, ridge, b[2]), (cx, ridge, a[2])], tile, RUST, 2, (s * .6, .8, 0))
            for s in (-1, 1):face([(cx - W / 2, H + .16, cz + s * D / 2), (cx + W / 2, H + .16, cz + s * D / 2), (cx, ridge, cz + s * D / 2), (cx, ridge, cz + s * D / 2)], colour)
        box(cx + W * .25, ridge + .3, cz, .5, 1.1, .5, stone, CAST, 1)
    else:
        for s in (-1, 1):
            box(cx, H + .4, cz + s * (D / 2 + .05), W + .2, .5, .14, colour, CAST, 3)
            box(cx + s * (W / 2 + .05), H + .4, cz, .14, .5, D + .2, colour, CAST, 3)
    # Gutter and down pipe.
    tube((cx - W / 2, H + .1, cz - D / 2 - .15), (cx + W / 2, H + .1, cz - D / 2 - .15), .05, (.4, .42, .42), segments=6)
    tube((cx + W / 2 - .2, 0, cz - D / 2 - .15), (cx + W / 2 - .2, H + .1, cz - D / 2 - .15), .05, (.4, .42, .42), segments=6)


def house(cx, cz, W, D, front, storeys=1, shop=False):
    """Walk-in house or shop. front: 'N','S','E','W' side facing the street."""
    entries.append((cx, cz, W, D, 'shop' if shop else 'house', front))
    H, t = 3.2, .25
    colour = rnd.choice(plasters)
    inner = ((.38, .44, .42), (.66, .63, .58)) if not shop else ((.5, .36, .3), (.7, .66, .58))
    x0, x1, z0, z1 = cx - W / 2, cx + W / 2, cz - D / 2, cz + D / 2
    door, wide = (1.4, 0, 2.2), (2.8, .45, 2.4)
    win = (1.3, 1.0, 2.1)
    def gaps(length, centre, entrance):
        n = max(1, int(length // 3.2))
        out = []
        for k in range(n):
            c = centre - length / 2 + (k + .5) * length / n
            out.append((round(c), ) + win)
        if entrance:
            mid = round(centre)
            out = [o for o in out if abs(o[0] - mid) > 1.8]
            out.append((mid,) + (wide if shop else door))
        return out
    back = {'N': 'S', 'S': 'N', 'E': 'W', 'W': 'E'}[front]
    sides = {'S': (0, z0 + t / 2, x0, x1, 1), 'N': (0, z1 - t / 2, x0, x1, -1),
             'W': (1, x0 + t / 2, z0 + t, z1 - t, 1), 'E': (1, x1 - t / 2, z0 + t, z1 - t, -1)}
    for name, (axis, fixed, a0, a1, sgn) in sides.items():
        length, centre = a1 - a0, (a0 + a1) / 2
        g_ = gaps(length, centre, name in (front, back))
        if name == back and shop:g_ = [o if o[3] != 2.4 else (o[0],) + door for o in g_]
        openings(axis, fixed, a0, a1, g_, H, t, colour, inner, sgn)
    # Enamel street names, brass drain collars and signs set into the street frontage.
    nx,nz = {'N':(0,1),'S':(0,-1),'E':(1,0),'W':(-1,0)}[front]
    fx,fz = cx+nx*W/2,cz+nz*D/2
    if shop:
        panel(10,fx+nx*1.41,2.63,fz+nz*1.41,1.90,.35,nx,nz,1.14)
    else:
        panel(6 if cz>10 else 7,fx+nx*.035,2.68,fz+nz*.035,1.28,.6,nx,nz,1.08)
    reach=(W if nz else D)/2-.34
    px,pz=fx+nx*.09-nz*reach,fz+nz*.09+nx*reach
    tube((px,.14,pz),(px,3.21*storeys,pz),.073,trim,segments=6,caps=False)
    for y in (.22,1.8,3.05):
        tube((px,y,pz),(px,y+.08,pz),.085,stone,segments=6,caps=False)
    # Partition with a doorway, across the long side.
    if max(W, D) > 8.5:
        if W >= D:openings(1, round(cx) - .5, z0 + t, z1 - t, [(round(cz), 1.2, 0, 2.1)], H, .2, colour, inner, 1)
        else:openings(0, round(cz) - .5, x0 + t, x1 - t, [(round(cx), 1.2, 0, 2.1)], H, .2, colour, inner, 1)
    box(cx, .015, cz, W - 2 * t, .03, D - 2 * t, (.5, .42, .34) if not shop else (.62, .6, .55), TIMBER if not shop else CAST, 2)
    # Furniture as cover: a table, a cupboard or shelving, a sofa or a counter.
    cover = []
    if shop:
        if W >= D:cover = [(cx - W * .15, cz + D * .15, 2.6, .7, 1.0, wood), (cx + W * .3, cz + D * .3, .5, 2.2, 1.9, (.4, .42, .44))]
        else:cover = [(cx + W * .15, cz - D * .15, .7, 2.6, 1.0, wood), (cx + W * .3, cz + D * .3, 2.2, .5, 1.9, (.4, .42, .44))]
    else:
        cover = [(cx - W * .22, cz - D * .18, 1.4, .8, .75, wood), (cx + W * .3, cz + D * .32, .6, 1.2, 1.85, (.42, .3, .2)),
                 (cx + W * .18, cz - D * .28, 1.8, .8, .8, (.3, .32, .4))]
    for x, z, w, d, h, c in cover:
        if abs(x - cx) < W / 2 - .8 and abs(z - cz) < D / 2 - .8:solid(x, z, w, d, h, c, TIMBER if c == wood else CAST)
        else:continue
        if h>1.5:
            # Twin doors, recessed panels, handles and a worn cornice on the cabinet.
            box(x,h,z,w+.06,.07,d+.06,wood,TIMBER,1.3)
            for s in (-1,1):
                for side in (-1,1):
                    box(x+s*w*.243,h*.51,z+side*(d/2+.018),w*.46,h-.19,.04,wood,TIMBER,1.2)
                    box(x+s*.071,h*.54,z+side*(d/2+.056),.022,.19,.037,stone,RUST,.35)
        elif w>1.75:
            for j in range(3):
                box(x+(j-1)*w/3,h-.03,z,w/3-.016,.15,d,stone,CAST,1.2,.06)
            box(x,h+.16,z+d*.38,w,.37,.18,c,CAST,2,.08)
        else:
            box(x,h,z,w+.08,.087,d+.08,wood,TIMBER,1.2,.04)
    if storeys==2:
        box(cx,H-.09,cz,W-.38,.22,D-.38,(.66,.65,.63),CAST,3)
    for s in (-1,1):
        box(cx,H-.26,cz+s*(D/2-.31),W-.49,.13,.14,wood,TIMBER,2)
        box(cx+s*(W/2-.31),H-.26,cz,.14,.13,D-.49,wood,TIMBER,2)
    box(cx,H-.24,cz,1.36,.1,.25,trim)
    box(cx,H-.30,cz,1.2,.04,.14,(2.3,2.2,1.9))
    if storeys == 2:
        # Upper storey: solid facade with windows, then the roof.
        y = H + .16
        box(cx, y + H / 2, cz, W, H, D, colour, CAST, 3, .02)
        box(cx, y + .05, cz, W + .12, .12, D + .12, stone, CAST, 2)
        for axis, fixed, a0, a1, sgn in sides.values():
            n = max(1, int((a1 - a0) // 3))
            for k in range(n):
                c = a0 + (k + .5) * (a1 - a0) / n
                tile = (12,14,15,12,13,14,12)[int(cx+cz+3*k+axis)%7]
                if axis == 0:
                    panel(tile,c,y+1.6,fixed-sgn*.154,1.1,1.4,0,-sgn,1.15)
                    box(c, y + .85, fixed + sgn * -.2, 1.3, .06, .2, trim)
                else:
                    panel(tile,fixed-sgn*.154,y+1.6,c,1.1,1.4,-sgn,0,1.15)
                    box(fixed + sgn * -.2, y + .85, c, .2, .06, 1.3, trim)
        if front in 'NS':
            zf = z1 if front == 'N' else z0
            s = 1 if front == 'N' else -1
            box(cx, y + .1, zf + s * .55, min(4, W - 1), .12, 1.0, stone, CAST, 2)
            for k in range(9):tube((cx - 1.8 + .45 * k, y + .16, zf + s * 1.0), (cx - 1.8 + .45 * k, y + 1.1, zf + s * 1.0), .015, trim, segments=4)
            box(cx, y + 1.1, zf + s * 1.0, min(4, W - 1), .04, .05, trim)
        roof(cx, cz, W, D, y + H, rnd.random() < .7, colour)
        # The ground-floor ceiling is the slab.
        roofs.append((cx, cz, W - 2 * t, D - 2 * t, H - .2))
    else:
        roof(cx, cz, W, D, H, rnd.random() < .6, colour)
        roofs.append((cx, cz, W - 2 * t, D - 2 * t, H - .2))
    if shop:
        # Striped awning and a sign over the shop front.
        s = {'N': (0, 1), 'S': (0, -1), 'E': (1, 0), 'W': (-1, 0)}[front]
        ex, ez = cx + s[0] * (W / 2 + .7), cz + s[1] * (D / 2 + .7)
        for k in range(6):
            col = (1.2, .3, .2) if k % 2 else (1.2, 1.15, 1.05)
            if s[1]:box(ex - 1.5 + .5 * k + .25, 2.75, ez, .5, .06, 1.4, col)
            else:box(ex, 2.75, ez - 1.5 + .5 * k + .25, 1.4, .06, .5, col)


def facade(cx, cz, W, D, storeys):
    """Solid town house for the skyline: storeys of windows, balconies, a roof."""
    colour = rnd.choice(plasters)
    H = 3.1 * storeys
    solid(cx, cz, W, D, H, colour, CAST, 3)
    box(cx, .4, cz, W + .04, .8, D + .04, stone, CAST, 2)
    for f in range(storeys):
        y = .9 + 3.1 * f
        for axis, n_len in ((0, W), (1, D)):
            n = max(1, int(n_len // 2.8))
            for k in range(n):
                c = (cx if axis == 0 else cz) - n_len / 2 + (k + .5) * n_len / n
                for s in (-1, 1):
                    if axis == 0:
                        panel(12+(k+f)%4,c,y+1,cz+s*(D/2+.024),1,1.5 if f else 2.2,0,s)
                        box(c, y + .2, cz + s * (D / 2 + .08), 1.2, .06, .16, trim)
                    else:
                        panel(12+(k+f)%4,cx+s*(W/2+.024),y+1,c,1,1.5 if f else 2.2,s,0)
                        box(cx + s * (W / 2 + .08), y + .2, c, .16, .06, 1.2, trim)
    roof(cx, cz, W, D, H, rnd.random() < .65, colour)


def warehouse(cx, cz, W, D):
    """Open shed with a large door, high roof on trusses and stacked crates inside."""
    entries.append((cx, cz, W, D, 'warehouse', 'S'))
    H, t = 6.0, .3
    sides = {'S': (0, cz - D / 2 + t / 2, cx - W / 2, cx + W / 2), 'N': (0, cz + D / 2 - t / 2, cx - W / 2, cx + W / 2),
             'W': (1, cx - W / 2 + t / 2, cz - D / 2 + t, cz + D / 2 - t), 'E': (1, cx + W / 2 - t / 2, cz - D / 2 + t, cz + D / 2 - t)}
    metal = (.72, .76, .74)
    for name, (axis, fixed, a0, a1) in sides.items():
        mid = round((a0 + a1) / 2)
        gaps = [(mid, 4.0, 0, 4.4)] if name in 'SN' else [(mid, 1.4, 0, 2.2), (mid - 5, 1.6, 1.6, 2.6), (mid + 5, 1.6, 1.6, 2.6)]
        openings(axis, fixed, a0, a1, gaps, H, t, metal, ((.4, .42, .4), (.52, .54, .5)), 1 if name in 'SW' else -1)
    box(cx, .015, cz, W - .6, .03, D - .6, (.6, .6, .58), CAST, 3)
    for k in range(int(W // 4) + 1):
        x = cx - W / 2 + .5 + k * (W - 1) / int(W // 4)
        box(x, H - .3, cz, .14, .3, D - .6, (.3, .3, .3))
    box(cx, H + .1, cz, W + .4, .2, D + .4, metal, SHUTTER, 4)
    for x, z, h in ((cx - W * .25, cz + D * .2, 2.4), (cx + W * .2, cz - D * .15, 1.2), (cx + W * .28, cz + D * .25, 1.8)):
        solid(x, z, 2.4, 1.6, h, (.55, .42, .28), TIMBER, 1)
    for k in range(3):box(cx - W * .3 + k * 1.2, H - .5, cz, .25, .06, 1.2, (2.2, 2.1, 1.8))
    roofs.append((cx, cz, W - 2 * t, D - 2 * t, H - .35))


# ---------------------------------------------------------------- street furniture
def car(x, z, along_z, colour, burnt=False):
    L, Wd, Hh = 4.3, 1.8, 1.45
    w, d = (Wd, L) if along_z else (L, Wd)
    walls.append((x, z, w, d, Hh))
    body = (.16, .14, .12) if burnt else colour
    box(x, .55, z, w, .55, d, body, RUST if burnt else WHITE, 1, .08)
    cw, cd = (Wd * .9, L * .5) if along_z else (L * .5, Wd * .9)
    box(x, 1.12, z + (-.15 if along_z else 0), cw, .6, cd, body, WHITE, 1, .12)
    gl = (.06, .06, .06) if burnt else glass
    if along_z:
        box(x, 1.14, z - .15, cw + .02, .44, cd - .3, gl)
        box(x, 1.14, z - .15, cw - .3, .44, cd + .02, gl)
    else:
        box(x, 1.14, z, cw + .02, .44, cd - .3, gl)
        box(x, 1.14, z, cw - .3, .44, cd + .02, gl)
    for sx in (-1, 1):
        for sz in (-1, 1):
            px, pz = (x + sx * (Wd / 2 - .05), z + sz * (L / 2 - .8)) if along_z else (x + sx * (L / 2 - .8), z + sz * (Wd / 2 - .05))
            if along_z:tube((px - .12 * sx, .33, pz), (px + .08 * sx, .33, pz), .33, (.08, .08, .08), segments=10)
            else:tube((px, .33, pz - .12 * sz), (px, .33, pz + .08 * sz), .33, (.08, .08, .08), segments=10)
    if not burnt:
        for s in (-1, 1):
            if along_z:box(x, .62, z + s * (L / 2 + .01), Wd * .8, .12, .02, (1.6, 1.5, 1.2) if s > 0 else (1.4, .2, .15))
            else:box(x + s * (L / 2 + .01), .62, z, .02, .12, Wd * .8, (1.6, 1.5, 1.2) if s > 0 else (1.4, .2, .15))


def tree(x, z):
    walls.append((x, z, .45, .45, 5))
    h = rnd.uniform(4.2, 6)
    tube((x, 0, z), (x + rnd.uniform(-.2, .2), h, z), .2, (.34, .27, .2), segments=8, r2=.12)
    for k in range(5):
        r = rnd.uniform(1.1, 1.8)
        cx, cy, cz = x + rnd.uniform(-1, 1), h + rnd.uniform(-.4, .9), z + rnd.uniform(-1, 1)
        green = (rnd.uniform(.3, .42), rnd.uniform(.5, .66), rnd.uniform(.22, .32))
        lat, lon = 5, 8
        for i in range(lat):
            for j in range(lon):
                def p(a, b):
                    t, f = pi * a / lat, 2 * pi * b / lon
                    return (cx + r * sin(t) * cos(f), cy + r * .8 * cos(t), cz + r * sin(t) * sin(f))
                face([p(i, j), p(i, j + 1), p(i + 1, j + 1), p(i + 1, j)], tuple(c * (1 - .3 * i / lat) for c in green), SAND, 1)
    box(x, .03, z, 1.6, .06, 1.6, (.55, .45, .35), SAND, 1)


def lamp(x, z, arm):
    walls.append((x, z, .3, .3, 6))
    tube((x, 0, z), (x, 6.2, z), .09, (.25, .27, .28), segments=8, r2=.06)
    tube((x, 6.1, z), (x + arm[0] * 1.3, 6.3, z + arm[1] * 1.3), .05, (.25, .27, .28), segments=6)
    box(x + arm[0] * 1.4, 6.2, z + arm[1] * 1.4, .55, .14, .3, (.3, .3, .3))
    box(x + arm[0] * 1.4, 6.12, z + arm[1] * 1.4, .45, .03, .22, (1.6, 1.5, 1.2))


def pole(x, z):
    walls.append((x, z, .32, .32, 8))
    tube((x, 0, z), (x, 8.5, z), .14, (.36, .28, .2), TIMBER, 8, r2=.11)
    box(x, 8, z, 1.6, .12, .12, (.36, .28, .2), TIMBER, 1)
    for s in (-1, 1):tube((x + s * .7, 8.06, z), (x + s * .7, 8.2, z), .04, (.8, .8, .78), segments=6)


def garden_wall(x0, z0, x1, z1, h=1.15):
    w, d = max(abs(x1 - x0), .3), max(abs(z1 - z0), .3)
    solid((x0 + x1) / 2, (z0 + z1) / 2, w, d, h, stone, CAST, 1.5)
    box((x0 + x1) / 2, h + .04, (z0 + z1) / 2, w + .08, .08, d + .08, (.66, .64, .6), CAST, 1)


def sandbags(x, z, along_z, n=5):
    w, d = (.7, n * .6) if along_z else (n * .6, .7)
    walls.append((x, z, w, d, .95))
    for row in range(3):
        for k in range(n):
            off = -n * .3 + .3 + k * .6 + (.15 if row % 2 else 0)
            if off > n * .3 - .2:continue
            px, pz = (x, z + off) if along_z else (x + off, z)
            box(px, .16 + row * .3, pz, .55 if not along_z else .62, .3, .62 if not along_z else .55, (.62, .56, .42), SAND, 1, .1)


def dumpster(x, z):
    solid(x, z, 1.9, 1.1, 1.3, (.25, .38, .3), RUST, 1)
    box(x, 1.35, z - .05, 1.95, .08, 1.2, (.16, .2, .18))


# ---------------------------------------------------------------- the town
def build():
    g.model = 100
    streets()
    houses = 0
    # Block columns either side of the avenue and the side streets, rows between cross streets.
    columns = [(-90, -55), (-45, -10), (10, 45), (55, 90)]
    rows = [(-112, -86), (-74, -36), (-24, 14), (26, 64), (76, 114), (126, 140)]
    for ci, (xa, xb) in enumerate(columns):
        for ri, (za, zb) in enumerate(rows):
            if ri == 2 and ci in (1, 2):continue   # the square
            # Frontages: the side of the block nearest the avenue gets walk-in buildings.
            inner_x = xb if xa < 0 else xa
            outer_x = xa if xa < 0 else xb
            face_in = 'E' if xa < 0 else 'W'
            face_out = 'W' if xa < 0 else 'E'
            z = za + 1.5
            while z < zb - 7:
                W_along = rnd.choice([8, 9, 10, 11])
                D_deep = rnd.choice([7, 8, 9])
                if z + W_along > zb - 1:break
                cx = inner_x - (D_deep / 2 + 1.5) * (1 if xa < 0 else -1)
                cz = z + W_along / 2
                kind = rnd.random()
                if houses < 11 and kind < .45:
                    house(round(cx * 2) / 2, round(cz * 2) / 2, D_deep, W_along, face_in, 2 if rnd.random() < .45 else 1, kind < .16)
                    houses += 1
                else:
                    facade(cx, cz, D_deep, W_along, rnd.choice([2, 2, 3]))
                z += W_along + rnd.choice([2.5, 3, 4])
            # Outer frontage: skyline facades, a warehouse now and then.
            z = za + 1
            while z < zb - 6:
                W_along = rnd.choice([9, 10, 12])
                D_deep = rnd.choice([8, 10])
                if z + W_along > zb - 1:break
                cx = outer_x + (D_deep / 2 + 1.5) * (1 if xa < 0 else -1)
                if ri in (1, 3) and ci in (0, 3) and z == za + 1 and zb - za > 30:
                    warehouse(round(cx), round(z + 8), 14, 16)
                    z += 18
                    continue
                facade(cx, z + W_along / 2, D_deep, W_along, rnd.choice([2, 3, 3]))
                z += W_along + rnd.choice([2, 3])
            # Back gardens: low walls to vault, a tree, a dumpster.
            mx = (xa + xb) / 2
            garden_wall(mx, za + 6, mx, zb - 6)
            tree(mx + rnd.uniform(-4, 4), (za + zb) / 2 + rnd.uniform(-6, 6))
            if rnd.random() < .5:dumpster(mx + 3, za + 4)
    # The square: fountain, benches, trees, a war memorial and a barricade.
    solid(0, 20, 5, 5, .7, stone, CAST, 1.5)
    tube((0, .7, 20), (0, 2.4, 20), .35, stone, CAST, 10)
    tube((0, .69, 20), (0, .71, 20), 2.2, (.42, .52, .6), WHITE, 16)
    for x, z in ((-16, 8), (16, 8), (-16, 32), (16, 32)):tree(x, z)
    solid(-12, 20, .6, 2.2, .5, wood, TIMBER, 1)
    solid(12, 20, .6, 2.2, .5, wood, TIMBER, 1)
    solid(0, 36, 2, 2, 3.2, stone, CAST, 1)
    for k in range(4):sandbags(-6 + 4 * k, 2, False, 4)
    # Parked and burnt cars along the kerbs, lamps and poles with cables.
    colours = [(.7, .1, .08), (.15, .25, .45), (.85, .85, .82), (.2, .2, .22), (.35, .45, .3), (.75, .6, .2)]
    for z in range(NEAR + 14, FAR - 12, 15):
        if any(abs(z - c) < 9 for c in CROSS):continue
        for s in (-1, 1):
            if rnd.random() < .4:car(s * 5.4, z + rnd.uniform(-2, 2), True, rnd.choice(colours), rnd.random() < .25)
        for x in SIDE:
            if rnd.random() < .25:car(x + rnd.choice([-2.6, 2.6]), z + rnd.uniform(-3, 3), True, rnd.choice(colours), rnd.random() < .3)
    for c in CROSS:
        for x in range(-82, 83, 18):
            if abs(x) < 12 or any(abs(x - sx) < 6 for sx in SIDE):continue
            if rnd.random() < .25:car(x + rnd.uniform(-2, 2), c + rnd.choice([-3.4, 3.4]), False, rnd.choice(colours), rnd.random() < .3)
    poles = []
    for z in range(NEAR + 10, FAR - 8, 24):
        for s in (-1, 1):
            if any(abs(z - c) < 7 for c in CROSS):continue
            lamp(s * 8.4, z, (-s, 0))
        x = SIDE[1] + 5.3
        pole(x, z)
        poles.append((x, z))
    for (ax, az), (bx, bz) in zip(poles, poles[1:]):
        for s in (-1, 1):cable((ax + s * .7, 8.15, az), (bx + s * .7, 8.15, bz), .9)
    # Barricades of the fighting: sandbags across streets, rubble.
    for x, z, along in ((-50, -55, False), (50, 45, False), (0, -55, False), (0, 95, False), (-24, 70, True), (30, -30, True)):
        sandbags(x - 2, z, along, 5)
        sandbags(x + 3, z + 1.5, along, 4)
    for _ in range(18):
        x, z = rnd.uniform(-80, 80), rnd.uniform(NEAR + 10, FAR - 10)
        if any(abs(x - w[0]) < w[2] / 2 + 2 and abs(z - w[1]) < w[3] / 2 + 2 for w in walls):continue
        for k in range(6):
            box(x + rnd.uniform(-1, 1), .15, z + rnd.uniform(-1, 1), rnd.uniform(.3, .8), rnd.uniform(.15, .4), rnd.uniform(.3, .7), stone, CAST, 1, .05)
    # Town limits: a stone wall all round and the hills beyond.
    for s in (-1, 1):
        solid(s * (HALF - .6), 14, .8, FAR - NEAR - 2, 4, stone, CAST, 2)
        solid(0, (NEAR + .6) if s < 0 else (FAR - .6), 2 * HALF - 2, .8, 4, stone, CAST, 2)
    for k in range(32):
        a = 2 * pi * k / 32
        r = 230
        x, z = r * cos(a), 14 + r * 1.2 * sin(a)
        h = rnd.uniform(18, 40)
        face([(x - 40 * sin(a), 0, z + 40 * cos(a)), (x + 40 * sin(a), 0, z - 40 * cos(a)), (x, h, z), (x, h, z)], (.42, .5, .4), SAND, 6)
    ground()
    assert len(walls) <= 600, len(walls)
    assert len(roofs) <= 48, len(roofs)
    print('town: walls', len(walls), 'roofs', len(roofs), 'walk-in houses', houses)
