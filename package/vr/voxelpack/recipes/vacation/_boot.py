"""Life's a Beach kick (reskin of the Mighty Foot; HUD 2521 / 2522): Duke's bare right foot in a leather sandal,
with the bare shin above it.

The add-on has no pickup for it; the HUD frames show the foot from the player's eyes: five toes with nails, a
flat brown leather sole, one wide strap over the toes' roots, a strap round the ankle with a side strap down
to the sole on each side and one down the heel. Built by build_boot.py (addon=vacation), not a held weapon: no
grip. Coordinates as recipes/base/_boot.py: x from the toes (small) to the heel, y to the left (the big toe is
on the left: a right foot), z down with the sole's underside at z = 0. Original work, procedural shapes only.
"""


def build(m):
    m.material('skin', [46, 48, 51, 54, 55, 57, 58], sprite=True)          # sampled from HUD 2522 (index numbers only)
    m.material('strap', [34, 35, 36, 37, 38, 40, 41])
    m.material('sole', [33, 34, 35, 36, 38, 40, 42])
    # the foot: heel, instep rising to the ankle, the ball, five toes
    m.ellipsoid((33, 0, -8), (6.5, 5.4, 6.2), 'skin')
    for x in range(10, 31):
        top = -6.0 - (x - 10) * 0.42
        half = 5.6 - (x - 10) * 0.04
        m.ellipsoid((x, 0, -2.5), (0.6, half, -top - 2.5), 'skin')
        m.box((x, x), (-int(half), int(half)), (-4, -3), 'skin')
    toes = [(4.6, 1.9, 1, -6.2), (1.3, 1.3, 2, -5.4), (-1.2, 1.2, 3, -5.0), (-3.5, 1.1, 4, -4.6), (-5.5, 1.0, 6, -4.2)]
    for y, r, x0, top in toes:                                             # (centre, half width, tip, height)
        m.ellipsoid(((x0 + 10) / 2, y, (top - 3) / 2 + 0.2), ((10 - x0) / 2 + 1.2, r, (-3 - top) / 2 + 0.6), 'skin')
        m.paint((x0, x0 + 1), (y - r + 0.4, y + r - 0.4), (top - 1, top + 0.6), 'cream', shade=6)     # the nail
    for y in (3.0, 0.1, -2.4, -4.5):                                       # the gaps between the toes
        m.box((0, 7), (y, y), (-9, -3), None)
    # the shin and calf, bare
    for z in range(-44, -11):
        m.cyl('z', (31.5 - (z + 12) * 0.02, 0), 5.0 + min(1.6, (-12 - z) * 0.07), (z, z), 'skin', squash=0.92)
    m.ellipsoid((27, 5, -13), (2.0, 1.2, 1.6), 'skin')                     # ankle bones
    m.ellipsoid((28, -5, -12.5), (2.0, 1.2, 1.6), 'skin')
    # sole: a flat slab a little larger than the foot, rounded at both ends, a darker edge and a stitched welt
    m.cyl('z', (7, 0), 7.0, (-2, 0), 'sole')
    m.box((7, 34), (-7, 7), (-2, 0), 'sole')
    m.cyl('z', (34, 0), 6.6, (-2, 0), 'sole')
    m.paint((0, 41), (-8, 8), (-1, -1), 'sole', shade=1)
    for x in range(3, 40, 3):                                              # tread grooves across the underside
        m.paint((x, x), (-6, 6), (0, 0), 'sole', shade=0)
    # straps: over the toes' roots; round the ankle; side straps and the heel strap down to the sole
    for x in range(9, 14):
        m.box((x, x), (-6, 6), (-9, -8), 'strap')
        m.box((x, x), (-7, -6), (-8, -3), 'strap')
        m.box((x, x), (6, 7), (-8, -3), 'strap')
    m.paint((9, 13), (-7, 7), (-10, -3), 'strap', only='skin')
    m.cyl('z', (31, 0), 6.6, (-14, -12), 'strap', hollow=5.0, squash=0.92)
    for y in (-6, 6):
        m.line((25, y, -3), (29, y, -12), 0.9, 'strap')
    m.line((39, 0, -3), (37, 0, -12), 1.0, 'strap')
    m.paint((30, 32), (6, 7), (-14, -12), 'steel', shade=5)                # the buckle
    m.box((-4, 46), (-12, 12), (1, 20), None)                              # nothing below the sole
