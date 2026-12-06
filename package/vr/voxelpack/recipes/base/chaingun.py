"""Duke's chaingun, the Ripper (weapon 3; pickup 22; HUD 2536 idle, 2537-2540 the barrels firing).

Shape after the pickup sprite and Voxel Duke's model of it (looked at, nothing copied): three thin barrels side
by side in a slotted cradle; a chamfered front block with a round boss on its left and a small lug on top; a
short neck; a larger receiver with ribs along the top and vent slots in its flanks, tapering to a ribbed neck;
and the REAR GRIP, a thick ribbed tube that curves up behind the gun, with the red TRIGGER at the front of its
top. A side handle sticks out to the left of the front block for the off hand. Original work, procedural shapes
only. Colours: palette indices sampled from pickup 22 (spritecolour.py).

One model at two densities: the regular one (88 voxels long, 11.6 mm voxels) and, with EDUKE32_VOXEL_HD=1, an
"HD" one at twice the linear resolution with the detail that allows (round barrels with bores and a slotted
cradle, bolts, seams, finer ribbing, a knurled handle, a shaped trigger). Shapes are generated at the density,
never upsampled.

Hold: the trigger hand takes the rear grip (index finger on the red trigger), the off hand the side handle.
Moving parts (counters = kickback_pic; the three shots of a burst are on 3-4, 6-7 and 9-10): the barrels kick
back in turn.
"""
import os

S = 2 if os.environ.get('EDUKE32_VOXEL_HD') else 1


def R(a, b):
    """Regular-density inclusive range -> this density."""
    return (a * S, b * S + S - 1)


def C(v):
    """Regular-density centre coordinate -> this density (centres between voxels stay between voxels)."""
    return v * S + (S - 1) * 0.5


