"""Alien Armageddon Smart Launcher (HUD 9966-9978, pickup 9965): an olive shoulder launcher with a tan-capped
launch box, a framed fore housing with a vertical foregrip, a slim steel tube, a grey breech on an olive body,
a scope with a red-brown eyepiece on the left, a thumbhole trigger grip and a small rear grip."""

AX = 6                        # z of the tube axis


def front(m):
    # launch box: olive, tan cap, open round mouth
    m.box((0, 8), (-3, 3), (3, 9), 'olive')
    m.box((0, 1), (-3, 3), (3, 9), 'tan')
    m.box((4, 4), (-3, 3), (3, 9), 'tan', shade=3)
    m.cyl('x', (0, AX), 2.4, (0, 3), None)
    m.cyl('x', (0, AX), 2.4, (4, 4), 'black', shade=0)
    m.decal('both', (5, 4), ['.y.', 'yyy'], {'y': ['yellow', 5]})
    # fore housing with its tan frame, vents, and the vertical foregrip
    m.box((9, 16), (-3, 3), (2, 11), 'olive')
    for x in (9, 16):
        m.box((x, x), (-4, 4), (1, 12), 'tan')
        m.box((x, x), (-3, 3), (2, 11), 'olive')
    m.box((9, 16), (-4, 4), (1, 1), 'tan')
    m.box((10, 15), (-2, 2), (1, 1), 'olive')
    m.decal('both', (11, 4), ['k.k.k', 'k.k.k', 'k.k.k'], {'k': ['black', 1]})
    m.box((11, 15), (-2, 2), (12, 19), 'black')
    m.box((11, 15), (-2, -2), (19, 19), None)
    m.box((11, 15), (2, 2), (19, 19), None)
    for z in (14, 16, 18):
        m.paint((11, 15), (-2, 2), (z, z), 'gunmetal', shade=3)
    # slim steel tube to the body
    m.cyl('x', (0, AX), 2.6, (17, 30), 'silver')
    m.cyl('x', (0, AX), 3.2, (22, 23), 'steel')


def body(m):
    m.cyl('x', (0, AX), 3.6, (29, 69), 'olive')                         # the tube inside the body
    m.box((29, 62), (-3, 3), (AX, 11), 'olive')                         # flat-sided lower body
    m.wedge((24, 29), (-2, 2), (9, 11), 'olive', ('x', 'z', 3, 0))
    m.box((30, 40), (-2, 2), (12, 12), 'olive')
    # grey breech on top (the big metal mass of the HUD frames), stepped
    m.box((33, 57), (-4, 4), (2, 5), 'silver')
    m.box((33, 57), (-4, -4), (2, 2), None)
    m.box((33, 57), (4, 4), (2, 2), None)
    m.box((36, 47), (-2, 2), (1, 1), 'white')
    m.box((48, 57), (-5, 5), (2, 3), 'steel')
    m.wedge((30, 33), (-3, 3), (2, 5), 'silver', ('x', 'z', 3, 0))
    m.box((43, 43), (-4, 4), (2, 5), 'gunmetal', shade=2)               # panel lines
    m.box((52, 52), (-5, 5), (2, 3), 'gunmetal', shade=2)
    m.box((33, 34), (0, 0), (-1, 1), 'gunmetal')                        # sight post and rail
    m.box((35, 46), (0, 0), (0, 0), 'gunmetal')
    # rear: collar, dark band, open exhaust
    m.cyl('x', (0, AX), 4.2, (58, 60), 'tan')
    m.cyl('x', (0, AX), 4.0, (67, 69), 'gunmetal')
    m.cyl('x', (0, AX), 2.5, (66, 69), None)
    m.cyl('x', (0, AX), 2.5, (65, 65), 'black', shade=0)
    m.decal('both', (61, 4), ['.y..kkk', 'yyy.kkk'], {'y': ['yellow', 5], 'k': ['black', 1]})
    # three white pegs under the scope (HUD 9966), left side
    for x in (50, 52, 54):
        m.box((x, x), (4, 4), (8, 8), 'white', shade=6)
    m.box((44, 56), (-3, 3), (9, 9), 'steel', shade=2)                  # the grey step along the side


def scope(m):
    c = (6, 4)
    m.cyl('x', c, 2.6, (45, 58), 'olive')
    m.cyl('x', c, 3.1, (56, 58), 'black')                               # eyepiece ring
    m.cyl('x', c, 1.7, (58, 58), 'darkred', shade=4)                    # the red-brown lens
    m.box((58, 58), (6, 6), (3, 3), 'pale', shade=6)                    # glint
    m.cyl('x', c, 3.0, (45, 46), 'black')
    m.cyl('x', c, 1.8, (45, 45), 'navy', shade=2)
    m.box((48, 54), (3, 4), (5, 7), 'olive')                            # mount


def grips(m):
    # thumbhole trigger grip: slanted front leg, upright grip, foot
    m.line((36, 0, 12), (40, 0, 20), 1.3, 'olive')
    m.box((40, 52), (-2, 2), (20, 22), 'olive')
    m.box((40, 41), (-2, 2), (22, 22), None)
    for i, z in enumerate(range(12, 20)):
        x0 = 46 + i // 4
        m.box((x0, x0 + 5), (-2, 2), (z, z), 'olive')
    m.box((46, 52), (-3, 3), (11, 11), 'olive')
    for z in (14, 16, 18):
        m.paint((46, 53), (-2, 2), (z, z), 'leaf', shade=1)
    m.box((43, 44), (0, 0), (12, 13), 'steel', shade=3)                 # trigger
    m.box((44, 44), (0, 0), (14, 14), 'steel', shade=3)
    # small rear grip
    m.box((63, 67), (-1, 1), (10, 19), 'olive')
    m.box((63, 67), (-2, 2), (18, 20), 'black')


PARTS = {
    'smart_launcher_front': (front, 'Smart Launcher front: tan-capped launch box with an open mouth, framed fore housing with '
                                    'vents, vertical foregrip, slim steel tube.'),
    'smart_launcher_body': (body, 'Smart Launcher body: olive tube and lower body, stepped grey breech with a sight rail, '
                                  'rear collar and open exhaust, warning marks.'),
    'smart_launcher_scope': (scope, 'Smart Launcher scope: olive tube on the left with a black eyepiece ring and red-brown lens.'),
    'smart_launcher_grips': (grips, 'Smart Launcher grips: thumbhole trigger grip with its slanted front leg and foot, trigger, '
                                    'small rear grip.'),
}
