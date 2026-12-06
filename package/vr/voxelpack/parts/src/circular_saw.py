"""Alien Armageddon: the circular saw (HUD 8859-8861, pickup 36): a spiked saw disc lying flat ahead of a dark engine."""
import math

CX, CY, ZB = 11, 0, 6            # disc centre and its plane


def blade(m):
    # the disc: one voxel thick, lying flat, shaded in sectors like a ground blade
    m.cyl('z', (CX, CY), 10.3, (ZB, ZB), 'silver')
    for x in range(CX - 11, CX + 12):
        for y in range(-11, 12):
            r = math.hypot(x - CX, y - CY)
            if r > 10.3:
                continue
            a = math.atan2(y - CY, x - CX)
            sec = int((a + math.pi) / (2 * math.pi) * 12) % 2
            m.paint((x, x), (y, y), (ZB, ZB), 'steel', shade=(2 if sec else 3) if r < 8.3 else 5)
    # long spikes all round the front (HUD 8859: the white teeth), swept back a little
    n = 18
    for k in range(n):
        a = 2 * math.pi * k / n
        if math.cos(a) > 0.45:                      # behind the guard
            continue
        p0 = (CX + 9.5 * math.cos(a), CY + 9.5 * math.sin(a), ZB)
        p1 = (CX + 12.8 * math.cos(a + 0.16), CY + 12.8 * math.sin(a + 0.16), ZB)
        m.line(p0, p1, 0.8, 'silver', shade=5)
        m.line(p1, p1, 0.8, 'white', shade=6)
    # hub: a dark boss with a bright nut, above and below the disc
    m.cyl('z', (CX, CY), 3.2, (ZB - 2, ZB + 2), 'gunmetal')
    m.cyl('z', (CX, CY), 1.6, (ZB - 3, ZB - 3), 'silver', shade=5)
    m.paint((CX, CX), (CY, CY), (ZB - 3, ZB - 3), 'black', shade=1)


def guard(m):
    # hazard-striped guard round the rear of the disc: a wall with a lip over and under the blade
    for x in range(CX - 14, CX + 15):
        for y in range(-14, 15):
            r = math.hypot(x - CX, y - CY)
            a = math.atan2(y - CY, x - CX)
            if math.cos(a) <= 0.40:
                continue
            band = int((a + math.pi) * 13.0 / 1.8) % 2
            mat = 'gold' if band else 'black'
            if 11.0 < r <= 12.9:
                m.box((x, x), (y, y), (ZB - 2, ZB + 2), mat, shade=5 if band else 2)
            elif 8.6 < r <= 11.0:
                m.box((x, x), (y, y), (ZB - 2, ZB - 2), mat, shade=6 if band else 2)
                m.box((x, x), (y, y), (ZB + 2, ZB + 2), mat, shade=3 if band else 1)


def body(m):
    # arm from the hub to the engine
    m.box((14, 26), (-2, 2), (ZB - 2, ZB + 2), 'gunmetal')
    m.box((14, 26), (-1, 1), (ZB - 3, ZB - 3), 'gunmetal', shade=5)
    # engine block: chamfered, 19 long, 11 wide, 11 high
    for z, hw in ((2, 3), (3, 4), (4, 5), (5, 5), (6, 5), (7, 5), (8, 5), (9, 5), (10, 5), (11, 4), (12, 3)):
        m.box((25, 43), (-hw, hw), (z, z), 'gunmetal')
    m.box((24, 24), (-3, 3), (4, 10), 'gunmetal', shade=2)
    m.box((44, 44), (-3, 3), (4, 10), 'black', shade=2)
    # top deck: a raised dark cover with three bright bolts down the right side (HUD 8859)
    m.box((27, 41), (-2, 2), (1, 1), 'black', shade=3)
    for x in (29, 35, 41):
        m.paint((x, x + 1), (-4, -3), (2, 3), 'silver', shade=5)
        m.paint((x, x), (-4, -4), (3, 3), 'black', shade=1)
        m.paint((x, x), (4, 4), (3, 3), 'steel', shade=4)
    # yellow band and hazard chevrons on the flanks, panel lines, the red lamp at the rear (pickup 36)
    for side in (-5, 5):
        m.paint((26, 42), (side, side), (5, 5), 'gold', shade=5)
        for x in (27, 29, 31):
            m.paint((x, x), (side, side), (6, 8), 'gold', shade=4)
            m.paint((x + 1, x + 1), (side, side), (6, 8), 'black', shade=1)
        m.paint((34, 34), (side, side), (6, 10), 'black', shade=1)
        m.paint((38, 38), (side, side), (6, 10), 'black', shade=1)
        m.paint((41, 42), (side, side), (8, 9), 'red', shade=5)
    # brown drive cog low on the left, with teeth and a dark axle hole
    m.cyl('y', (29, 13), 3.7, (2, 5), 'wood')
    for k in range(8):
        a = 2 * math.pi * k / 8 + 0.2
        cx, cz = 29 + 4.2 * math.cos(a), 13 + 4.2 * math.sin(a)
        m.box((round(cx), round(cx)), (2, 5), (round(cz), round(cz)), 'wood', shade=5)
    m.paint((28, 30), (5, 5), (12, 14), 'black', shade=1)
    m.paint((29, 29), (5, 5), (13, 13), 'steel', shade=4)
    # two steel exhaust tubes low on the left front
    m.cyl('x', (7, 10), 2.3, (20, 25), 'steel', hollow=1.2)
    m.cyl('x', (4, 13), 2.3, (19, 24), 'steel', hollow=1.2)
    m.box((22, 25), (4, 6), (9, 12), 'gunmetal', shade=2)
    # carrying handle over the top
    m.box((27, 28), (-1, 1), (-3, 1), 'black')
    m.box((38, 39), (-1, 1), (-3, 1), 'black')
    m.box((27, 39), (-1, 1), (-4, -3), 'black')
    m.paint((28, 38), (-1, 1), (-4, -4), 'gunmetal', shade=4)


def grip(m):
    # raked rear grip, 5 wide with rounded front and back, and the trigger ahead of it
    for i, z in enumerate(range(13, 24)):
        x0 = 37 + i // 4
        m.box((x0 + 1, x0 + 4), (-2, 2), (z, z), 'rubber')
        m.box((x0, x0 + 5), (-1, 1), (z, z), 'rubber')
        if i % 2 == 0 and i > 1:
            m.paint((x0 + 1, x0 + 4), (-2, -2), (z, z), 'rubber', shade=6)
            m.paint((x0 + 1, x0 + 4), (2, 2), (z, z), 'rubber', shade=6)
    m.box((35, 36), (0, 0), (13, 15), 'steel', shade=4)


PARTS = {
    'circular_saw_blade': (blade, 'Circular saw disc: flat, 21 across, sector shading, 12 swept spikes round the front, hub with a nut.'),
    'circular_saw_guard': (guard, 'Circular saw guard: yellow / black hazard-striped wall with lips round the rear of the disc.'),
    'circular_saw_body': (body, 'Circular saw engine: arm, chamfered block with bolts, yellow flank bands, brown drive cog, two '
                                'exhaust tubes, red lamps, carrying handle.'),
    'circular_saw_grip': (grip, 'Circular saw rear grip: raked, 5 wide, ribbed, with the trigger blade.'),
}
