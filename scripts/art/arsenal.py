"""Six original weapons added in 0.4.1, each with a separate moving part.

Same datum as armory.py: bore along +Z, sight line at y=.099 for aiming down sights,
pistol grip near z=.31. Bodies use models 25-29 and 38, moving parts 46-49, 58, 59.
"""
from geometry import box, tube, face, sin, cos, pi
import geometry as g
from armory import block, rod, sleeve, oxide, steel, rubber, rim, brass

BODIES = (25, 26, 27, 28, 29, 38)
PARTS = (46, 47, 48, 49, 58, 59)
olive = (.33, .36, .27)
sand = (.62, .55, .41)
walnut = (.42, .25, .13)
graphite = (.16, .17, .18)
blued = (.2, .22, .26)
glass = (.25, .36, .42)


def lens(z, r, y=.099, n=20):
    """Sky-tinted glass disc. Kept in its own model, hidden when aiming through it."""
    for i in range(n):
        a, b = 2 * i * pi / n, 2 * (i + 1) * pi / n
        k = .78 if i % 2 else .9
        face([(0, y, z), (r * cos(a), y + r * sin(a), z), (r * cos(b), y + r * sin(b), z), (0, y, z)],
             tuple(c * k for c in glass), g.SKY, .2, (0, 0, -1))


def scope(z0, z1, r, bell, y=.099, turrets=True, glass_model=None):
    """Tube, objective and ocular bells, turrets; the glass goes to glass_model."""
    sleeve(0, y, z0 + .05, z1 - .06, r, .004, oxide)
    sleeve(0, y, z1 - .06, z1, bell, .005, oxide)
    sleeve(0, y, z0, z0 + .05, bell * .92, .005, rubber)
    for z in (z0 + .052, z1 - .062):
        sleeve(0, y, z - .004, z + .004, r + .004, .003, steel)
    if glass_model:
        body = g.model
        g.model = glass_model
        lens(z0 + .002, bell * .8, y)
        lens(z1 - .004, bell * .8, y)
        g.model = body
    if turrets:
        mid = (z0 + z1) / 2
        rod((0, y + r, mid), (0, y + r + .026, mid), .014, steel, 20)
        rod((0, y + r + .026, mid), (0, y + r + .03, mid), .012, rubber, 20)
        rod((r, y, mid), (r + .026, y, mid), .014, steel, 20)
        rod((r + .026, y, mid), (r + .03, y, mid), .012, rubber, 20)
        for i in range(16):
            a = i * pi / 8
            rod((.0145 * cos(a), y + r + .006, mid + .0145 * sin(a)),
                (.0145 * cos(a), y + r + .024, mid + .0145 * sin(a)), .0012, rim, 4)
        rod((-r, y, mid), (-r - .018, y, mid), .012, oxide, 16)


def rings(zs, r, y=.099):
    for z in zs:
        block(0, y - r - .012, z, .03, .022, .02, oxide)
        sleeve(0, y, z - .01, z + .01, r + .006, .006, steel)
        for s in (-1, 1):
            rod((s * (r + .004), y - .004, z), (s * (r + .012), y - .004, z), .004, rim, 8)


def rail(z0, z1, y, w=.03):
    block(0, y, (z0 + z1) / 2, w, .008, z1 - z0, rubber)
    n = int((z1 - z0) / .01)
    for i in range(n):
        block(0, y + .0055, z0 + .005 + .01 * i, w * .92, .004, .005, steel, .0005)


def rounded(w, h, r, n=3):
    """Rounded rectangle, counter-clockwise, as (u, v) offsets."""
    r = min(r, w / 2 - 1e-4, h / 2 - 1e-4)
    out = []
    for su, sv, a0 in ((1, 1, 0), (-1, 1, pi / 2), (-1, -1, pi), (1, -1, 1.5 * pi)):
        cu, cv = su * (w / 2 - r), sv * (h / 2 - r)
        for k in range(n + 1):
            a = a0 + k * (pi / 2) / n
            out.append((cu + r * cos(a), cv + r * sin(a)))
    return out


def section(centre, u, v, shape):
    return [tuple(centre[i] + a * u[i] + b * v[i] for i in range(3)) for a, b in shape]


def loft(rings, c, mat=9, scale=.21, caps=True):
    """Skin consecutive rings (same point count, each ring counter-clockwise seen from where
    the loft is heading). Smooth sides instead of stacked blocks."""
    m = len(rings[0])
    for r0, r1 in zip(rings, rings[1:]):
        for k in range(m):
            face([r0[k], r0[(k + 1) % m], r1[(k + 1) % m], r1[k]], c, mat, scale)
    if caps:
        for ring, flip in ((rings[0], True), (rings[-1], False)):
            cx = tuple(sum(p[i] for p in ring) / m for i in range(3))
            for k in range(m):
                pts = [cx, ring[(k + 1) % m], ring[k], cx]
                face(pts[::-1] if not flip else pts, c, mat, scale)


