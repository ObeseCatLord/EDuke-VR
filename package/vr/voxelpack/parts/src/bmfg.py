"""Alien Armageddon BMFG (HUD 13011-13022, pickup 13010): a heavy steel energy gun: a flanged emitter and a
glowing blue cylinder with claws in front, a stepped steel body with side cylinders, a scope and two orange
displays on top, a blue capsule tank slung underneath, a side handle on the left and a D-handle at the rear."""

MATERIALS = {
    'plasma': ([90, 92, 93, 94, 95, 66, 69], (70, 120, 255)),
    'readout': ([199, 200, 201, 202, 203, 204, 220], (255, 150, 40)),
}
AX = 17                       # z of the emitter axis


def front(m):
    m.lathe('x', (0, AX), [(0, 1.6), (1, 2.6), (2, 3.7), (4, 3.7), (5, 2.0)], 'gunmetal')    # flanged emitter
    m.cyl('x', (0, AX), 1.0, (0, 0), 'black', shade=0)
    m.cyl('x', (0, AX), 3.7, (3, 3), 'steel', shade=5, hollow=2.9)
    m.cyl('x', (0, AX), 1.7, (5, 13), 'plasma')                         # lit rod
    m.cyl('x', (0, AX), 4.2, (13, 31), 'plasma')                        # the glowing cylinder
    for x in (13, 14, 22, 30, 31):
        m.cyl('x', (0, AX), 4.7, (x, x), 'steel')
    for x in (17, 26):
        m.cyl('x', (0, AX), 4.2, (x, x), 'black', shade=1, hollow=3.4)  # dark cable rings (HUD)
    for y, z in ((0, AX - 5), (-5, AX + 1), (5, AX + 1)):               # three claws round its front
        m.box((11, 16), (y - 1, y + 1), (z - 1, z + 1), 'silver')
        m.box((9, 11), (y, y), (z, z), 'silver')
    # shroud over the cylinder, sloping up to the body
    m.wedge((17, 34), (-4, 4), (9, 12), 'steel', ('x', 'z', 3, 0))
    m.box((22, 34), (-3, 3), (11, 12), 'blue')
    m.box((22, 34), (-4, 4), (12, 12), 'steel')
    # dark rail and fin under it
    m.box((8, 32), (-2, 2), (22, 24), 'black')
    m.wedge((16, 22), (-1, 1), (25, 28), 'black', ('x', 'z', -4, 0))
    m.wedge((22, 28), (-1, 1), (25, 28), 'black', ('x', 'z', 0, -4))


def body(m):
    m.box((31, 64), (-4, 4), (10, 22), 'steel')
    m.box((31, 64), (-4, -4), (10, 10), None)
    m.box((31, 64), (4, 4), (10, 10), None)
    m.box((31, 64), (-4, 4), (19, 22), 'gunmetal')
    m.box((31, 64), (-4, 4), (18, 18), 'black', shade=1)
    for s in (-1, 1):                                                   # bright side cylinders
        m.cyl('x', (s * 4.5, 14.5), 2.2, (37, 55), 'silver')
        m.cyl('x', (s * 4.5, 14.5), 2.6, (37, 38), 'steel')
        m.cyl('x', (s * 4.5, 14.5), 2.6, (46, 46), 'steel')
        m.cyl('x', (s * 4.5, 14.5), 2.6, (54, 55), 'steel')
        m.box((39, 53), (s * 6, s * 6), (14, 14), 'white', shade=6)
    # stepped upper deck
    m.box((35, 60), (-3, 3), (6, 9), 'steel')
    m.box((35, 60), (-3, -3), (6, 6), None)
    m.box((35, 60), (3, 3), (6, 6), None)
    m.box((47, 57), (-2, 2), (4, 5), 'silver')
    m.box((48, 56), (-1, 1), (4, 4), 'white', shade=6)
    for x in (50, 54):
        m.box((x, x), (-3, 3), (7, 7), 'gunmetal', shade=1)
    m.box((40, 41), (-3, 3), (6, 9), 'gunmetal', shade=2)
    m.line((35, 0, 7), (38, 0, 0), 0.9, 'gunmetal')                     # raked front post with a white tip
    m.box((38, 39), (0, 0), (-1, 0), 'white', shade=6)
    m.box((59, 64), (-3, 3), (8, 9), 'blue')                            # blue pad at the rear (HUD)
    m.box((62, 66), (-3, 3), (10, 22), 'gunmetal')                      # rear block


