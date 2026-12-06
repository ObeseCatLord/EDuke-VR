"""Alien Armageddon juicer (HUD 17656-17659, pickup 17660): a hand sprayer: a black-and-blue pressure can over
a chrome pump tube on a small dark pistol frame."""

MATERIALS = {
    'juicer_glow': ([92, 65, 68, 71, 74, 77, 79], (110, 160, 240)),      # the lit blue strips of the frame
    'juicer_blue': ([86, 88, 90, 92, 94, 95, 66], (50, 75, 150)),        # the can's deep blue bands
}

CAN = (-2, -9)        # the can's axis (y, z): up and to the right, as the HUD frames show it from behind
TUBE = (3, 1)         # the pump tube's axis: lower and to the left


def can(m):
    # body: black with two blue bands, 14 across
    m.cyl('x', CAN, 7.0, (20, 44), 'black')
    for x0, x1 in ((24, 27), (35, 38)):
        m.cyl('x', CAN, 7.0, (x0, x1), 'juicer_blue')
        m.cyl('x', CAN, 7.0, (x0, x0), 'lblue', shade=3)
        m.paint((x0 + 1, x1 - 1), (CAN[0] + 2, CAN[0] + 3), (CAN[1] - 7, CAN[1] - 6), 'white', shade=6)   # the wet glint
        m.cyl('x', CAN, 7.0, (x1, x1), 'navy', shade=3)
    m.cyl('x', CAN, 7.3, (31, 31), 'gunmetal', shade=3)                   # a seam ring between the bands
    # rear end, toward the player: a rolled chrome rim around a flat steel lid
    m.cyl('x', CAN, 7.3, (45, 46), 'silver')
    m.cyl('x', CAN, 6.0, (47, 47), 'steel', shade=3)
    m.cyl('x', CAN, 4.6, (47, 47), 'steel', shade=2)
    m.cyl('x', CAN, 6.0, (47, 47), 'silver', shade=6, hollow=5.0)
    m.paint((47, 47), (-5, -3), (-13, -12), 'white', shade=6)             # the lid's glint
    # front: shoulder, a white neck, the blue valve ball and the spray head with its orange button
    m.cyl('x', CAN, 4.0, (17, 19), 'silver', r2=7.0)
    m.cyl('x', CAN, 3.0, (13, 16), 'white')
    m.ellipsoid((11, CAN[0], CAN[1]), (3.2, 3.6, 3.6), 'lblue')
    m.cyl('x', CAN, 2.4, (5, 8), 'white')
    m.box((6, 8), (CAN[0] - 1, CAN[0] + 1), (CAN[1] - 5, CAN[1] - 3), 'white')
    m.box((4, 5), (CAN[0] - 1, CAN[0] + 1), (CAN[1] - 5, CAN[1] - 4), 'silver')
    m.box((7, 8), (CAN[0] + 3, CAN[0] + 4), (CAN[1] - 1, CAN[1]), 'orange', shade=5)
    m.cyl('x', CAN, 1.0, (4, 4), 'black', shade=0)


def tube(m):
    # chrome pump tube with a collar, a frosted glass bulb at its mouth and the brown knob toward the player
    m.cyl('x', TUBE, 3.2, (14, 49), 'steel')
    m.paint((23, 48), (TUBE[0] - 1, TUBE[0]), (TUBE[1] - 4, TUBE[1] - 3), 'silver', shade=6)
    m.cyl('x', TUBE, 4.0, (20, 22), 'silver')
    m.cyl('x', TUBE, 4.0, (20, 20), 'white', shade=6)
    m.cyl('x', TUBE, 3.2, (26, 26), 'steel', shade=2)
    m.ellipsoid((10, TUBE[0], TUBE[1]), (5.0, 4.6, 4.6), 'white')
    m.cyl('x', TUBE, 1.6, (2, 5), 'silver')                              # the nozzle
    m.cyl('x', TUBE, 0.8, (2, 2), 'black', shade=0)
    m.cyl('x', TUBE, 4.3, (50, 53), 'wood')
    m.cyl('x', TUBE, 3.2, (54, 54), 'wood', shade=3)
    m.paint((54, 54), (TUBE[0] - 1, TUBE[0] + 2), (TUBE[1] - 3, TUBE[1] - 1), 'olive', shade=3)   # the green sheen on the knob
    m.cyl('x', TUBE, 3.4, (49, 49), 'lblue', shade=6)                    # the lit ring where the knob meets the tube
    m.paint((44, 45), (TUBE[0] + 3, TUBE[0] + 3), (TUBE[1], TUBE[1]), 'gunmetal', shade=1)        # a slot in the tube
    # the pump lever hanging behind the frame
    m.line((51, TUBE[0], 5), (53, TUBE[0], 10), 0.8, 'silver')