def grip(z, y=-.06, c=rubber, tilt=.012, width=.034, depth=.05, length=.095):
    """A moulded pistol grip: one smooth piece with a palm swell, finger grooves at the
    front and stippled panels on the sides."""
    rings = []
    steps = 9
    for i in range(steps + 1):
        t = i / steps
        cy, cz = y + .004 - length * t, z - tilt * 7 * .7 * t
        swell = 1 + .07 * sin(pi * min(1, t * 1.25))
        groove = .0035 * max(0, sin(t * 3 * pi * 1.0)) if .15 < t < .85 else 0
        shape = rounded(width * swell, depth * swell - groove, .011, 3)
        rings.append(section((0, cy, cz), (1, 0, 0), (0, 0, 1), shape))
    loft(rings[::-1], c)
    for s in (-1, 1):
        for i in range(1, steps - 1):
            t = i / steps
            cy, cz = y + .004 - length * t, z - tilt * 7 * .7 * t
            for k in range(3):
                block(s * (width * .5 + .0004), cy - .004, cz - .012 + k * .012, .0008, .006, .008, tuple(v * .75 for v in c), .0002)


def guard(z, y=-.045):
    rod((0, y, z - .03), (0, y - .03, z - .022), .003, steel, 8)
    rod((0, y - .03, z - .022), (0, y - .032, z + .035), .003, steel, 8)
    rod((0, y - .032, z + .035), (0, y, z + .045), .003, steel, 8)
    rod((0, y + .004, z), (0, y - .018, z + .006), .0035, rim, 8)


def meridian():
    """Méridien 50: anti-materiel bolt rifle with skeleton stock and heavy brake."""
    g.model = BODIES[0]
    # Skeleton stock, cheek riser and recoil pad.
    block(0, -.03, .012, .05, .17, .024, rubber, .008)
    block(0, -.03, .03, .056, .16, .012, graphite, .004)
    rod((0, .04, .03), (0, .03, .23), .011, graphite, 12)
    rod((0, -.098, .03), (0, -.05, .21), .011, graphite, 12)
    rod((0, -.02, .03), (0, .0, .2), .006, steel, 8)
    block(0, .062, .12, .036, .022, .13, rubber, .008)
    for i in range(4):rod((-.02, .06, .08 + .03 * i), (.02, .06, .08 + .03 * i), .003, steel, 6)
    block(0, -.105, .09, .03, .03, .05, rubber, .008)
    # Receiver, bolt shroud, ejection port.
    block(0, .005, .37, .074, .092, .3, blued, .01)
    block(0, .057, .37, .064, .012, .3, oxide)
    rail(.24, .54, .068, .036)
    rod((0, .004, .215), (0, .004, .24), .03, blued, 20)
    block(.038, .02, .4, .004, .03, .09, graphite)
    rod((.03, .02, .3), (.072, .002, .3), .006, steel, 10)
    for k, r in enumerate((.016, .014, .012)):
        rod((.072 + k * .008, .002 - k * .004, .3), (.08 + k * .008, -.002 - k * .004, .3), r, graphite if k != 1 else rubber, 16)
    for s in (-1, 1):
        for z in (.27, .33, .42, .48):
            rod((s * .037, -.02, z), (s * .041, -.02, z), .005, steel, 10)
            rod((s * .041, -.02, z), (s * .042, -.02, z), .0025, rim, 6)
    grip(.31, -.055, rubber, .018)
    guard(.35)
    # Square handguard with cooling slots and a folded bipod.
    block(0, .0, .7, .07, .07, .32, graphite, .008)
    for i in range(11):
        z = .57 + i * .026
        for s in (-1, 1):block(s * .0352, .005, z, .002, .034, .014, rubber)
        block(0, -.0352, z, .04, .002, .014, rubber)
    rail(.55, .85, .04, .03)
    for s in (-1, 1):
        rod((s * .02, -.04, .84), (s * .03, -.05, .6), .007, steel, 8)
        rod((s * .03, -.05, .6), (s * .03, -.052, .575), .011, rubber, 10)
    block(0, -.042, .845, .05, .014, .03, steel)
    # Fluted barrel and three-port brake.
    rod((0, .004, .85), (0, .004, 1.22), .019, blued, 20)
    for i in range(8):
        a = i * pi / 4
        rod((.019 * cos(a), .004 + .019 * sin(a), .88), (.019 * cos(a), .004 + .019 * sin(a), 1.17), .0035, oxide, 6)
    block(0, .004, 1.27, .056, .044, .1, blued, .008)
    for k in range(3):
        z = 1.235 + k * .03
        for s in (-1, 1):block(s * .0285, .004, z, .002, .028, .016, rubber)
    rod((0, .004, 1.318), (0, .004, 1.322), .012, rubber, 16)
    scope(.19, .56, .028, .045, glass_model=87)
    rings((.27, .47), .028)
    g.model = PARTS[0]
    block(0, -.095, .43, .052, .11, .1, graphite, .008)
    block(0, -.152, .43, .058, .012, .106, rubber)
    for i in range(5):block(.027, -.07 - .018 * i, .43, .002, .01, .08, steel)
    rod((0, -.038, .4), (0, -.038, .46), .011, brass, 10)


