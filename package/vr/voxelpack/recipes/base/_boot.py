"""The Mighty Foot (weapon 0; HUD 2521 / 2522): Duke's black lace-up combat boot under a blue jeans leg.

Built by build_boot.py (not a held weapon: no grip). Coordinates: x from the toe (small) to the heel, y to the
left, z down with the sole's underside at z = 0. Original work, procedural shapes only.
"""


def build(m):
    m.material('leather', [1, 2, 3, 4, 5, 7, 9])
    m.material('jeans', [82, 84, 86, 88, 90, 92, 94])
    # sole: rounded toe, a raised heel block, a welt line
    m.cyl('z', (7, 0), 6.6, (-2, 0), 'rubber')
    m.box((7, 39), (-6, 6), (-2, 0), 'rubber')
    m.cyl('z', (34, 0), 6.4, (-2, 0), 'rubber')
    m.box((0, 26), (-7, 7), (0, 0), None)                                  # the heel stands proud of the instep
    m.box((27, 40), (-6, 6), (-4, -3), 'rubber')
    m.paint((0, 40), (-7, 7), (-2, -2), 'gunmetal', shade=3)               # welt
    for x in list(range(2, 25, 3)) + list(range(29, 40, 3)):               # tread: lugs across the sole and the heel block
        m.paint((x, x), (-6, 6), (-3, 0), 'black', shade=0, only='rubber')
    # upper: toe cap, vamp rising to the ankle, heel counter
    m.ellipsoid((8, 0, -6), (8, 6.4, 4.6), 'leather')
    for x in range(8, 30):
        top = -9 - (x - 8) * 0.42
        m.box((x, x), (-6, 6), (top, -3), 'leather')
        m.box((x, x), (-5, 5), (top - 1, top - 1), 'leather')
    m.box((28, 38), (-6, 6), (-18, -5), 'leather')
    m.cyl('z', (35, 0), 5.6, (-18, -5), 'leather')
    m.paint((9, 12), (-6, 6), (-9, -4), 'leather', shade=1)                # toe cap seam
    # shaft up to the cuff
    m.cyl('z', (30, 0), 7.2, (-27, -17), 'leather', squash=0.9)
    m.cyl('z', (30, 0), 7.6, (-28, -27), 'leather', squash=0.9)           # padded collar
    # laces: a tongue strip up the front with crossed laces and bright eyelets
    for i, x in enumerate(range(13, 24, 2)):
        z = int(round(-11 - (x - 8) * 0.42))
        m.box((x, x), (-2, 2), (z, z), 'steel', shade=4)
        m.box((x, x), (-3, -3), (z, z), 'white', shade=6)
        m.box((x, x), (3, 3), (z, z), 'white', shade=6)
    for z in range(-26, -17, 2):
        m.box((22, 22), (-2, 2), (z, z), 'steel', shade=4)
        m.box((22, 22), (-3, -3), (z, z), 'white', shade=6)
        m.box((22, 22), (3, 3), (z, z), 'white', shade=6)
    # jeans leg over the boot top, with a turned hem and a few folds
    m.cyl('z', (30.5, 0), 8.6, (-44, -27), 'jeans', squash=0.92)
    m.cyl('z', (30.5, 0), 9.2, (-29, -27), 'jeans', squash=0.92)
    for z in (-33, -38, -42):
        m.paint((20, 41), (-9, 9), (z, z), 'jeans', shade=1)
    m.paint((38, 40), (0, 0), (-44, -29), 'jeans', shade=5)                # back seam
