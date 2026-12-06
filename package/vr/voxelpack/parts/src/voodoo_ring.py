"""Life's a Beach Voodoo Ring (vacation.grp HUD 2554-2557, pickup 25): a dark metal skull ring with two bone
charms on cords. Shared by the shrinker (green eye) and the expander (red eye) reskins: the eye that lights up is
drawn in the material 'green' at (-8, -1, -1); each recipe paints it in its own colour.

Coordinates: the finger runs along y through (x, z) = (0, 0); the skull bezel faces the muzzle (-x)."""

SKULL = ('.XXX.',
         'XXXXX',
         'XoXgX',
         'XXnXX',
         '.XXX.',
         '.tTt.')


def ring(m):
    # band: a chunky ring round the finger, 3 wide, a lit rim on each edge
    m.cyl('y', (0, 0), 5.3, (-1, 1), 'gunmetal', hollow=3.7)
    m.cyl('y', (0, 0), 5.3, (-1, -1), 'steel', hollow=4.6)
    m.cyl('y', (0, 0), 5.3, (1, 1), 'steel', hollow=4.6)
    # shoulders: the band widens into the bezel
    m.box((-5, -3), (-2, 2), (-4, 4), 'gunmetal')
    m.box((-5, -4), (-3, 3), (-3, 3), 'gunmetal')
    m.cyl('y', (0, 0), 3.7, (-3, 3), None)                       # the finger hole stays open
    # bezel: a square plate with clipped corners, a raised frame and a rivet in every corner (HUD 2556)
    m.box((-7, -6), (-4, 4), (-4, 4), 'gunmetal')
    m.box((-8, -8), (-4, 4), (-4, 4), 'black')
    m.box((-8, -8), (-3, 3), (-3, 3), None)
    m.box((-8, -8), (-3, 3), (-3, 3), 'black', shade=1)          # the sunk field behind the skull
    for y in (-1, 1):
        for z in (-1, 1):                                        # a round stud on every corner, standing out past it
            m.box((-8, -7), (4 * y, 5 * y), (4 * z, 5 * z), 'silver', shade=4)
            m.box((-8, -8), (4 * y, 4 * y), (4 * z, 4 * z), 'silver', shade=6)
    for z in (-6, -5, 5, 6):                                     # lugs: a bail on top, the cords' tie bar underneath
        m.box((-8, -6), (-3, 3) if abs(z) == 5 else (-2, 2), (z, z), 'gunmetal' if abs(z) == 5 else 'steel')
    m.paint((-8, -8), (-3, 3), (-4, -4), 'steel', shade=4)       # the frame's top edge catches the light
    m.paint((-8, -8), (-3, 3), (4, 4), 'black', shade=2)
    # skull: 5 x 6, one voxel proud of the field; the sockets and the nose are holes down to the field
    for r, row in enumerate(SKULL):
        for c, ch in enumerate(row):
            y, z = 2 - c, r - 3
            if ch in 'XtT':
                m.box((-9, -9), (y, y), (z, z), 'white', shade={'X': 6 if r < 2 else 5, 't': 4, 'T': 6}[ch])
            elif ch == 'o':
                m.paint((-8, -8), (y, y), (z, z), 'black', shade=0)
            elif ch == 'n':
                m.paint((-8, -8), (y, y), (z, z), 'black', shade=0)
            elif ch == 'g':                                      # the eye that lights up
                m.paint((-8, -8), (y, y), (z, z), 'green', shade=3)
    m.paint((-9, -9), (-2, 2), (-3, -3), 'white', shade=6)


def charms(m):
    # two cords tied to the underside of the bezel, each with a knot bead and a little bone at its end
    for y, n in ((-2, 9), (2, 13)):
        z0 = 7
        m.box((-7, -7), (y, y), (z0, z0 + n), 'steel', shade=2)
        for k in range(1, n, 2):
            m.paint((-7, -7), (y, y), (z0 + k, z0 + k), 'gunmetal', shade=2)        # twisted cord
        kz = z0 + n // 2
        m.box((-8, -6), (y, y), (kz, kz), 'silver', shade=5)                         # knot bead
        m.box((-7, -7), (y - 1, y + 1), (kz, kz), 'silver', shade=4)
        b = z0 + n + 1                                                               # the bone
        m.box((-7, -7), (y, y), (b, b + 4), 'cream', shade=5)
        for bz in (b, b + 4):
            m.box((-7, -7), (y - 1, y + 1), (bz, bz), 'cream', shade=6)
            m.box((-8, -6), (y, y), (bz, bz), 'cream', shade=4)


PARTS = {
    'voodoo_ring_ring': (ring, 'Voodoo ring: chunky dark metal band round the finger (axis y), square riveted bezel '
                               'on the front with a white skull; the eye socket that lights up is drawn in green (the recipes repaint it).'),
    'voodoo_ring_charms': (charms, 'Voodoo ring charms: two twisted cords hanging from the bezel, each with a knot bead '
                                   'and a small bone.'),
}
