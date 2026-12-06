"""Alien Armageddon: the blade launcher (HUD 19925-19930, pickup 19931): a two-pronged fork that spins up and throws
saw blades, on a dark engine."""
import math

BX, BZ = 12, -1                  # the saw blade's centre (x) and plane (z)


def _yc(x):
    return 13.0 - 5.5 * x / 36.0                    # the prongs close in toward the engine


def fork(m):
    for side in (1, -1):
        for x in range(0, 38):
            yc = side * _yc(x)
            r = 2.7 if x > 2 else 1.7 + 0.4 * x      # tips cut to a point
            m.cyl('x', (yc, 2), r, (x, x), 'warmgrey')
            y0 = int(round(yc))
            # bright crease along the flank, dark underside (HUD 19925)
            m.paint((x, x), (y0 + side * 2, y0 + side * 3), (2, 2), 'silver', shade=6)
            if x > 3:
                # dark rail on top, with a lit edge and a row of slots
                m.box((x, x), (y0 - 1, y0 + 1), (-2, -1), 'black', shade=2)
                m.paint((x, x), (y0 + side, y0 + side), (-2, -2), 'gunmetal', shade=4)
                if 8 <= x <= 20 and x % 2 == 0:
                    m.paint((x, x), (y0 + side, y0 + side), (-1, -1), 'steel', shade=5)
        # dark collars where the prong meets the engine, a clamp half way
        for x0 in (22, 33):
            for x in (x0, x0 + 1, x0 + 2):
                m.cyl('x', (side * _yc(x), 2), 3.4, (x, x), 'black')
        m.cyl('x', (side * _yc(23), 2), 3.4, (23, 23), 'gunmetal', shade=4)
    # cross arm and the carrier under the blade, with the orange lamp of the pickup
    m.box((BX - 1, 36), (-1, 1), (3, 5), 'gunmetal')
    m.box((26, 31), (-1, 1), (2, 2), 'orange', shade=5)
    m.box((32, 36), (-7, 7), (1, 5), 'black')
    m.box((33, 35), (-6, 6), (0, 0), 'gunmetal', shade=4)
    for y in (-5, -2, 1, 4):                         # spikes / fins on the yoke (HUD 19925)
        m.box((31, 31), (y, y + 1), (2, 3), 'black', shade=1)


def blade(m):
    # the saw blade lying flat between the prongs: grey steel, rusty toward one side, 20 teeth
    R = 8.8
    for x in range(BX - 10, BX + 11):
        for y in range(-10, 11):
            r = math.hypot(x - BX, y)
            a = math.atan2(y, x - BX)
            tooth = int((a + math.pi) / (2 * math.pi) * 20 + 0.5) % 2 == 0
            if r <= R or (r <= R + 1.0 and tooth):
                rust = (y < -3 and r > 5.5) or (r > 7.0 and x > BX + 2)
                mat = 'orange' if (rust and (x * 7 + y * 3) % 3 == 0) else 'silver'
                sh = 6 if r > R - 1.2 else (3 if int((a + math.pi) / (2 * math.pi) * 10) % 2 else 4)
                m.box((x, x), (y, y), (BZ, BZ), mat, shade=sh if mat == 'silver' else 4)
    m.box((BX - 1, BX + 1), (-1, 1), (BZ - 1, BZ + 1), 'gunmetal', shade=2)
    # spindle through it, with the flat knob on top
    m.cyl('z', (BX, 0), 1.0, (-7, 4), 'warmgrey')
    m.paint((BX, BX), (0, 0), (-3, -2), 'orange', shade=4)
    m.cyl('z', (BX, 0), 2.6, (-8, -8), 'silver', shade=5)
    m.cyl('z', (BX, 0), 1.6, (-9, -9), 'white', shade=6)


def engine(m):
    # dark organic housing: three swellings, ribbed
    m.ellipsoid((46, 0, 2), (12, 9, 5.5), 'black')
    m.ellipsoid((43, 0, 0), (7, 7, 5), 'gunmetal')
    m.ellipsoid((52, -2, 0), (6, 6, 5), 'gunmetal')
    m.box((36, 58), (-9, 9), (8, 12), None)
    m.box((38, 55), (-5, 5), (7, 7), 'black', shade=1)
    # steel ribs sweeping back over the top (the pickup's bright curves)
    for y0, y1 in ((-6, -1), (2, 7)):
        for x in range(37, 49):
            y = y0 + (y1 - y0) * (x - 37) / 11.0
            m.decal('top', (x, int(round(y))), ['s'], {'s': ['steel', 5]})
    for x in (39, 42, 45):
        m.decal('top', (x, -1), ['d', 'd', 'd'], {'d': ['black', 1]})
    # the round dial on the right rear, a bright ring with a dark centre and a bolt
    m.cyl('z', (52, -3), 3.6, (-6, -4), 'gunmetal')
    m.cyl('z', (52, -3), 3.0, (-7, -7), 'silver', shade=5)
    m.cyl('z', (52, -3), 1.6, (-7, -7), 'gunmetal', shade=2)
    m.paint((52, 52), (-3, -3), (-7, -7), 'white', shade=6)
    m.paint((54, 54), (-2, -2), (-7, -7), 'orange', shade=4)
    # vents down the left flank
    for x in (40, 42, 44, 46, 48):
        m.decal('left', (x, 1), ['v', 'v', 'v'], {'v': ['black', 0]})
        m.decal('right', (x, 1), ['v', 'v', 'v'], {'v': ['black', 0]})
    # cocking lever out of the rear, to the right
    m.line((56, -3, 1), (62, -7, 0), 1.0, 'warmgrey')
    m.line((62, -7, 0), (62, -7, 0), 1.4, 'silver', shade=5)


def grip(m):
    # raked pistol grip under the engine, 5 wide, and the trigger in its guard
    for i, z in enumerate(range(8, 20)):
        x0 = 47 + i // 4
        m.box((x0 + 1, x0 + 5), (-2, 2), (z, z), 'rubber')
        m.box((x0, x0 + 6), (-1, 1), (z, z), 'rubber')
        if i % 2 == 1 and i > 2:
            m.paint((x0 + 1, x0 + 5), (-2, -2), (z, z), 'rubber', shade=6)
            m.paint((x0 + 1, x0 + 5), (2, 2), (z, z), 'rubber', shade=6)
    m.box((40, 40), (-1, 1), (8, 12), 'black', shade=2)
    m.box((40, 47), (-1, 1), (13, 13), 'black', shade=2)
    m.box((44, 45), (0, 0), (8, 10), 'steel', shade=4)


PARTS = {
    'blade_launcher_fork': (fork, 'Blade launcher fork: two round steel prongs closing in toward the engine, dark slotted top rails, '
                                  'collars, the yoke and the carrier arm with an orange lamp.'),
    'blade_launcher_blade': (blade, 'Blade launcher saw blade: flat toothed disc 19 across, rusty on one side, on a spindle with a flat knob.'),
    'blade_launcher_engine': (engine, 'Blade launcher engine: dark swollen housing with steel ribs, a round dial, flank vents and a cocking lever.'),
    'blade_launcher_grip': (grip, 'Blade launcher grip: raked 5-wide pistol grip, trigger guard and trigger.'),
}
