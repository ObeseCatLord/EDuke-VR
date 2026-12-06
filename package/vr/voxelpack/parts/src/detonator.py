"""Remote detonator of the pipe bomb (HUD 2570-2572): a dark hand-held transmitter standing in the fist, a red
push button on top under the thumb, a telescopic antenna and a small LED."""

MATERIALS = {'casing': ([1, 2, 3, 5, 7, 9, 12], (52, 52, 58))}             # near-black moulded casing
B = 'casing'


def body(m):
    # handle: 11 deep, 7 wide, corners cut so it sits round in the fist
    m.box((1, 11), (-3, 3), (8, 25), B)
    for x in (1, 11):
        for y in (-3, 3):
            m.box((x, x), (y, y), (8, 25), None)
    # head: a little larger all round, corners cut
    m.box((0, 12), (-4, 4), (0, 7), B)
    for x in (0, 12):
        for y in (-4, 4):
            m.box((x, x), (y, y), (0, 7), None)
    m.paint((0, 12), (-4, 4), (0, 0), 'black', shade=4)                   # top plate
    m.paint((0, 12), (-4, 4), (1, 1), B, shade=6)                # its lit edge
    m.paint((0, 12), (-4, 4), (7, 7), 'steel', shade=3)                   # steel band under the head
    # butt cap with a lanyard eye
    m.box((2, 10), (-2, 2), (26, 26), 'steel', shade=2)
    m.box((5, 7), (0, 0), (27, 28), 'steel', shade=4)
    m.box((6, 6), (0, 0), (27, 27), None)
    # finger grooves across the front of the handle
    for z in (12, 16, 20):
        m.box((1, 1), (-2, 2), (z, z), None)
        m.paint((2, 2), (-2, 2), (z, z), 'black', shade=1)
        m.paint((1, 1), (-2, 2), (z + 1, z + 1), B, shade=6)
    # ribbed rubber pads on both sides
    for s in (-3, 3):
        for z in range(10, 24):
            m.paint((3, 9), (s, s), (z, z), 'rubber', shade=6 if z % 2 else 0)
    # back of the head (toward the player): a hazard label and two screws
    m.decal('back', (-3, 2), ['s.....s', '.......', 'ykykyky', 'kykykyk'],
            {'s': ['silver', 5], 'y': ['yellow', 5], 'k': ['black', 1]})
    # back of the handle: battery door
    m.decal('back', (-2, 10), ['ddddd', 'd...d', 'd...d', 'd...d', 'd...d', 'd...d', 'd...d', 'd...d', 'ddddd', '.....', '..l..'],
            {'d': ['black', 2], 'l': ['silver', 4]})
    # front of the head: a grille of three slots
    m.decal('front', (-2, 2), ['kkkkk', '.....', 'kkkkk', '.....', 'kkkkk'], {'k': ['black', 1]})


def button(m):
    c = (8, 0)                                                            # (x, y): toward the rear, under the thumb
    m.cyl('z', c, 3.7, (-1, -1), 'steel', shade=2)                        # collar
    m.cyl('z', c, 3.0, (-3, -2), 'red')
    m.cyl('z', c, 3.0, (-2, -2), 'red', shade=2)
    m.cyl('z', c, 2.0, (-4, -4), 'red', shade=5)
    m.paint((7, 7), (1, 1), (-4, -4), 'red', shade=6)                     # glint
    # LED in a dark bezel at the front right of the top plate
    m.box((1, 3), (-3, -1), (-1, -1), 'black', shade=2)
    m.box((2, 2), (-2, -2), (-2, -1), 'darkred', shade=4)


def antenna(m):
    c = (2, 2)                                                            # front left corner of the top plate
    m.cyl('z', c, 1.5, (-2, -1), 'steel', shade=3)                        # base nut
    m.cyl('z', c, 1.0, (-8, -3), 'steel')                                 # lower tube
    m.cyl('z', c, 0.5, (-15, -9), 'silver', shade=5)                      # upper rod
    m.cyl('z', c, 1.0, (-16, -16), 'black', shade=3)                      # tip cap
    m.cyl('z', c, 0.5, (-17, -17), 'red', shade=5)


PARTS = {
    'detonator_body': (body, 'Detonator body: dark transmitter, a larger head over a 7-wide handle with finger grooves, rubber side '
                             'pads, steel band and butt cap with a lanyard eye, hazard label, battery door, grille.'),
    'detonator_button': (button, 'Detonator top: red domed push button on a steel collar and the LED in its bezel.'),
    'detonator_antenna': (antenna, 'Detonator antenna: base nut, lower tube, thin upper rod, capped red tip.'),
}