def vigie():
    """Vigie 7: semi-automatic marksman rifle, adjustable stock, 10-round box."""
    g.model = BODIES[1]
    block(0, -.01, .07, .05, .13, .05, sand, .009)
    block(0, -.07, .03, .046, .05, .024, rubber, .006)
    block(0, .05, .1, .036, .024, .12, rubber, .007)
    for i in range(6):block(0, .065, .05 + .02 * i, .03, .003, .006, steel)
    rod((0, -.005, .1), (0, -.005, .24), .016, oxide, 16)
    block(0, -.045, .17, .03, .04, .06, sand, .006)
    block(0, .004, .35, .064, .07, .23, sand, .009)
    block(0, .045, .35, .06, .014, .23, oxide)
    rail(.24, .62, .055, .03)
    grip(.32, -.05, rubber)
    guard(.355)
    block(.034, .015, .37, .003, .022, .07, graphite)
    rod((.034, .03, .32), (.052, .03, .31), .0045, steel, 8)
    rod((0, .006, .47), (0, .006, .78), .03, oxide, 14)
    for i in range(13):
        z = .49 + i * .022
        for s in (-1, 1):block(s * .03, .006, z, .003, .022, .01, rubber)
    rod((0, .006, .78), (0, .006, .94), .011, steel, 20)
    sleeve(0, .006, .93, .985, .016, .006, oxide)
    for z in (.94, .955, .97):
        for s in (-1, 1):block(s * .016, .006, z, .002, .01, .006, rubber)
    scope(.25, .5, .022, .032, glass_model=88)
    rings((.3, .44), .022)
    g.model = PARTS[1]
    block(0, -.09, .42, .036, .1, .06, oxide, .006)
    block(0, -.142, .42, .04, .01, .064, rubber)
    for i in range(4):block(.019, -.065 - .02 * i, .42, .002, .008, .04, steel)


def granit():
    """Granit 20: full-power battle rifle, polymer furniture, reflex sight."""
    g.model = BODIES[2]
    block(0, -.015, .09, .052, .13, .12, olive, .012)
    block(0, -.04, .015, .056, .15, .02, rubber, .008)
    block(0, .03, .11, .04, .02, .12, olive, .007)
    block(0, .006, .36, .07, .078, .25, oxide, .009)
    block(0, -.02, .36, .072, .03, .25, olive, .008)
    rail(.24, .52, .052, .03)
    grip(.31, -.055, olive)
    guard(.35)
    rod((.035, .028, .3), (.06, .036, .44), .006, steel, 10)
    rod((.06, .036, .44), (.064, .036, .455), .008, rubber, 10)
    for s in (-1, 1):
        for z in (.28, .42):
            rod((s * .035, -.02, z), (s * .04, -.02, z), .005, steel, 10)
    block(0, .0, .6, .068, .066, .22, olive, .012)
    for i in range(9):
        z = .51 + i * .022
        for s in (-1, 1):block(s * .0342, .004, z, .002, .02, .011, rubber)
    rod((0, .004, .7), (0, .004, .86), .013, steel, 18)
    rod((0, .035, .62), (0, .035, .72), .007, steel, 10)
    block(0, .035, .74, .02, .03, .016, oxide)
    sleeve(0, .004, .86, .92, .019, .007, oxide)
    for i in range(6):
        a = i * pi / 3
        rod((.019 * cos(a), .004 + .019 * sin(a), .875), (.019 * cos(a), .004 + .019 * sin(a), .905), .003, rubber, 4)
    # Reflex sight: hood, glass, adjustment knob.
    block(0, .066, .33, .04, .018, .07, oxide, .004)
    for s in (-1, 1):block(s * .02, .099, .34, .006, .05, .05, oxide, .002)
    block(0, .126, .34, .046, .006, .05, oxide)
    g.model = 89
    face([(-.017, .074, .35), (.017, .074, .35), (.017, .122, .35), (-.017, .122, .35)], glass, g.SKY, .2, (0, 0, -1))
    g.model = BODIES[2]
    rod((.023, .09, .33), (.034, .09, .33), .008, steel, 14)
    g.model = PARTS[2]
    block(0, -.095, .44, .048, .12, .08, oxide, .007)
    block(0, -.158, .445, .052, .012, .086, rubber)
    for i in range(6):block(0, -.06 - .016 * i, .401, .044, .008, .002, steel)
    rod((0, -.035, .42), (0, -.035, .46), .006, brass, 8)


