"""Alien Armageddon thermal detonator (HUD 20713 / 20717 / 20718, pickup 20717): a chrome ball of eight
segments with a black belt, blue lights in the belt and a blue arming button with a thumb slot on top."""
import math

R = 11.5


def ball(m):
    m.ellipsoid((0, 0, 0), (R, R, R), 'silver')
    # eight segment seams (meridians), stopping short of the pole caps
    for k in range(4):
        a = math.radians(22.5 + 45 * k)
        s, c = math.sin(a), math.cos(a)
        for x in range(-12, 13):
            for y in range(-12, 13):
                if abs(x * s - y * c) < 0.55:
                    m.paint((x, x), (y, y), (-9, -1), 'steel', shade=3, only='silver')
                    m.paint((x, x), (y, y), (2, 9), 'steel', shade=1, only='silver')
    # a pale line beside every seam on the upper half: the bevel of each plate catching the light
    for k in range(4):
        a = math.radians(22.5 + 45 * k)
        s, c = math.sin(a), math.cos(a)
        for x in range(-12, 13):
            for y in range(-12, 13):
                d = x * s - y * c
                if 0.55 <= d < 1.5:
                    m.paint((x, x), (y, y), (-9, -3), 'white', shade=5, only='silver')
    # the belt: a groove two voxels high just below the middle, black inside
    m.cyl('z', (0, 0), R + 1, (0, 1), None, hollow=R - 1.2)
    m.cyl('z', (0, 0), R - 1.2, (0, 1), 'black', shade=1)
    m.cyl('z', (0, 0), R - 0.2, (-1, -1), 'steel', shade=2, hollow=R - 1.6)      # the lips of the groove
    m.cyl('z', (0, 0), R - 0.2, (2, 2), 'steel', shade=1, hollow=R - 1.6)
    # pole caps: a raised disc on top, a flat dark foot underneath
    m.cyl('z', (0, 0), 3.6, (-12, -11), 'silver', shade=5)
    m.cyl('z', (0, 0), 4.4, (-11, -11), 'steel', shade=3, hollow=3.6)
    m.cyl('z', (0, 0), 4.2, (11, 11), 'steel', shade=1)
    m.cyl('z', (0, 0), 2.2, (12, 12), 'gunmetal', shade=2)
    m.cyl('z', (0, 0), 0.8, (12, 12), 'black', shade=0)


def controls(m):
    # the lights in the belt: a window of four blue lamps on each flank and one at the back
    for sy in (-1, 1):
        y = sy * 10
        m.box((-4, 4), (y, y), (0, 1), 'navy', shade=3)
        for x in (-4, -2, 0, 2, 4):
            m.box((x, x), (y, y), (0, 1), 'lblue', shade=4 if x % 4 else 6)
        m.box((-3, -3), (y, y), (1, 1), 'blue', shade=3)
        m.box((1, 1), (y, y), (1, 1), 'blue', shade=3)
    m.box((10, 10), (-2, 2), (0, 1), 'navy', shade=3)
    for y in (-2, 0, 2):
        m.box((10, 10), (y, y), (0, 1), 'lblue', shade=5)
    # the arming button on the top cap and the thumb slot running back from it down to the belt (HUD 20718)
    m.cyl('z', (0, 0), 1.6, (-13, -13), 'blue', shade=5)
    m.box((0, 0), (0, 0), (-13, -13), 'lblue', shade=6)
    for x in range(3, 12):
        z = -int(round(math.sqrt(max(0.0, (R - 0.6) ** 2 - x * x))))
        if z > -2:
            break
        m.box((x, x), (-1, 1), (z - 1, z + 1), 'black', shade=1)
        m.box((x, x), (-2, -2), (z, z), 'steel', shade=1)
        m.box((x, x), (2, 2), (z, z), 'steel', shade=1)
    m.box((4, 5), (0, 0), (-12, -11), 'steel', shade=5)                         # the slider's thumb stud


PARTS = {
    'thermal_detonator_ball': (ball, 'Thermal detonator shell: chrome ball 23 across, eight segment seams with lit bevels, a '
                                     'recessed black belt with lips, a raised top cap and a dark foot.'),
    'thermal_detonator_controls': (controls, 'Thermal detonator controls: blue lamp windows in the belt (both flanks and the '
                                             'back), the blue arming button on top, the black thumb slot with its slider stud.'),
}
