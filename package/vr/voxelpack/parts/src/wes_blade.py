"""Alien Armageddon: Wes's sword (HUD 19458-19463, pickup 19674): a long straight double-edged blade on a ribbed hilt."""


def blade(m):
    # diamond section: 5 high (z -2..2), 3 thick at the ridge, 1 at the edges; the point closes over 7 voxels
    for x in range(0, 80):
        hw = 0 if x < 2 else 1 if x < 6 else 2
        if x >= 62:                                   # the blade widens a little toward the guard (HUD 19460)
            hw = 3
        for dz in range(-hw, hw + 1):
            t = 1 if (abs(dz) <= max(0, hw - 2) and x >= 3) else 0
            if hw == 3 and abs(dz) == 2:
                t = 1
            m.box((x, x), (-t, t), (dz, dz), 'silver')
    # fixed light: the upper bevel bright, the ridge a white line, the lower bevel a step darker
    m.paint((0, 79), (-1, 1), (-3, -1), 'white', shade=5)
    m.paint((0, 79), (-1, 1), (0, 0), 'white', shade=6)
    m.paint((0, 79), (-1, 1), (1, 3), 'silver', shade=4)
    m.paint((0, 79), (0, 0), (-3, -3), 'white', shade=6)
    m.paint((6, 61), (0, 0), (-2, -2), 'white', shade=6)
    m.paint((6, 61), (0, 0), (2, 2), 'silver', shade=2)
    m.paint((62, 79), (0, 0), (3, 3), 'silver', shade=2)
    # a short fuller by the guard
    m.paint((66, 77), (-1, 1), (0, 0), 'steel', shade=3)


def hilt(m):
    # guard: a round collar with a bright rim (the ring above the fist in HUD 19458)
    m.cyl('x', (0, 0), 4.3, (80, 80), 'silver', shade=5)
    m.cyl('x', (0, 0), 3.6, (81, 82), 'steel')
    m.cyl('x', (0, 0), 3.0, (83, 83), 'gunmetal', shade=2)
    # handle: black, 5 across, with seven steel rings (the pickup's banded grip)
    m.cyl('x', (0, 0), 2.4, (84, 104), 'black')
    for x in range(86, 104, 3):
        m.cyl('x', (0, 0), 2.9, (x, x), 'steel', hollow=1.5)
    # pommel cap
    m.cyl('x', (0, 0), 3.3, (105, 106), 'steel')
    m.cyl('x', (0, 0), 2.2, (107, 107), 'gunmetal', shade=2)


PARTS = {
    'wes_blade_blade': (blade, "Wes's sword blade: 80 long, diamond section 5 high and 3 thick, a little wider by the guard, "
                               'fixed light on the upper bevel and ridge, a short fuller.'),
    'wes_blade_hilt': (hilt, "Wes's sword hilt: round guard collar, black handle 5 across with six steel rings, pommel cap."),
}