def aiguille():
    """Aiguille 15: polymer-frame service pistol with steel slide. Smooth lofted slide,
    frame and grip, slide serrations, ejection port with the barrel hood, dovetail sights,
    tritium front dot, controls."""
    g.model = BODIES[3]
    X, Y, Z = (1, 0, 0), (0, 1, 0), (0, 0, 1)
    # Slide: rounded top edges, a dehorned nose, slightly narrower at the muzzle.
    stations = ((.255, .029, .044, 0), (.258, .03, .044, 0), (.47, .03, .044, 0), (.481, .028, .041, .0015), (.487, .025, .036, .003))
    rings = []
    for z, w, h, drop in stations:
        rings.append(section((0, .055 - drop, z), X, Y, rounded(w, h, .0065, 4)))
    loft(rings, blued)
    # Rear and front serrations: shallow angled cuts down each flank.
    for s in (-1, 1):
        for k in range(8):
            z = .262 + k * .0042
            block(s * .0152, .056, z, .0012, .03, .0016, graphite, .0002)
        for k in range(5):
            z = .445 + k * .0042
            block(s * .0152, .058, z, .0012, .024, .0016, graphite, .0002)
    # Ejection port on the right with the barrel hood showing.
    block(.0105, .072, .36, .01, .0085, .045, (.06, .06, .065), .0005)
    block(.004, .072, .36, .014, .0088, .043, (.55, .5, .38), .001)
    # Sights: dovetailed rear with a notch, front post with a glowing dot.
    for s in (-1, 1):block(s * .0055, .083, .272, .006, .011, .012, oxide, .001)
    block(0, .079, .272, .02, .004, .012, oxide, .001)
    block(0, .084, .47, .004, .011, .007, oxide, .001)
    box(0, .0875, .4665, .0022, .0022, .0006, (2.4, 2.2, .7))
    for s in (-1, 1):box(s * .004, .0875, .2655, .0016, .0016, .0005, (2.2, 2.0, .7))
    # Muzzle: crown and bore.
    rod((0, .055, .487), (0, .055, .4875), .0068, steel, 16)
    rod((0, .055, .4874), (0, .055, .488), .0045, (.02, .02, .02), 12)
    # Frame under the slide: dust cover with a short rail, rounded nose.
    frame = []
    for z, w, h in ((.265, .027, .03), (.44, .028, .03), (.47, .026, .028), (.478, .022, .024)):
        frame.append(section((0, .02, z), X, Y, rounded(w, h, .006, 3)))
    loft(frame, graphite)
    rail(.42, .465, .004, .022)
    # Trigger guard: a smooth loop with a squared front, and a curved trigger.
    loop = [(.335, -.002), (.333, -.018), (.345, -.027), (.37, -.028), (.388, -.024), (.39, -.008), (.385, .004)]
    for (z0, y0), (z1, y1) in zip(loop, loop[1:]):rod((0, y0, z0), (0, y1, z1), .0042, graphite, 10)
    blade = [(.352, .008), (.354, -.002), (.351, -.011), (.346, -.017)]
    for (z0, y0), (z1, y1) in zip(blade, blade[1:]):rod((0, y0, z0), (0, y1, z1), .0034, steel, 8)
    # Grip with beavertail, magwell, controls.
    grip(.305, .016, graphite, .006, .03, .05, .1)
    beaver = [section((0, .03, z), X, Y, rounded(w, .012, .005, 3)) for z, w in ((.236, .018), (.25, .026), (.266, .027))]
    loft(beaver, graphite)
    block(0, -.086, .265, .034, .008, .056, graphite, .004)
    block(-.0155, .035, .33, .003, .006, .03, steel, .001)          # slide stop
    block(-.0155, .028, .4, .003, .005, .012, steel, .001)          # takedown lever
    rod((-.0158, .008, .322), (-.018, .008, .322), .0042, steel, 10)  # magazine release
    g.model = PARTS[3]
    block(0, -.098, .262, .027, .014, .054, graphite, .005)
    block(0, -.091, .262, .025, .004, .05, rubber, .002)
    rod((0, -.012, .3), (0, -.012, .31), .005, brass, 8)


