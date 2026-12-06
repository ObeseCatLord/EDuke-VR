"""Alien Armageddon Wes' Uzi (HUD 19709-19711, pickup 19673): a stamped-steel submachine gun."""


def body(m):
    # receiver: a stamped box with a slightly narrower top cover, the end cap and the barrel nut
    m.box((10, 43), (-3, 3), (3, 9), 'gunmetal')
    m.box((10, 43), (-2, 2), (2, 2), 'gunmetal')
    m.box((44, 44), (-2, 2), (3, 8), 'gunmetal')
    m.paint((10, 43), (-3, 3), (3, 3), 'gunmetal', shade=6)           # the lit edge of the cover (HUD 19709)
    # cocking slot and knob on the top cover
    m.paint((15, 30), (0, 0), (2, 2), 'black', shade=0)
    m.box((19, 21), (-1, 1), (0, 1), 'black')
    m.paint((19, 21), (-1, 1), (0, 0), 'gunmetal', shade=4)
    # sights: a post between two ears in front, a notch block between two taller ears behind
    for y in (-3, 3):
        m.box((11, 13), (y, y), (0, 2), 'gunmetal')
        m.box((12, 12), (y, y), (-1, -1), 'gunmetal')
        m.box((38, 41), (y, y), (-1, 2), 'gunmetal')
        m.box((39, 40), (y, y), (-2, -2), 'gunmetal')
    m.box((12, 12), (0, 0), (0, 1), 'black')
    m.box((39, 40), (-1, 1), (0, 1), 'black')
    m.box((39, 40), (0, 0), (0, 0), None)
    for side in (-3, 3):
        # embossed ribs along both flanks: three in front of the grip, two behind (HUD 19709)
        for z in (5, 7):
            m.paint((14, 25), (side, side), (z, z), 'gunmetal', shade=6)
            m.paint((14, 25), (side, side), (z + 1, z + 1), 'black', shade=1)
            m.paint((31, 41), (side, side), (z, z), 'gunmetal', shade=5)
            m.paint((31, 41), (side, side), (z + 1, z + 1), 'black', shade=1)
        m.paint((28, 29), (side, side), (4, 8), 'gunmetal', shade=2)   # the pressed panel between them
        m.paint((42, 43), (side, side), (5, 6), 'steel', shade=5)      # stock pivot rivet
    m.paint((20, 26), (-3, -3), (4, 4), 'black', shade=0)              # ejection port (right)
    # barrel and its knurled nut
    m.cyl('x', (0, 6), 1.0, (0, 7), 'black')
    m.paint((0, 0), (0, 0), (6, 6), 'black', shade=0)
    m.cyl('x', (0, 6), 2.3, (8, 9), 'steel')
    m.paint((8, 8), (-3, 3), (3, 9), 'gunmetal', shade=2)
    # folded steel stock: the two arms under the rear of the receiver, the butt plate swung up behind it
    m.box((34, 44), (-2, -2), (10, 11), 'steel')
    m.box((34, 44), (2, 2), (10, 11), 'steel')
    m.line((36, 0, 12), (45, 0, 16), 0.8, 'steel')
    m.box((45, 46), (-2, 2), (5, 17), 'steel')
    m.paint((46, 46), (-2, 2), (5, 17), 'gunmetal', shade=2)


def grip(m):
    # grip frame with the trigger guard, black grip panels, the grip safety, and the magazine out of its foot
    m.box((21, 34), (-2, 2), (10, 11), 'gunmetal')
    m.box((21, 27), (-1, 1), (12, 14), 'gunmetal')
    m.box((22, 27), (-1, 1), (10, 13), None)
    m.box((25, 25), (0, 0), (10, 12), 'steel', shade=5)                # trigger
    m.box((28, 33), (-2, 2), (10, 21), 'gunmetal')
    for side in (-2, 2):
        m.paint((29, 32), (side, side), (12, 20), 'black')
        for z in (13, 15, 17, 19):
            m.paint((29, 32), (side, side), (z, z), 'black', shade=4)
    m.paint((33, 33), (-1, 1), (11, 16), 'steel', shade=4)             # grip safety
    m.box((29, 32), (-1, 1), (22, 26), 'gunmetal')
    m.paint((29, 32), (-1, 1), (26, 26), 'steel', shade=4)
    m.paint((29, 32), (-1, 1), (22, 22), 'black', shade=1)


PARTS = {
    'wes_uzi_body': (body, "Wes' Uzi receiver: stamped box with ribbed flanks, top cover with cocking knob, eared "
                           'sights, barrel and nut, folded steel stock.'),
    'wes_uzi_grip': (grip, "Wes' Uzi grip: frame with trigger guard and trigger, black grip panels, grip safety, "
                           'the magazine out of its foot.'),
}