def top(m):
    # scope on the top right: grey tube, dark eyepiece with a white glint line
    c = (-1, 2)
    m.cyl('x', c, 2.4, (42, 55), 'steel')
    m.cyl('x', c, 2.9, (42, 44), 'gunmetal')
    m.cyl('x', c, 2.0, (56, 58), 'gunmetal')
    m.cyl('x', c, 1.2, (58, 58), 'black', shade=0)
    m.box((59, 61), (-1, -1), (2, 2), 'white', shade=6)
    m.box((46, 52), (-2, 0), (4, 5), 'gunmetal')
    # target display left of it: black screen facing the player, orange rings
    m.box((43, 44), (2, 6), (0, 4), 'black')
    m.decal('back', (2, 0), ['kkkkk', 'koook', 'kokok', 'koook', 'kkkkk'], {'k': ['black', 1], 'o': 'readout'})
    m.box((42, 43), (3, 4), (5, 5), 'gunmetal')
    # charge meter on the left shoulder of the body: black panel, orange bars
    m.box((49, 57), (3, 4), (8, 9), 'black')
    m.decal('top', (50, 3), ['o.o.o.o', 'ooo.o..'], {'o': 'readout'})


def tank(m):
    c = (0, 27.5)
    m.lathe('x', c, [(38, 2.4), (40, 4.6), (55, 4.6), (57, 3.4), (60, 1.4)], 'plasma')
    m.lathe('x', c, [(38, 2.4), (40, 4.6), (42, 4.6)], 'silver')
    m.lathe('x', c, [(53, 4.6), (55, 4.6), (57, 3.4), (60, 1.4)], 'gunmetal')
    m.cyl('x', c, 4.6, (52, 52), 'silver')
    m.cyl('x', c, 4.6, (43, 43), 'steel')
    m.box((43, 51), (-1, 1), (23, 23), 'black')                         # pylon


def handles(m):
    # side handle on the left (the HUD hand): a bar in a black frame
    m.cyl('x', (9, 20), 1.6, (20, 36), 'black')
    m.box((20, 21), (3, 10), (19, 21), 'black')
    m.box((35, 36), (3, 10), (19, 21), 'black')
    for x in range(24, 33, 2):
        m.cyl('x', (9, 20), 1.6, (x, x), 'gunmetal', shade=4)
    # D-handle at the rear: upright grip, arch to the deck, lower link, trigger inside the loop
    m.box((71, 75), (-2, 2), (8, 22), 'black')
    m.box((71, 75), (-2, -2), (8, 8), None)
    m.box((71, 75), (2, 2), (8, 8), None)
    for z in (11, 13, 15, 17, 19):
        m.paint((75, 75), (-2, 2), (z, z), 'gunmetal', shade=4)
    m.box((66, 75), (-2, 2), (21, 22), 'black')
    for p0, p1 in (((73, 0, 8), (69, 0, 3)), ((69, 0, 3), (60, 0, 3))):
        m.line(p0, p1, 1.5, 'black')
    m.box((60, 62), (-1, 1), (3, 6), 'black')
    m.box((67, 68), (0, 0), (11, 12), 'steel', shade=3)
    m.box((68, 68), (0, 0), (13, 13), 'steel', shade=3)


PARTS = {
    'bmfg_front': (front, 'BMFG front: flanged emitter, lit rod and glowing blue cylinder with steel rings and three claws, '
                          'shroud, dark rail and fin.'),
    'bmfg_body': (body, 'BMFG body: steel body with bright side cylinders, stepped upper deck, raked post, blue pad, rear block.'),
    'bmfg_top': (top, 'BMFG top: scope with a dark eyepiece, target display with orange rings, charge meter with orange bars.'),
    'bmfg_tank': (tank, 'BMFG tank: blue capsule with a bright front cap and a dark rear cone, slung on a pylon.'),
    'bmfg_handles': (handles, 'BMFG handles: side handle in a black frame on the left, D-handle at the rear with a trigger.'),
}
