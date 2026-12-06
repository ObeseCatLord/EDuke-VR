"""Duke's chaingun, the Ripper (weapon 3; HUD 2536 idle, 2537-2540 the barrel block at rest and firing; pickup 22).

The HUD art shows it from behind and above: three thick round light grey barrel shrouds side by side, each with
rows of dark vent holes; a pale sloped plate; a dark boxy gunmetal receiver whose flat top carries an olive
panel; a black handle on the left that Duke holds from above; the pickup adds the side profile: the ammo drum
under the receiver's front, vent slots, a small stub under the barrels and a ribbed hose with a red band curving
up at the rear. Original work, procedural shapes only.

One model at two densities: the regular one (88 voxels long, 11.6 mm voxels) and, with EDUKE32_VOXEL_HD=1, an
"HD" one at twice the linear resolution (176 long), modelled with the detail that allows: round vent holes in
staggered rows, muzzle rims and bores, bolts, panel frames and seams, drum ribs, finer hose ribbing, a knurled
handle. Shapes are generated at the density (a cylinder is rounder at HD), never upsampled.

Moving parts (counters = kickback_pic; the three shots of a burst are on 3-4, 6-7 and 9-10):
  barrel_l / barrel_m / barrel_r   each shroud kicks back in turn with its shot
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
    m.material('shroud', [11, 14, 17, 19, 21, 23, 26])       # light grey barrels
    m.material('plate', [14, 17, 20, 22, 24, 26, 28])        # the pale sloped plate
    m.material('panel', [99, 100, 101, 102, 103, 105, 107])  # olive
    # ---- receiver: dark box, bevelled top edges, olive panel in a raised frame
    m.box(R(44, 72), R(-11, 11), R(1, 14), 'gunmetal')
    m.box(R(44, 72), R(-10, 10), R(0, 0), 'gunmetal')
    m.box(R(49, 66), R(-7, 7), R(-1, -1), 'black')                         # panel frame
    m.box(R(50, 65), R(-6, 6), R(-1, -1), 'panel')
    if hd:
        m.box((99, 132), (-14, 15), (-3, -3), 'black')                     # a proper raised bezel
        m.box((101, 130), (-12, 13), (-3, -3), 'panel')
        m.paint((101, 130), (-12, 13), (-3, -3), 'panel', shade=5, only='panel')
        for x in range(104, 130, 6):                                       # display lines
            m.paint((x, x + 3), (-9, 10), (-3, -3), 'panel', shade=2)
        m.paint((101, 130), (-12, -12), (-3, -3), 'panel', shade=6)        # lit edge
        for x, y in ((91, -19), (91, 20), (142, -19), (142, 20)):          # corner bolts on the top deck
            m.box((x, x + 1), (y, y + 1), (-1, -1), 'steel', shade=5)
        m.paint((88, 145), (-22, 23), (14, 14), 'black', shade=1)          # seam round the receiver
        m.paint((118, 118), (-22, 23), (2, 29), 'black', shade=1)          # body split line
    for x in range(54, 66, 3):                                             # vent slots, both sides
        m.paint(R(x, x), R(-11, 11), R(5, 10), 'black', shade=0)
        if hd:
            m.paint((x * 2 + 2, x * 2 + 2), (-22, 23), (10, 21), 'gunmetal', shade=5)   # slot highlight
    m.box(R(72, 74), R(-9, 9), R(2, 13), 'gunmetal')                       # rear cap, stepped
    m.box(R(75, 77), R(-6, 6), R(4, 12), 'black')
    # ---- ammo drum under the front of the receiver (axis across the gun)
    m.cyl('y', (C(49), C(14)), 6.2 * S, R(-9, 9), 'steel')
    m.cyl('y', (C(49), C(14)), 4.0 * S, R(-10, 10), 'gunmetal')            # hub caps
    if hd:
        for y in range(-16, 18, 4):                                        # drum ribs
            m.cyl('y', (C(49), C(14)), 12.9, (y, y), 'gunmetal', hollow=11.5)
        m.cyl('y', (C(49), C(14)), 3.0, (-22, 23), 'black')
    # ---- the pale sloped plate between barrels and receiver
    m.wedge(R(36, 44), R(-13, 13), R(1, 12), 'plate', ('x', 'z', -6 * S, 0))
    m.box(R(36, 44), R(-13, 13), R(8, 12), 'plate')
    m.paint(R(36, 44), R(-13, 13), R(12, 12), 'gunmetal', shade=2)
    if hd:
        m.paint((72, 89), (-1, 0), (2, 25), 'gunmetal', shade=3)           # centre seam
        for y in (-22, 23):
            m.box((80, 81), (y, y), (10, 11), 'steel', shade=6)            # plate bolts
    # ---- three barrel shrouds side by side, each its own moving part
    for name, yc in (('barrel_l', 9), ('barrel_m', 0), ('barrel_r', -9)):
        with m.group(name):
            c = (C(yc), C(6))
            m.cyl('x', c, 4.4 * S, R(3, 36), 'shroud')
            m.cyl('x', c, 4.4 * S, R(1, 2), 'steel')                       # muzzle rim
            m.cyl('x', c, 2.6 * S, R(0, 2), 'black', shade=0)              # bore
            if hd:
                m.cyl('x', c, 9.3, (2, 3), 'silver', hollow=7.4)           # bright rim ring
                m.cyl('x', c, 9.3, (70, 73), 'gunmetal', hollow=7.0)       # collar where it meets the plate
                m.cyl('x', c, 3.6, (0, 1), 'steel', hollow=2.2)            # inner barrel lip
            # vent holes: rows along the top and both flanks
            for row, (dy, dz) in enumerate(((0, -4.4), (-3.1, -3.1), (3.1, -3.1), (-4.4, 0.5), (4.4, 0.5))):
                step, first = (5, 6 + (2 if row in (1, 2) else 0))
                for x in range(first, 35, step):
                    yy, zz = C(yc) + dy * S, C(6) + dz * S
                    if hd:                                                 # a round two-voxel hole with a lit lower lip
                        m.paint((x * 2, x * 2 + 1), (yy - 1, yy + 1), (zz - 1, zz + 1), 'black', shade=0, only='shroud')
                        m.paint((x * 2 + 2, x * 2 + 2), (yy - 1, yy + 1), (zz - 1, zz + 1), 'shroud', shade=6, only='shroud')
                    else:
                        m.paint((x, x), (yy - 0.5, yy + 0.5), (zz - 0.5, zz + 0.5), 'black', shade=0, only='shroud')
    m.box(R(30, 35), R(-13, 13), R(9, 11), 'gunmetal')                     # clamp under the three shrouds
    m.box(R(31, 34), R(-2, 2), R(11, 18), 'black')                         # the stub under the barrels (off hand)
    if hd:
        for z in range(24, 36, 3):
            m.paint((62, 69), (-4, 5), (z, z), 'gunmetal', shade=3)        # stub grooves
        m.box((60, 71), (-27, 28), (17, 17), 'steel', shade=5)             # clamp top strap
    # ---- the handle on the left: a bar sticking out sideways, held from above
    m.box(R(62, 68), R(11, 13), R(3, 9), 'gunmetal')                       # its bracket
    m.cyl('y', (C(65), C(6)), 2.6 * S, R(13, 25), 'black')
    m.cyl('y', (C(65), C(6)), 3.2 * S, R(25, 26), 'gunmetal')              # end cap
    if hd:
        for y in range(28, 50, 3):
            m.cyl('y', (C(65), C(6)), 5.6, (y, y), 'gunmetal', hollow=4.4, shade=2)    # knurling rings
        for x, z in ((125, 7), (136, 7), (125, 18), (136, 18)):
            m.box((x, x + 1), (27, 27), (z, z + 1), 'steel', shade=6)      # bracket screws
    # ---- ribbed hose curving up at the rear, red band at its end
    pts = [(77, 0, 8), (81, 0, 8), (85, 0, 5), (86, 0, 0), (84, 0, -4), (81, 0, -6)]
    for (a, b) in zip(pts[:-1], pts[1:]):
        m.line([C(v) for v in a], [C(v) for v in b], 2.2 * S, 'black')
    n = 14 * S
    for i in range(n):                                                     # ribs
        if i % 2:
            continue
        t = i / (n - 1) * (len(pts) - 1)
        k = min(int(t), len(pts) - 2)
        p = [C(pts[k][j] + (pts[k + 1][j] - pts[k][j]) * (t - k)) for j in range(3)]
        m.ellipsoid(p, (0.9 * S, 2.9 * S, 2.9 * S) if k < 1 else (2.7 * S, 2.9 * S, 2.7 * S), 'gunmetal')
    m.ellipsoid([C(81), C(0), C(-6)], (1.6 * S, 2.7 * S, 2.7 * S), 'red')
    m.box(R(78, 80), R(-2, 2), R(-8, -5), 'steel')                         # the coupling the hose ends in

    kick = lambda c0: {c0: dict(move=(2 * S, 0, 0)), c0 + 1: dict(move=(1 * S, 0, 0)), c0 + 2: {}}
    m.animate('barrel_l', kick(3))
    m.animate('barrel_m', kick(6))
    m.animate('barrel_r', kick(9))

    m.mark('grip', x=R(63, 67), y=R(14, 24), z=R(4, 8))
    m.mark('muzzle', x=R(0, 2), y=R(-4, 4), z=R(2, 10))
    m.mark('support', x=R(31, 34), y=R(-2, 2), z=R(12, 18))
    m.option(handlebar=True)
