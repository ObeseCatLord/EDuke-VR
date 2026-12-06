"""Life's a Beach Pineapple (vacation.grp HUD 2573-2574, pickup 26): the pipe bomb's reskin, a whole pineapple
thrown like a grenade. Drawn standing (crown up = low z), the way the upright hold carries it."""
import math
import numpy as np
from voxmodel import _ORG

MATERIALS = {'pine': ([192, 193, 194, 195, 196, 197, 198], (150, 92, 40))}     # the rind between the eyes

PROFILE = [(0, 4.5), (1, 6.0), (3, 7.5), (6, 8.3), (10, 8.6), (18, 8.6), (22, 8.0), (25, 7.0), (27, 5.6), (29, 3.5)]
N_AROUND, PITCH = 8, 7.0


def body(m):
    m.lathe('z', (0, 0), PROFILE, 'pine')
    # the rind: two families of spiral grooves cut it into diamonds; every diamond has a raised golden eye
    occ = m.occ.copy()
    for X, Y, Z in np.argwhere(occ):
        x, y, z = (int(v) for v in np.array([X, Y, Z]) - _ORG)
        if all(occ[X + dx, Y + dy, Z + dz] for dx, dy, dz in ((1, 0, 0), (-1, 0, 0), (0, 1, 0), (0, -1, 0), (0, 0, 1), (0, 0, -1))):
            continue
        th = math.atan2(y, x) / (2 * math.pi) * N_AROUND
        fu, fv = (th + z / PITCH) % 1.0, (th - z / PITCH) % 1.0
        r = math.hypot(x, y)
        if z in (0, 29) and r < 3:
            continue
        if min(fu, 1 - fu) < 0.10 or min(fv, 1 - fv) < 0.10:
            m.paint((x, x), (y, y), (z, z), 'wood', shade=0 if (x + y + z) % 3 else 1)          # groove
        elif abs(fu - 0.5) < 0.17 and abs(fv - 0.5) < 0.17 and 1 < z < 28:
            m.paint((x, x), (y, y), (z, z), 'bamboo', shade=6)                                   # the eye's tip
            if r > 5:                                                                            # ... raised
                k = 1.0 / r
                bx, by = int(round(x + x * k)), int(round(y + y * k))
                if not occ[bx + _ORG[0], by + _ORG[1], Z]:
                    m.box((bx, bx), (by, by), (z, z), 'bamboo', shade=5)
        elif abs(fu - 0.5) < 0.30 and abs(fv - 0.5) < 0.30:
            m.paint((x, x), (y, y), (z, z), 'bamboo', shade=3 if (x * 7 + y * 3 + z) % 4 else 2)  # golden scale
        else:
            m.paint((x, x), (y, y), (z, z), 'pine', shade=3 if (x + 2 * y + z) % 3 else 2)
    m.cyl('z', (0, 0), 2.2, (29, 29), 'wood', shade=1)                                           # stalk scar


def crown(m):
    # a tuft of stiff grey-green blades: an outer ring that arches out and droops, a middle ring, upright hearts
    m.cyl('z', (0, 0), 4.0, (-2, -1), 'olive', shade=2)
    m.cyl('z', (0, 0), 3.0, (-4, -3), 'olive', shade=3)

    def blade(ang, pts, r0=1.0):
        c, s = math.cos(math.radians(ang)), math.sin(math.radians(ang))
        P = [(r * c, r * s, z) for r, z in pts]
        n = len(P) - 1
        for i in range(n):
            last = i == n - 1
            m.line(P[i], P[i + 1], r0 if i < n - 2 else (0.75 if not last else 0.55), 'olive',
                   shade=6 if last else (None if i else 2))

    for k in range(7):                                              # outer ring: out, then the tips hang
        a = k * 360 / 7 + 8
        long = k % 2 == 0
        blade(a, [(2.5, -1), (5.5, -5), (8.0, -7.5), (10.0 if long else 9.0, -7.0 if long else -8.5), (11.0, -4.5) if long else (10.0, -9.5)])
    for k in range(6):                                              # middle ring: up and out
        a = k * 60 + 35
        blade(a, [(1.5, -3), (3.5, -9), (5.5, -14), (7.5, -17 - (k % 3)), (8.5, -19 - (k % 3))])
    for k in range(5):                                              # hearts: nearly upright spikes
        a = k * 72 + 20
        top = -26 + (k * 2) % 5
        blade(a, [(0.8, -4), (1.5, -12), (2.2, top + 5), (3.0, top + 1), (3.2, top)], r0=0.9)
    m.line((0, 0, -4), (0, 0, -22), 1.0, 'olive', shade=3)          # the core the hearts stand round


PARTS = {
    'pineapple_body': (body, 'Pineapple body: a barrel-shaped fruit (lathe about z, 17 across, 30 high) whose rind is cut '
                             'by spiral grooves into diamonds, each with a raised golden eye.'),
    'pineapple_crown': (crown, 'Pineapple crown: three rings of stiff grey-green blades with pale tips: drooping outer '
                               'leaves, a spreading middle ring and upright hearts.'),
}
