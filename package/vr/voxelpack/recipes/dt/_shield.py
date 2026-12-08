"""Demon Throne: the knight's round shield, worn on the OFF (left) hand (build_gear.py game=dt item=shield ->
exports/eduke32/games/dt/vr_shield). From the game's art: the HUD shield (tile 6736, WGR2HUD.CON's barbweapdisplay,
the knight's left forearm across its back) shows the BACK: horizontal wooden planks, a steel rim wrapped over the
edge, a ring of dark rivets inside the rim, leather straps and the gauntlet gripping a handle; the knight's own
sprites (APLAYER frames 9216-9220, 9313-9317) show the FRONT: plain steel with a skull embossed in the middle, about
a third of his height across. Sizes: 0.56 m across (the sprites' ~0.6 m), the boss 0.11 m. Colours: each part's
ramp is the art's own pixels at the 6/20/35/50/65/80/94th brightness percentile (spritecolour.py's way), mapped to
the kit palette: wood and rim from 6736, the front from the shield in 9218. Sculpted, not painted: the rim, the
plank seams (grooves), the rivet heads, the skull (brow, sockets, nose, teeth), the handle on its two posts and the
forearm strap.

Frame (the off hand's grip, model axes +X forward along the fist, +Y left = the back of the left hand, +Z up; origin
in the fist): strapped like the HUD, the shield lies along the forearm on the back-of-hand side, its face looking
out of the back of the hand (so a forearm raised across the face holds the face forward); the fist closes round the
handle at the origin; the forearm strap is 0.19 m back. Original work (procedural shapes)."""
import math
import numpy as np

STEM = 'vr_shield'
VOXEL = 0.005
R = 0.28                                   # radius
CX = -0.085                                # centre along the forearm (behind the fist)
BACK = 0.066                               # the back face (clear of the gauntlet's knuckles)
WOOD = 0.018                               # plank thickness
PLATE = 0.010                              # the front steel facing
DOME = 0.008                               # how far the face bulges at its centre
BOUNDS = ((CX - R - 0.02, -0.08, -R - 0.02), (CX + R + 0.02, BACK + WOOD + PLATE + 0.05, R + 0.02))
TAGS = {'tag_grip': (0.0, 0.0, 0.0), 'tag_centre': (CX, BACK + WOOD + PLATE, 0.0)}
RAMPS = {
    'wood': [35, 36, 37, 38, 40, 42, 45],          # 6736: the planks
    'rim': [5, 7, 8, 11, 13, 16, 22],               # 6736: the steel band round the edge
    'front': [4, 6, 8, 11, 13, 16, 22],             # 9218: the steel face and its skull
    'rivet': [3, 4, 5, 6, 7, 8, 11],                # 6736: rivet heads
    'leather': [98, 35, 37, 38, 39, 41, 44],        # 6736: straps
}
LIGHT = (0.2, 0.3, 0.93)