def frame(m):
    # saddle that carries the can and the tube
    m.box((27, 41), (-2, 6), (-3, 5), 'black')
    m.box((25, 43), (-4, 1), (-3, -1), 'black')
    # dark pistol frame, six wide, chamfered, with a sloped nose
    m.box((14, 49), (-3, 3), (5, 12), 'black')
    m.box((14, 49), (-2, 2), (4, 13), 'black')
    m.wedge((10, 13), (-2, 2), (5, 12), 'black', ('x', 'z', -5, 0))
    m.box((12, 13), (-1, 1), (6, 8), 'gunmetal', shade=1)
    for s in (-3, 3):
        # a chrome strake and two lit blue strips on each side (the HUD's left flank)
        for i in range(9):
            m.paint((20 + i, 21 + i), (s, s), (11 - i // 2 - 2, 11 - i // 2 - 2), 'silver', shade=5 if i % 3 else 6)
        m.paint((31, 44), (s, s), (7, 7), 'juicer_glow', shade=5)
        m.paint((33, 44), (s, s), (9, 9), 'juicer_glow', shade=3)
        m.paint((31, 44), (s, s), (8, 8), 'navy', shade=1)
        m.paint((16, 18), (s, s), (7, 9), 'gunmetal', shade=4)
        m.paint((47, 47), (s, s), (6, 6), 'silver', shade=6)
    m.paint((16, 47), (-1, 1), (4, 4), 'gunmetal', shade=4)
    # raked rubber grip, five wide, with finger grooves and a steel butt plate
    for i, z in enumerate(range(13, 28)):
        x0 = 41 + (i + 1) // 3
        m.box((x0 + 1, x0 + 8), (-2, 2), (z, z), 'rubber')
        m.box((x0, x0 + 9), (-1, 1), (z, z), 'rubber')
        if i % 3 == 2 and i < 13:
            m.paint((x0, x0), (-1, 1), (z, z), 'gunmetal', shade=1)
            m.paint((x0 + 2, x0 + 7), (-2, -2), (z, z), 'gunmetal', shade=2)
            m.paint((x0 + 2, x0 + 7), (2, 2), (z, z), 'gunmetal', shade=2)
    m.paint((46, 56), (-2, 2), (27, 27), 'steel', shade=3)
    # trigger guard and trigger
    m.box((33, 33), (-1, 1), (13, 17), 'black')
    m.box((33, 42), (-1, 1), (18, 18), 'black')
    m.box((38, 39), (0, 0), (13, 15), 'silver', shade=4)
    m.box((39, 39), (0, 0), (16, 16), 'silver', shade=3)


PARTS = {
    'juicer_can': (can, 'Juicer pressure can: black, 14 across, two blue bands, a rolled chrome rim and flat steel lid toward the '
                        'player, a white neck, blue valve ball and spray head in front.'),
    'juicer_tube': (tube, 'Juicer pump tube: chrome tube with a collar, a frosted bulb and nozzle in front, a brown knob with a '
                          'lit ring toward the player, a hanging lever.'),
    'juicer_frame': (frame, 'Juicer frame: saddle for can and tube, a small dark pistol frame with chrome strakes and lit blue '
                            'strips, a raked rubber grip, trigger guard and trigger.'),
}