def taureau():
    """Taureau 6: heavy six-shot revolver with walnut grip, swing-out cylinder.
    Lofted frame and top strap, full-length underlug, ventilated rib, smooth walnut grip
    with a rounded butt, hammer with a checkered spur."""
    g.model = BODIES[4]
    X, Y, Z = (1, 0, 0), (0, 1, 0), (0, 0, 1)
    # Frame window around the cylinder: rear wall, bottom, top strap, front post.
    loft([section((0, .04, z), X, Y, rounded(.032, h, .008, 3)) for z, h in ((.272, .062), (.29, .07), (.3, .07))], blued)
    loft([section((0, .009, z), X, Y, rounded(.03, .02, .006, 3)) for z in (.3, .378)], blued)
    loft([section((0, .078, z), X, Y, rounded(.026, .014, .006, 3)) for z in (.3, .378)], blued)
    loft([section((0, .045, z), X, Y, rounded(.03, .072, .008, 3)) for z in (.376, .39)], blued)
    # Barrel, underlug and rib.
    rod((0, .055, .388), (0, .055, .545), .0115, blued, 24)
    loft([section((0, .034, z), X, Y, rounded(.02, .022, .007, 3)) for z in (.388, .54, .545)], blued)
    loft([section((0, .071, z), X, Y, rounded(.012, .008, .003, 2)) for z in (.386, .545)], blued)
    for k in range(9):block(0, .0758, .4 + k * .016, .0105, .002, .008, (.05, .05, .055), .0005)
    rod((0, .055, .545), (0, .055, .5455), .0085, steel, 16)
    rod((0, .055, .5452), (0, .055, .546), .0055, (.02, .02, .02), 12)
    rod((0, .033, .39), (0, .033, .535), .0045, steel, 10)
    # Sights: red insert front ramp, adjustable rear.
    block(0, .086, .53, .005, .016, .02, oxide, .001)
    box(0, .0925, .534, .0032, .004, .006, (2.1, .5, .15))
    block(0, .089, .292, .014, .008, .016, oxide, .001)
    for sx in (-1, 1):block(sx * .004, .093, .29, .004, .006, .01, oxide, .001)
    # Hammer with a checkered spur.
    rod((0, .066, .276), (0, .094, .262), .0055, steel, 10)
    block(0, .098, .258, .015, .007, .014, steel, .002)
    for k in range(4):block(0, .1018, .252 + k * .004, .0145, .0008, .0016, (.08, .08, .08), .0002)
    # Trigger guard and trigger.
    loop = [(.31, .0), (.306, -.016), (.318, -.026), (.345, -.027), (.36, -.018), (.362, -.002)]
    for (z0, y0), (z1, y1) in zip(loop, loop[1:]):rod((0, y0, z0), (0, y1, z1), .0038, blued, 10)
    blade = [(.33, .006), (.333, -.004), (.33, -.013), (.325, -.018)]
    for (z0, y0), (z1, y1) in zip(blade, blade[1:]):rod((0, y0, z0), (0, y1, z1), .0034, steel, 8)
    # Walnut grip, one smooth piece with checkering panels, and the frame strap behind it.
    grip(.285, .004, walnut, .009, .034, .046, .105)
    loft([section((0, -.006 - .105 * t, .262 - .066 * t), X, Y, rounded(.012, .01, .004, 2)) for t in (0, .5, 1)], blued)
    rod((.0172, .03, .3), (.0185, .03, .3), .0052, rim, 12)
    g.model = PARTS[4]
    rod((0, .04, .3), (0, .04, .375), .03, blued, 24)
    for i in range(6):
        a = i * pi / 3 + pi / 6
        x, y = .021 * cos(a), .04 + .021 * sin(a)
        rod((x, y, .299), (x, y, .3), .0065, brass, 10)
        rod((x, y, .298), (x, y, .2985), .003, rubber, 6)
        a2 = a + pi / 6
        rod((.028 * cos(a2), .04 + .028 * sin(a2), .31), (.028 * cos(a2), .04 + .028 * sin(a2), .365), .004, oxide, 6)
    rod((0, .04, .375), (0, .04, .382), .008, steel, 10)


def tonnerre():
    """Tonnerre: reloadable shoulder launcher with optic, grips and blast cone."""
    g.model = BODIES[5]
    rod((0, .02, -.06), (0, .02, .93), .052, olive, 28)
    sleeve(0, .02, -.14, -.05, .066, .006, oxide)
    for i in range(16):
        a = i * pi / 8
        rod((.06 * cos(a), .02 + .06 * sin(a), -.13), (.06 * cos(a), .02 + .06 * sin(a), -.07), .003, steel, 4)
    sleeve(0, .02, .92, .97, .058, .006, oxide)
    for z in (.12, .5, .8):
        sleeve(0, .02, z - .012, z + .012, .056, .004, steel)
    block(0, -.045, .22, .08, .03, .16, oxide, .008)
    for s in (-1, 1):
        block(s * .056, .02, .4, .006, .03, .5, graphite)
        for i in range(6):rod((s * .058, .03, .2 + .1 * i), (s * .061, .03, .2 + .1 * i), .005, steel, 8)
    grip(.3, -.06, graphite)
    guard(.335, -.05)
    grip(.52, -.06, graphite, .004)
    rod((0, .072, .2), (0, .074, .6), .009, steel, 8)
    # Offset optic on its mount, ring sight and range bars.
    block(0, .073, .34, .03, .01, .1, oxide)
    block(0, .099, .34, .036, .04, .09, oxide, .004)
    g.model = 92
    face([(-.014, .082, .385), (.014, .082, .385), (.014, .116, .385), (-.014, .116, .385)], glass, g.SKY, .2, (0, 0, 1))
    face([(-.014, .082, .295), (.014, .082, .295), (.014, .116, .295), (-.014, .116, .295)], glass, g.SKY, .2, (0, 0, -1))
    g.model = BODIES[5]
    for i in range(4):block(.019, .086 + .008 * i, .34, .002, .002, .05, (1.6, 1.3, .4))
    rod((-.03, .1, .33), (-.042, .1, .33), .009, steel, 12)
    for i in range(5):box(-.028 + .014 * i, .072, .9, .004, .002, .012, (1.7, 1.55, .3))
    g.model = PARTS[5]
    rod((0, .02, .97), (0, .02, 1.02), .042, (.33, .34, .26), 20)
    rod((0, .02, 1.02), (0, .02, 1.13), .042, (.31, .33, .25), 20, .012)
    rod((0, .02, 1.13), (0, .02, 1.14), .012, (1.3, .4, .1), 10, .002)
    for i in range(4):
        a = i * pi / 2
        block(.035 * cos(a), .02 + .035 * sin(a), .985, .006 if i % 2 == 0 else .03, .03 if i % 2 == 0 else .006, .03, steel)


