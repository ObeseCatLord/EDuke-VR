"""Demon Throne: the knight's kick (his quick kick, HUD 9323 from above, 9324 down the leg; WGR2HUD.CON
draw_barb_kicks): an armoured right foot (build_gear.py game=dt item=boot_knight -> exports/eduke32/games/dt/
vr_boot_knight, drawn for character 1 instead of the gunslinger's vr_boot). From the art: the leg wrapped in dark
cloth bands that cross the shin, a wide steel cuff round the ankle with spikes standing out at the front and sides,
three overlapping steel lames over the instep, a pointed steel toe cap with a rivet and a spike on its outer side;
the plates' edges catch a pale blue light (the art's highlight colour). His own sprites (APLAYER 9216-9220) carry the
same spiked steel up the shin: a greave plate down the front. Colours: steel and the dark wrap at the 6/20/35/50/65/80/
94th brightness percentiles of 9323 + 9324's pixels, mapped to the kit palette (spritecolour.py's way); the blue
edge from the same art. Sculpted, not painted: the wrap bands, the plates' overlaps, the spikes, the rivet.

Frame: vr_boot's contract (build_boot.py): origin at the ankle joint, +X toe, +Y left, +Z up, 64 units per metre,
tags tag_ankle (origin) and tag_toe; the gunslinger boot's size (sole 0.31 m, ankle 0.11 m above it, 0.34 m tall).
Original work (procedural shapes)."""
import math
import numpy as np

STEM = 'vr_boot_knight'
VOXEL = 0.005
SOLE = -0.11
HEEL, TOE, TOP = -0.088, 0.228, 0.234
BOUNDS = ((HEEL - 0.03, -0.11, SOLE - 0.01), (TOE + 0.03, 0.11, TOP + 0.01))
TAGS = {'tag_ankle': (0.0, 0.0, 0.0), 'tag_toe': (TOE, 0.0, SOLE + 0.035)}
RAMPS = {
    'steel': [6, 8, 9, 11, 13, 16, 22],          # 9323 / 9324: the plates (its blue highlight is the 'edge'; the 94th, 29, left for it)
    'wrap': [3, 4, 5, 6, 7, 8, 11],               # 9323 / 9324: the dark cloth wrap
    'sole': [161, 3, 4, 5, 6, 7, 8],
    'edge': [9, 11, 66, 66, 16, 22, 22],         # the pale blue light along the plates' edges
}
LIGHT = (0.35, 0.1, 0.93)


def cone(g, p0, p1, r0):
    """A spike from p0 (radius r0) to the point p1."""
    p0, p1 = np.array(p0, float), np.array(p1, float)
    d = p1 - p0
    L2 = float(d @ d)
    t = np.clip(((g.c - p0) @ d) / L2, 0, 1)
    dist = np.linalg.norm(g.c - (p0 + t[..., None] * d), axis=-1)
    return dist <= r0 * (1 - t) + 0.0015


def build(g):
    x, y, z = g.x(), g.y(), g.z()
    # sole and the foot under the plates
    g.put(g.box((HEEL, TOE - 0.012), (-0.048, 0.048), (SOLE, SOLE + 0.016)), 'sole')
    g.put(g.cylinder('z', (TOE - 0.03, 0.0), 0.048, (SOLE, SOLE + 0.016)), 'sole')
    g.put(g.ellipsoid((0.07, 0.0, SOLE + 0.04), (0.16, 0.05, 0.048)) & (z >= SOLE + 0.012), 'wrap')
    g.put(g.cylinder('z', (-0.04, 0.0), 0.048, (SOLE + 0.012, -0.02)), 'wrap')
    # the shin, wrapped in dark cloth bands crossing it (raised, diagonal)
    ang = np.arctan2(y, x)
    shin = g.cylinder('z', (0.0, 0.0), 0.05, (-0.06, TOP), r2=0.06)
    g.put(shin, 'wrap')
    phase = (z + 0.012 * np.sin(ang)) % 0.034
    bands = g.cylinder('z', (0.0, 0.0), 0.055, (-0.02, TOP), r2=0.065) & ~g.cylinder('z', (0.0, 0.0), 0.045, (-0.03, TOP + 0.01)) & (phase < 0.013)
    g.put(bands, 'wrap', shade=0.10)
    g.paint(bands & (phase < 0.004), 'wrap', shade=0.18)
    # the greave down the front of the shin: a steel plate with a ridge, two spikes at its top
    greave = (g.cylinder('z', (0.0, 0.0), 0.066, (0.02, 0.20), r2=0.072) & ~g.cylinder('z', (0.0, 0.0), 0.058, (0.0, 0.25), r2=0.066)
              & (x > 0.012))
    g.put(greave, 'steel')
    g.put(g.box((0.055, 0.074), (-0.006, 0.006), (0.03, 0.195)) & (x <= 0.068 + 0.03 * (z > 0)), 'steel', shade=0.12)
    g.paint(greave & (z > 0.19), 'edge')
    for sy in (-1, 1):
        g.put(cone(g, (0.035, sy * 0.055, 0.17), (0.045, sy * 0.105, 0.20), 0.012), 'steel', shade=0.05)
    # the ankle cuff: a wide steel ring with spikes out of the front and both sides
    cuff = g.cylinder('z', (0.0, 0.0), 0.074, (-0.045, 0.008)) & ~g.cylinder('z', (0.0, 0.0), 0.05, (-0.06, 0.02))
    g.put(cuff, 'steel')
    g.paint(cuff & (z > 0.0), 'edge')
    g.paint(cuff & (z < -0.04), 'steel', shade=-0.12)
    for a in (0.0, 1.35, -1.35):
        d = np.array([math.cos(a), math.sin(a), 0.25])
        p0 = np.array([0.07 * math.cos(a), 0.07 * math.sin(a), -0.02])
        g.put(cone(g, p0, p0 + d * 0.05, 0.013), 'steel', shade=0.06)
    # three overlapping lames over the instep, each a shell over the foot, its back edge lit
    for i, (x0, x1) in enumerate(((0.035, 0.085), (0.075, 0.125), (0.115, 0.16))):
        shell = (g.ellipsoid((0.07, 0.0, SOLE + 0.04), (0.172, 0.062, 0.062 - 0.003 * i))
                 & ~g.ellipsoid((0.07, 0.0, SOLE + 0.04), (0.16, 0.05, 0.048))
                 & (x >= x0) & (x <= x1) & (z >= SOLE + 0.02))
        g.put(shell, 'steel', shade=0.04 * i)
        g.paint(shell & (x <= x0 + 0.006), 'edge')
    # the pointed toe cap, a rivet on its top, a spike on its outer (right, -Y) side
    cap = (g.ellipsoid((0.165, 0.0, SOLE + 0.035), (0.075, 0.056, 0.05)) & (x >= 0.155) & (z >= SOLE + 0.012))
    g.put(cap, 'steel', shade=0.05)
    g.put(cone(g, (0.2, 0.0, SOLE + 0.04), (TOE, 0.0, SOLE + 0.03), 0.03), 'steel', shade=0.05)
    g.paint(cap & (x <= 0.162), 'edge')
    g.put(g.ellipsoid((0.19, 0.0, SOLE + 0.083), (0.006, 0.006, 0.005)), 'steel', shade=0.25)
    g.put(cone(g, (0.17, -0.05, SOLE + 0.045), (0.19, -0.09, SOLE + 0.06), 0.011), 'steel', shade=0.08)