def build(g):
    x, y, z = g.x(), g.y(), g.z()
    r = np.hypot(x - CX, z)
    ang = np.arctan2(z, x - CX)
    front = BACK + WOOD + PLATE + DOME * np.clip(1 - (r / R) ** 2, 0, 1)      # a shallow dome
    disc = r <= R - 0.012
    # planks (back) and the steel facing
    g.put(disc & (y >= BACK) & (y < BACK + WOOD), 'wood')
    g.put(disc & (y >= BACK + WOOD) & (y <= front), 'front')
    # plank seams: grooves along the forearm (x), 1 voxel deep, every 7 cm; wood grain painted as soft streaks
    for k in range(-4, 5):
        zc = k * 0.07 + 0.035
        g.put(disc & (np.abs(z - zc) < 0.003) & (y >= BACK) & (y < BACK + 0.005), None)
    grain = 0.12 + 0.07 * np.sin(z * 2 * math.pi / 0.013 + 2.5 * np.sin(x * 11.0 + z * 3.0))
    g.paint(disc & (y < BACK + WOOD) & g.occ, 'wood', shade=0.0, only='wood')
    g.shade[(g.mat == g.names.index('wood')) & g.occ] = grain[(g.mat == g.names.index('wood')) & g.occ]
    # the rim: a steel band wrapped over the edge, front and back
    rim = (r > R - 0.016) & (r <= R) & (y >= BACK - 0.006) & (y <= BACK + WOOD + PLATE + 0.006)
    g.put(rim, 'rim')
    g.paint((r > R - 0.016) & (r < R - 0.012) & g.occ, 'rim', shade=-0.12, only='rim')    # its inner edge
    # rivets: a ring inside the rim on both faces (24) and four on the boss's ring
    for i in range(24):
        a = 2 * math.pi * i / 24 + math.pi / 24
        cx, cz = CX + (R - 0.03) * math.cos(a), (R - 0.03) * math.sin(a)
        g.put(g.ellipsoid((cx, BACK, cz), (0.0065, 0.006, 0.0065)) & (y < BACK + 0.001), 'rivet')
        fz = BACK + WOOD + PLATE + DOME * (1 - ((R - 0.03) / R) ** 2)
        g.put(g.ellipsoid((cx, fz, cz), (0.006, 0.0055, 0.006)) & (y > fz - 0.002), 'rivet', shade=0.05)
    # the face's sheen as 9218 shows it: lit towards the top, a dark crescent along the lower edge
    face = (g.mat == g.names.index('front')) & g.occ
    sheen = 0.16 * (z / R) - 0.10 * np.clip((r / R - 0.7) / 0.3, 0, 1) * np.clip(-z / R + 0.3, 0, 1)
    g.shade[face] = sheen[face]
    # the skull boss on the face (up = +Z), from 9218: it fills the middle third: a domed cranium, deep sockets,
    # a nose, cheek bones and a row of teeth
    f0 = BACK + WOOD + PLATE + DOME
    sx = CX
    g.put(g.ellipsoid((sx, f0, 0.030), (0.080, 0.030, 0.085)) & (y > f0 - 0.004), 'front', shade=0.10)   # cranium
    g.put(g.ellipsoid((sx, f0, -0.040), (0.058, 0.024, 0.045)) & (y > f0 - 0.004), 'front', shade=0.04)  # cheeks / jaw
    g.put(g.box((sx - 0.045, sx + 0.045), (f0 - 0.004, f0 + 0.016), (-0.105, -0.070)), 'front', shade=0.02)  # teeth
    for tx in np.arange(-0.040, 0.042, 0.013):
        g.put(g.box((sx + tx - 0.002, sx + tx + 0.002), (f0 + 0.006, f0 + 0.03), (-0.105, -0.070)), None)
    g.paint(g.box((sx - 0.046, sx + 0.046), (f0 - 0.01, f0 + 0.03), (-0.09, -0.086)), 'rivet', shade=0.0, only='front')
    for ex in (-0.032, 0.032):                                                                         # eye sockets
        g.put(g.ellipsoid((sx + ex, f0 + 0.036, 0.004), (0.024, 0.026, 0.021)), None)
        g.paint(g.ellipsoid((sx + ex, f0 + 0.03, 0.004), (0.029, 0.03, 0.026)), 'rivet', shade=-0.15, only='front')
    g.put(g.ellipsoid((sx, f0 + 0.034, -0.035), (0.011, 0.022, 0.016)), None)                         # nose
    g.paint(g.ellipsoid((sx, f0 + 0.03, -0.035), (0.015, 0.026, 0.02)), 'rivet', shade=-0.1, only='front')
    g.paint(g.ellipsoid((sx, f0 + 0.03, 0.075), (0.07, 0.03, 0.02)) & (y > f0 + 0.018), 'front', shade=0.22, only='front')  # lit dome
    # the handle in the fist (along Z through the origin) on two posts to the back, iron mounts on the planks
    g.put(g.cylinder('z', (0.0, 0.0), 0.011, (-0.055, 0.055)), 'leather')
    for zs in (-1, 1):
        g.put(g.line((0.0, 0.0, zs * 0.055), (0.0, BACK + 0.002, zs * 0.07), 0.008), 'rim')
        g.put(g.box((-0.018, 0.018), (BACK - 0.004, BACK + 0.001), (zs * 0.07 - 0.014, zs * 0.07 + 0.014)), 'rivet')
    # the forearm strap: a leather loop round the forearm 0.19 m back, riveted to the back
    xs = -0.19
    loop = g.cylinder('x', (0.0, 0.0), 0.072, (xs - 0.017, xs + 0.017)) & ~g.cylinder('x', (0.0, 0.0), 0.06, (xs - 0.03, xs + 0.03))
    g.put(loop & (y < BACK + 0.001), 'leather')
    g.paint(loop & (np.abs(x - xs) > 0.013), 'leather', shade=-0.12, only='leather')        # its stitched edges
    for zs in (-1, 1):
        g.put(g.box((xs - 0.02, xs + 0.02), (BACK - 0.006, BACK + 0.001), (zs * 0.066 - 0.01, zs * 0.066 + 0.01)), 'leather')
        g.put(g.ellipsoid((xs, BACK - 0.007, zs * 0.066), (0.006, 0.004, 0.006)), 'rivet', shade=0.1)