def explosives():
    """Thrown and launched ordnance: frag grenade, flash grenade and rocket, world space."""
    g.model = 67
    tube((0, -.045, 0), (0, .045, 0), .032, (.3, .34, .22), segments=14, r2=.032)
    for i in range(5):
        y = -.036 + i * .018
        tube((0, y, 0), (0, y + .006, 0), .0345, (.24, .27, .18), segments=14)
    tube((0, .045, 0), (0, .068, 0), .012, steel, segments=10)
    tube((0, .062, .01), (0, .04, .05), .004, steel, segments=6)
    tube((.012, .068, 0), (.03, .072, 0), .006, rim, segments=8)
    g.model = 68
    tube((0, -.055, 0), (0, .05, 0), .026, (.2, .22, .26), segments=14)
    for y in (-.03, .0, .03):
        tube((0, y, 0), (0, y + .008, 0), .0275, (1.1, 1.0, .2), segments=14)
    tube((0, .05, 0), (0, .07, 0), .011, steel, segments=10)
    tube((0, .064, .01), (0, .04, .045), .004, steel, segments=6)
    g.model = 69
    tube((0, 0, -.35), (0, 0, .2), .04, (.32, .33, .26), segments=14)
    tube((0, 0, .2), (0, 0, .35), .04, (.31, .32, .25), segments=14, r2=.01)
    for i in range(4):
        a = i * pi / 2
        face([(0, 0, -.33), (.11 * cos(a), .11 * sin(a), -.4), (.11 * cos(a), .11 * sin(a), -.3), (0, 0, -.22)], steel)
    tube((0, 0, -.36), (0, 0, -.5), .03, (3, 1.7, .5), segments=10, r2=.002)


def sphere(c, r, color, lat=8, lon=12, squash=1.0):
    def at(i, j):
        t, f = pi * i / lat, 2 * pi * j / lon
        return (c[0] + r * sin(t) * cos(f), c[1] + r * squash * cos(t), c[2] + r * sin(t) * sin(f))
    for i in range(lat):
        for j in range(lon):
            k = 1 - .25 * (i / lat)
            face([at(i, j), at(i, j + 1), at(i + 1, j + 1), at(i + 1, j)], tuple(x * k for x in color))


def blasts():
    """Fireball and smoke billows, unit size, scaled and faded by the engine."""
    from random import Random
    rnd = Random(4410)
    g.model = 93
    for k in range(9):
        r = rnd.uniform(.32, .58)
        c = (rnd.uniform(-.45, .45), rnd.uniform(-.25, .5), rnd.uniform(-.45, .45))
        hot = 1 - (abs(c[0]) + abs(c[2])) / 1.1
        sphere(c, r, (2.2 + 1.2 * hot, 1.0 + 1.3 * hot, .25 + .7 * hot), 10, 16)
    g.model = 94
    for k in range(11):
        r = rnd.uniform(.4, .75)
        c = (rnd.uniform(-.8, .8), rnd.uniform(-.3, .7), rnd.uniform(-.8, .8))
        v = rnd.uniform(.22, .34)
        sphere(c, r, (v, v * .97, v * .93), 10, 16, .85)


