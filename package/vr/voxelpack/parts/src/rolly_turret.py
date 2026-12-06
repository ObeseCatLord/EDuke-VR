"""Alien Armageddon: the rolly turret (HUD 7725-7730, pickup 7727): a keg of two blunt cones with a lit chevron band."""
import math

PROFILE = [(0, 5.0), (1, 6.2), (14, 13.6), (15, 14.3), (16, 14.3), (17, 13.8), (24, 13.8), (25, 14.3), (26, 14.3),
           (27, 13.6), (40, 6.2), (41, 5.0)]


def _r(x):
    for (x0, r0), (x1, r1) in zip(PROFILE[:-1], PROFILE[1:]):
        if x0 <= x <= x1:
            return r0 + (r1 - r0) * (x - x0) / max(1, x1 - x0)
    return 0.0


def shell(m):
    m.lathe('x', (0, 0), PROFILE, 'silver')
    for x in range(0, 42):
        R = _r(x)
        n = int(R) + 2
        for y in range(-n, n + 1):
            for z in range(-n, n + 1):
                r = math.hypot(y, z)
                if r > R or r < R - 1.6:
                    continue
                th = math.atan2(y, -z)                       # 0 on top, + toward the left
                if x in (14, 15, 16, 25, 26, 27):            # the two tan collars
                    m.paint((x, x), (y, y), (z, z), 'warmgrey', shade=6 if x in (15, 26) else 4)
                elif 17 <= x <= 24:                          # centre band: chevrons all the way round
                    s = th * 13.8 + abs(x - 20.5) * 1.0
                    line = (s % 5.0) < 1.0
                    lit = abs(th) < 1.15
                    if lit:
                        m.paint((x, x), (y, y), (z, z), 'blue' if line else ('white' if abs(x - 20.5) < 2 else 'lblue'),
                                shade=3 if line else 6)
                    else:
                        m.paint((x, x), (y, y), (z, z), 'steel', shade=1 if line else 3)
                    if x in (17, 24) and abs(th) < 1.5:      # blue trim beside the lit panel
                        m.paint((x, x), (y, y), (z, z), 'blue', shade=4)
                else:                                        # cones: eight grooves running to the end caps
                    k = th / (math.pi / 4)
                    if abs(k - round(k)) * (math.pi / 4) * R < 0.55 and 2 <= x <= 39:
                        m.paint((x, x), (y, y), (z, z), 'steel', shade=1)
    # end caps: a dark rim and the olive lens
    for x, x1 in ((0, -1), (41, 42)):
        m.cyl('x', (0, 0), 5.0, (x, x), 'gunmetal', shade=2)
        m.cyl('x', (0, 0), 3.2, (x, x), 'olive', shade=4)
        m.cyl('x', (0, 0), 1.5, (x, x), 'olive', shade=6)


PARTS = {
    'rolly_turret_shell': (shell, 'Rolly turret: a keg 42 long and 29 across, two grooved blunt cones, tan collars, a chevron band '
                                  'round the middle (blue-white on top), olive lenses in the end caps.'),
}
