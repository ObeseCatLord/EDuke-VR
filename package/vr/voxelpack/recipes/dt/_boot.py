"""Demon Throne: the gunslinger's kick (HUD 9422 / 9423, WGR2HUD.CON draw_duke_kicks): his right foot in a dark blue
cloth boot with a steel toe cap and three overlapping steel lames over the instep, a tan leather strap round the
shin with a pale welt above it, the blue leg above (the game shows the foot, so the kick has a model, as Duke's
Mighty Foot). Built by build_boot.py game=dt (not a held weapon: no grip) into the Demon Throne overlay
(exports/eduke32/games/dt/vr_boot.md3). Coordinates as recipes/base/_boot.py: x from the toe (small) to the heel, y
to the left, z down with the sole's underside at z = 0. Original work, procedural shapes and standard materials only.
(The knight kicks with an armoured sabaton, HUD 9323 / 9324: not modelled.)"""


def build(m):
    # sole: rounded toe, the heel block, a welt
    m.cyl('z', (7, 0), 6.6, (-2, 0), 'rubber')
    m.box((7, 39), (-6, 6), (-2, 0), 'rubber')
    m.cyl('z', (34, 0), 6.4, (-2, 0), 'rubber')
    m.box((0, 26), (-7, 7), (0, 0), None)
    m.box((27, 40), (-6, 6), (-4, -3), 'rubber')
    m.paint((0, 40), (-7, 7), (-2, -2), 'gunmetal', shade=3)
    for x in list(range(2, 25, 3)) + list(range(29, 40, 3)):
        m.paint((x, x), (-6, 6), (-3, 0), 'black', shade=0, only='rubber')
    # the blue cloth upper: vamp rising to the ankle, heel counter, the shaft
    m.ellipsoid((8, 0, -6), (8, 6.4, 4.6), 'navy')
    for x in range(8, 30):
        top = -9 - (x - 8) * 0.42
        m.box((x, x), (-6, 6), (top, -3), 'navy')
        m.box((x, x), (-5, 5), (top - 1, top - 1), 'navy')
    m.box((28, 38), (-6, 6), (-18, -5), 'navy')
    m.cyl('z', (35, 0), 5.6, (-18, -5), 'navy')
    m.cyl('z', (30, 0), 7.2, (-30, -17), 'blue', squash=0.9)
    # the steel toe cap and three overlapping lames over the instep (HUD 9423), each lit along its upper edge
    m.ellipsoid((7, 0, -6), (8.4, 6.9, 5.2), 'steel')
    m.box((-2, 22), (-8, 8), (-3, 1), None)                              # (the cap stops above the sole)
    m.cyl('z', (7, 0), 6.6, (-2, 0), 'rubber')
    m.box((7, 14), (-6, 6), (-2, 0), 'rubber')
    for i, x0 in enumerate((15, 19, 23)):
        top = -11 - (x0 - 8) * 0.42
        m.box((x0, x0 + 4), (-7, 7), (int(top) - 1, int(top) + 3), 'steel')
        m.box((x0, x0 + 4), (-8, -7), (int(top), int(top) + 5), 'steel')
        m.box((x0, x0 + 4), (7, 8), (int(top), int(top) + 5), 'steel')
        m.paint((x0, x0), (-8, 8), (int(top) - 1, int(top) + 5), 'silver', shade=6, only='steel')
        m.paint((x0 + 4, x0 + 4), (-8, 8), (int(top) - 1, int(top) + 5), 'gunmetal', shade=1, only='steel')
    # the leg: blue cloth to the top, a tan leather strap round the shin with a pale welt, soft folds
    m.cyl('z', (30.5, 0), 8.2, (-46, -30), 'blue', squash=0.92)
    m.cyl('z', (30.5, 0), 8.9, (-36, -31), 'tan', squash=0.92)
    m.cyl('z', (30.5, 0), 8.9, (-37, -37), 'cream', shade=5, squash=0.92)
    m.paint((20, 42), (-9, 9), (-34, -34), 'tan', shade=2, only='tan')
    for z in (-41, -44):
        m.paint((20, 42), (-9, 9), (z, z), 'blue', shade=1, only='blue')
    for z in (-24, -27):
        m.paint((20, 42), (-9, 9), (z, z), 'navy', shade=1, only='blue')