def pickups():
    """Things to pick up: ammunition can, medical kit, bandage pack. Origin on the ground."""
    g.model = 78
    box(0, .11, 0, .3, .2, .15, (.36, .39, .28), g.WHITE, 3, .012)
    box(0, .215, 0, .31, .025, .16, (.3, .33, .23), g.WHITE, 3, .01)
    for s in (-1, 1):
        tube((s * .1, .23, 0), (s * .1, .26, 0), .008, (.25, .26, .24), segments=6)
    tube((-.1, .26, 0), (.1, .26, 0), .01, (.12, .12, .12), segments=8)
    box(.152, .2, 0, .012, .03, .05, (.25, .26, .24))
    for k in range(5):
        box(-.08 + .04 * k, .11, -.076, .02, .05, .002, (1.25, 1.05, .25))
    box(0, .06, -.076, .2, .012, .002, (1.25, 1.05, .25))
    g.model = 79
    box(0, .07, 0, .36, .13, .26, (1.2, 1.18, 1.12), g.WHITE, 3, .02)
    box(0, .14, 0, .37, .02, .27, (.85, .84, .8), g.WHITE, 3, .02)
    red = (1.6, .12, .08)
    box(0, .151, 0, .16, .004, .05, red)
    box(0, .151, 0, .05, .004, .16, red)
    box(0, .07, -.131, .13, .035, .004, red)
    box(0, .07, -.131, .035, .1, .004, red)
    tube((-.07, .155, 0), (.07, .155, 0), .009, (.15, .15, .15), segments=8)
    for s in (-1, 1):box(s * .182, .07, 0, .008, .06, .04, (.5, .5, .48))
    g.model = 86
    for k, (x, z) in enumerate(((0, 0), (.09, .02), (.04, .085))):
        tube((x, 0, z), (x, .075, z), .038, (1.25, 1.22, 1.15), segments=14)
        tube((x, .075, z), (x, .077, z), .02, (.9, .88, .84), segments=10)
        tube((x, .03, z), (x, .045, z), .0385, (1.6, .2, .12) if k == 0 else (1.1, 1.08, 1.02), segments=14)
    box(-.06, .012, .06, .12, .022, .08, (.36, .39, .28))
    box(-.06, .024, .06, .05, .003, .05, (1.6, .12, .08))


def decal():
    """Bullet hole facing +Z at the origin: dark core, chipped light rim, a few cracks."""
    g.model = 95
    n = 10
    for i in range(n):
        a, b = 2 * pi * i / n, 2 * pi * (i + 1) / n
        r0, r1 = .016, .03 + .008 * ((i * 7) % 3)
        face([(0, 0, 0), (r0 * cos(a), r0 * sin(a), 0), (r0 * cos(b), r0 * sin(b), 0), (0, 0, 0)], (.05, .05, .05), g.WHITE, 3, (0, 0, 1))
        face([(r0 * cos(a), r0 * sin(a), 0), (r1 * cos(a), r1 * sin(a), 0), (r1 * cos(b), r1 * sin(b), 0), (r0 * cos(b), r0 * sin(b), 0)],
             (.32, .31, .29), g.WHITE, 3, (0, 0, 1))
    for i in range(4):
        a = i * 1.7 + .3
        face([(.028 * cos(a), .028 * sin(a), 0), (.07 * cos(a), .07 * sin(a), 0), (.07 * cos(a + .05), .07 * sin(a + .05), 0),
              (.028 * cos(a + .12), .028 * sin(a + .12), 0)], (.22, .21, .2), g.WHITE, 3, (0, 0, 1))


def streaks():
    """Tracer: a unit-long glowing round along +Z. Rain: thin streaks in a 16 m cell."""
    from random import Random
    g.model = 103
    box(0, 0, .5, .014, .014, 1, (3.2, 2.4, 1.1))
    box(0, 0, .5, .03, .03, .7, (1.6, 1.0, .4))
    g.model = 104
    rnd = Random(77)
    for _ in range(260):
        x, z, y = rnd.uniform(-8, 8), rnd.uniform(-8, 8), rnd.uniform(0, 12)
        l = rnd.uniform(.5, .9)
        face([(x - .004, y, z), (x + .004, y, z), (x + .004 + .03, y + l, z + .01), (x - .004 + .03, y + l, z + .01)], (.75, .8, .86), g.WHITE, 3, (0, 0, -1))
        face([(x, y, z - .004), (x, y, z + .004), (x + .03, y + l, z + .014), (x + .03, y + l, z + .006)], (.75, .8, .86), g.WHITE, 3, (-1, 0, 0))


def shard():
    """Ice shard of the Éléments mode, along +Z, faceted, pale and bright."""
    g.model = 105
    n = 6
    for i in range(n):
        a, b = 2 * pi * i / n, 2 * pi * (i + 1) / n
        r = .045 if i % 2 else .035
        p0, p1 = (r * cos(a), r * sin(a), 0), (r * cos(b), r * sin(b), 0)
        k = .8 + .2 * (i % 3) / 2
        face([(0, 0, .42), p0, p1, (0, 0, .42)], (1.3 * k, 1.6 * k, 2.0 * k))
        face([(0, 0, -.12), p1, p0, (0, 0, -.12)], (1.0 * k, 1.3 * k, 1.8 * k))