def build(m):
    hd = S == 2
    m.material('barrel', [2, 3, 4, 7, 7, 9, 13], sprite=True)             # pickup 22: barrels
    m.material('block', [2, 3, 4, 6, 7, 9, 14], sprite=True)              # pickup 22: front block
    m.material('recv', [2, 3, 4, 4, 5, 7, 9], sprite=True)                # pickup 22: receiver
    m.material('grip', [2, 3, 4, 5, 7, 9, 12], sprite=True)               # pickup 22: the ribbed rear grip
    m.material('trig', [128, 131, 133, 133, 136, 136, 138], sprite=True)  # pickup 22: the red trigger
    m.material('dark', [0, 1, 1, 2, 2, 3, 4], sprite=True)                # slots, bores, the belly
    ZC = 12                                                  # the barrels' height
    # ---- three thin barrels in a slotted cradle
    for name, yc in (('barrel_l', 4), ('barrel_m', 0), ('barrel_r', -4)):
        with m.group(name):
            m.cyl('x', (C(yc), C(ZC)), 1.6 * S, R(0, 21), 'barrel')
            m.cyl('x', (C(yc), C(ZC)), 0.7 * S, R(0, 0), 'dark', shade=0)
            if hd:
                m.cyl('x', (C(yc), C(ZC)), 3.6, (2, 4), 'block')            # muzzle ring
                m.cyl('x', (C(yc), C(ZC)), 1.6, (0, 2), 'dark', shade=0)    # a real bore
                for x in range(10, 40, 8):
                    m.cyl('x', (C(yc), C(ZC)), 3.5, (x, x), 'barrel', shade=1)
    m.box(R(3, 20), R(-6, 6), R(ZC + 1, ZC + 2), 'block')                  # cradle under the barrels
    m.box(R(3, 4), R(-6, 6), R(ZC - 2, ZC + 2), 'block')                   # its front band
    m.box(R(12, 13), R(-6, 6), R(ZC - 2, ZC + 2), 'block')                 # middle band
    for x in (6, 9, 15, 18):                                               # slots through the cradle floor
        m.paint(R(x, x), R(-5, 5), R(ZC + 2, ZC + 2), 'dark', shade=0)
    # ---- front block: chamfered box, round boss on the left, lug on top
    m.box(R(21, 40), R(-7, 7), R(7, 17), 'block')
    m.box(R(22, 39), R(-6, 6), R(6, 18), 'block')
    m.box(R(23, 38), R(-7, 7), R(8, 16), 'block')
    m.cyl('y', (C(33), C(13)), 2.6 * S, R(7, 8), 'barrel')                 # the boss
    m.cyl('y', (C(33), C(13)), 1.2 * S, R(8, 8), 'dark', shade=1)
    m.box(R(28, 32), R(-2, 2), R(4, 5), 'block')                           # lug
    m.box(R(29, 31), R(-1, 1), R(3, 3), 'recv')
    m.paint(R(21, 21), R(-7, 7), R(7, 17), 'dark', shade=2)                # shadow line where the barrels enter
    if hd:
        for x, z in ((45, 16), (45, 33), (78, 16), (78, 33)):
            for y in (-15, 15):
                m.box((x, x + 1), (y, y), (z, z + 1), 'barrel', shade=6)    # corner bolts
        m.paint((60, 61), (-15, 15), (14, 35), 'dark', shade=1)            # panel seam
        m.cyl('y', (C(33), C(13)), 3.4, (16, 17), 'block', hollow=2.2)     # boss ring
    # ---- side handle for the off hand, out of the block's left
    m.cyl('y', (C(33), C(13)), 1.3 * S, R(8, 22), 'grip')
    m.cyl('y', (C(33), C(13)), 2.0 * S, R(22, 23), 'block')
    if hd:
        for y in range(20, 44, 3):
            m.cyl('y', (C(33), C(13)), 3.1, (y, y), 'recv', hollow=2.4, shade=2)
    # ---- neck, then the receiver with top ribs and flank vents, tapering to the rear
    m.box(R(41, 45), R(-4, 4), R(9, 16), 'recv')
    m.box(R(46, 68), R(-8, 8), R(6, 18), 'recv')
    m.box(R(47, 67), R(-7, 7), R(5, 19), 'recv')
    m.box(R(48, 66), R(-6, 6), R(19, 21), 'dark')                          # belly
    for x in range(50, 63, 3):                                             # ribs along the top
        m.box(R(x, x + 1), R(-5, 5), R(3, 4), 'recv')
    m.box(R(50, 63), R(-2, 2), R(4, 4), 'recv')
    for x in range(53, 61, 2):                                             # vent slots, both flanks
        m.paint(R(x, x), R(-8, 8), R(9, 14), 'dark', shade=0)
    m.wedge(R(69, 74), R(-7, 7), R(6, 18), 'recv', ('x', 'z', 0, 4 * S))
    m.box(R(69, 74), R(-8, 8), R(15, 18), None)
    m.box(R(69, 74), R(-5, 5), R(10, 16), 'recv')
    m.paint(R(69, 70), R(-7, 7), R(8, 12), 'barrel', shade=6)              # the bright facet behind the receiver
    if hd:
        m.paint((92, 137), (-17, 17), (24, 24), 'dark', shade=1)           # seam
        for x, y in ((94, -14), (94, 14), (134, -14), (134, 14)):
            m.box((x, x + 1), (y, y + 1), (10, 10), 'barrel', shade=6)      # top bolts
        for x in range(107, 122, 4):
            m.paint((x + 1, x + 1), (-17, 17), (18, 29), 'recv', shade=6)   # slot highlights
    # ---- ribbed neck and the rear grip curving up behind the gun
    pts = [(72, 0, 13.5), (79, 0, 13.5), (84, 0, 12), (86.5, 0, 8), (86, 0, 4), (83.5, 0, 1), (81, 0, -0.5)]
    for a, b in zip(pts[:-1], pts[1:]):
        m.line([C(v) for v in a], [C(v) for v in b], 2.5 * S, 'grip')
    n = 13 * S
    for i in range(0, n, 2):                                               # the ribs
        t = i / (n - 1) * (len(pts) - 2)
        k = min(int(t), len(pts) - 2)
        p = [C(pts[k][j] + (pts[k + 1][j] - pts[k][j]) * (t - k)) for j in range(3)]
        m.ellipsoid(p, (3.1 * S, 3.2 * S, 3.1 * S), 'grip', shade=5 if i % 4 == 0 else 1)
        m.ellipsoid(p, (2.3 * S, 2.4 * S, 2.3 * S), 'grip')
    m.cyl('x', (C(0), C(-0.5)), 2.6 * S, R(79, 81), 'recv')                # the grip's cap
    # the trigger: red, at the front of the grip's top, under the index finger
    m.box(R(77, 78), R(-1, 1), R(0, 2), 'trig')
    m.box(R(76, 76), R(-1, 1), R(1, 2), 'trig')
    if hd:
        m.box((151, 152), (-1, 2), (1, 2), 'trig', shade=6)
        m.box((153, 157), (-3, 3), (-1, 0), 'recv')                        # trigger housing
    m.glow_material('trig')

    kick = lambda c0: {c0: dict(move=(2 * S, 0, 0)), c0 + 1: dict(move=(1 * S, 0, 0)), c0 + 2: {}}
    m.animate('barrel_l', kick(3))
    m.animate('barrel_m', kick(6))
    m.animate('barrel_r', kick(9))

    m.mark('grip', x=R(83, 89), y=R(-3, 3), z=R(0, 10))                    # the upright part of the rear grip
    m.mark('trigger', x=R(76, 78), z=R(0, 2))
    m.mark('muzzle', x=R(0, 2), y=R(-6, 6), z=R(ZC - 2, ZC + 2))
    m.mark('support', x=R(32, 34), y=R(10, 21), z=R(12, 14))
    m.option(grip_axis=(0.15, 1.0))