def flame_puff():
    """Low tongue of flame for streams and burning bodies: hot core, orange skin, ~250 triangles."""
    from random import Random
    rnd = Random(606)
    g.model = 106
    for k, (r, c) in enumerate(((.5, (1.5, .48, .1)), (.36, (2.0, .95, .22)), (.22, (2.4, 1.7, .6)))):
        for blob in range(2 if k else 3):
            cx, cy, cz = rnd.uniform(-.15, .15), rnd.uniform(-.05, .25) + k * .08, rnd.uniform(-.15, .15)
            lat, lon = 4, 7
            for i in range(lat):
                for j in range(lon):
                    def at(a, b):
                        t, f = pi * a / lat, 2 * pi * b / lon
                        stretch = 1.5 if a < lat / 2 else 1.0
                        return (cx + r * sin(t) * cos(f), cy + r * stretch * cos(t), cz + r * sin(t) * sin(f))
                    face([at(i, j), at(i, j + 1), at(i + 1, j + 1), at(i + 1, j)], c)


def sprite():
    """Model 109: a one-metre camera-facing quad with the soft glow texture, for additive fire."""
    g.model = 109
    w = (1, 1, 1)
    g.quad(15, [(-.5, -.5, 0), (.5, -.5, 0), (.5, .5, 0), (-.5, .5, 0)], [w] * 4, [(0, 1), (1, 1), (1, 0), (0, 0)])


def hands():
    """Open casting hands for the Éléments mode, forearm along +Z, palm facing +Y.
    Model 107 is the right hand (thumb on +X), 108 the left one (mirrored)."""
    cloth = (.42, .385, .30)
    glove = (.16, .155, .14)
    pad = (.27, .25, .21)
    for model, s in ((107, 1), (108, -1)):
        g.model = model
        X = lambda x: s * x
        # Sleeve with two folds and the cuff.
        tube((0, -.012, -.36), (0, -.004, -.05), .05, cloth, 8, 14, r2=.043, scale=2)
        for z in (-.27, -.17):tube((0, -.01, z), (0, -.009, z + .035), .052, (.38, .35, .27), 8, 14)
        tube((0, -.004, -.06), (0, 0, -.012), .046, (.16, .16, .15), segments=14)
        rod((0, 0, -.02), (0, 0, .012), .036, glove, 14)
        # Palm: two layers of short metacarpals so it reads as one flat glove.
        for k in range(4):
            x = X(-.027 + .018 * k)
            rod((x, .0, .005), (x, .003, .085), .012, glove, 8)
            rod((x, -.008, .02), (x, -.006, .08), .01, pad, 6)
        rod((X(-.03), 0, .03), (X(.03), 0, .03), .02, glove, 10)
        # Fingers: three phalanges each, a little spread and curled upward. Half-finger gloves:
        # the last phalanx is bare skin, with a nail, and each joint has a slight bulge.
        skin = (.60, .43, .34)
        for k, (length, spread) in enumerate(((.034, -.08), (.038, -.025), (.036, .03), (.028, .09))):
            x0 = X(-.027 + .018 * k)
            p0 = (x0, .004, .088)
            d = (s * spread, .12, 1.0)
            for j, curl in enumerate((.22, .5, .65)):
                n = (d[0] ** 2 + d[1] ** 2 + d[2] ** 2) ** .5
                step = length * (1 - .18 * j)
                p1 = (p0[0] + d[0] / n * step, p0[1] + (d[1] / n + curl * .5) * step, p0[2] + d[2] / n * step)
                r = .0099 - .0012 * j
                if j < 2:
                    rod(p0, p1, r, glove, 12, r2=r * .93)
                    rod((p1[0], p1[1], p1[2] - .004), (p1[0], p1[1], p1[2] + .004), r * 1.08, glove, 12)
                else:
                    rod(p0, p1, r * .95, skin, 12, r2=r * .8)
                    rod((p0[0], p0[1] - .004, p0[2] + .003), (p1[0], p1[1] - r * .55, p1[2] - .002), r * .55, (.72, .58, .52), 8)
                if j == 0:rod(p0, (p0[0], p0[1] - .003, p0[2] + .01), .0095, pad, 10)
                p0 = p1
        # Thumb from the heel of the palm, outward and forward.
        t0 = (X(.035), -.002, .02)
        t1 = (X(.058), .006, .05)
        t2 = (X(.068), .02, .078)
        rod(t0, t1, .012, glove, 12, r2=.0105)
        rod(t1, t2, .0098, glove, 12)
        rod(t2, (X(.07), .034, .1), .0088, skin, 12, r2=.0072)
        # Hook-and-loop wrist strap and the stitched seam on the back of the glove.
        tube((0, -.002, -.008), (0, -.001, .01), .04, (.09, .09, .095), 10, 14)
        box(X(.028), -.004, .0, .018, .01, .02, (.07, .07, .075))
        rod((X(-.03), -.0135, .02), (X(.03), -.0135, .055), .0016, (.25, .24, .22), 6)
        # Knuckle guard on the back of the hand.
        box(0, -.016, .07, .072, .009, .032, pad, 10, .2, .006)


def build():
    sprite()
    hands()
    flame_puff()
    shard()
    streaks()
    decal()
    blasts()
    pickups()
    meridian()
    vigie()
    granit()
    aiguille()
    taureau()
    tonnerre()
    explosives()
