"""World Tour Incinerator (pickup 5134, HUD 5138-5140): a red boat-shaped fuel hull with a hazard-striped
equipment bay, a big riveted steel burner head with the nozzle and a pilot tube, a pressure gauge on a stalk,
a side handle for the left hand and a spade grip with a thumb button behind the hull."""

MATERIALS = {'firered': ([134, 136, 138, 140, 142, 208, 210], (215, 60, 30))}   # hot red, orange where lit
R = 'firered'


def burner(m):
    # burner head: a round riveted steel shell, wider than the hull (HUD 5138), dark underneath
    m.lathe('x', (0, 0), [(5, 3.6), (6, 5.4), (8, 6.9), (10, 7.6), (16, 7.6), (18, 7.0), (19, 6.4)], 'steel')
    m.paint((5, 19), (-8, 8), (3, 8), 'gunmetal')
    m.paint((5, 19), (-8, 8), (2, 2), 'black', shade=2)                   # the seam between the two halves
    for x in (9, 12, 15):                                                 # dimples: three rows over the top
        for y in (-5, -2, 2, 5):
            m.decal('top', (x, y), ['d'], {'d': ['gunmetal', 1]})
            m.decal('top', (x + 1, y), ['l'], {'l': ['silver', 6]})
    m.cyl('x', (0, 0), 7.6, (17, 17), 'silver', hollow=6.4, shade=5)      # rear band of the shell
    m.paint((17, 17), (-8, 8), (3, 8), 'gunmetal', shade=3)
    # nozzle: a dark tube with a bright muzzle ring and the bore
    m.cyl('x', (0, 0), 2.6, (0, 6), 'gunmetal')
    m.cyl('x', (0, 0), 3.5, (1, 2), 'silver')
    m.cyl('x', (0, 0), 1.6, (0, 2), 'black', shade=0)
    m.cyl('x', (0, 0), 3.2, (4, 4), 'steel', shade=2)                     # cooling fin
    # pilot tube under the nozzle with a scorched brass tip
    m.cyl('x', (0, 4), 1.0, (1, 7), 'steel')
    m.paint((1, 1), (-1, 1), (3, 5), 'gold', shade=4)
    m.paint((1, 1), (0, 0), (4, 4), 'black', shade=0)
    # red valve knobs on dark stems, low on both flanks
    for s in (1, -1):
        m.cyl('y', (13, 4), 1.2, (s * 6, s * 8), 'black', shade=2)
        m.cyl('y', (13, 4), 2.1, (s * 8, s * 9), R)
        m.paint((13, 13), (s * 9, s * 9), (4, 4), R, shade=6)
    # olive collar joining the head to the hull
    m.cyl('x', (0, 0), 6.0, (20, 21), 'olive')
    m.cyl('x', (0, 0), 6.0, (20, 20), 'olive', shade=1)


def hull(m):
    X0, X1 = 22, 56
    # the fuel hull: flat deck with chamfered edges over a round belly; the bow curves up under the burner head
    # and the belly gets shallower toward the tail, like the boat shape of the pickup sprite
    for x in range(X0, X1 + 1):
        h = min(7.2 - 2.4 * (x - X0) / (X1 - X0), 4.6 + 1.0 * (x - X0))
        m.cyl('x', (0, 0), 6.45, (x, x), R, squash=h / 6.45)
    m.box((X0, X1), (-6, 6), (-7, 0), R)
    for s in (-6, 6):
        m.box((X0, X1), (s, s), (-7, -7), None)
    m.box((X0, X0), (-6, 6), (-7, -7), None)                              # sloped front lip of the deck
    # the stern slopes a little: the deck ends at x 50, the keel at x 53
    for z in range(-7, 8):
        m.box((51 + min(3, (z + 7) // 3), X1), (-7, 7), (z, z), None)
    # equipment bay sunk into the deck, black inside
    m.box((30, 46), (-3, 3), (-7, -5), None)
    m.box((30, 46), (-3, 3), (-4, -4), 'black', shade=1)
    m.paint((29, 47), (-4, 4), (-6, -5), 'black', shade=2)
    # hazard stripes on the rim of the bay
    m.stripes((28, 48), (-5, 5), (-7, -7), ['yellow', 'black'], width=2)
    m.paint((28, 48), (-5, 5), (-7, -7), 'yellow', shade=5, only='yellow')
    m.paint((28, 48), (-5, 5), (-7, -7), 'black', shade=1, only='black')
    # lit edges: orange along the deck's chamfer and a bright line down each flank, as the art paints them
    for s in (-6, 6):
        m.paint((X0, 51), (s, s), (-6, -6), R, shade=6)
        m.paint((X0 + 1, 53), (s, s), (-3, -3), R, shade=1)               # panel line
    for s in (-5, 5):
        m.paint((X0 + 1, 27), (s, s), (-7, -7), R, shade=6)
        m.paint((49, 50), (s, s), (-7, -7), R, shade=6)
    m.paint((X0 + 1, X0 + 1), (-4, 4), (-7, -7), R, shade=6)
    m.decal('back', (-6, -6), ['r' * 13] * 9, {'r': [R, 2]})              # the stern in shade
    # valve block standing in the bay, taller than the deck (pickup 5134), two chrome caps, feed pipes
    m.box((34, 43), (-2, 2), (-8, -5), 'gunmetal')
    m.box((35, 42), (-1, 1), (-9, -9), 'gunmetal')
    m.cyl('z', (37, 0), 1.2, (-10, -10), 'silver', shade=6)
    m.cyl('z', (41, 0), 1.2, (-10, -10), 'silver', shade=5)
    m.paint((34, 43), (-2, 2), (-7, -7), 'black', shade=3)
    m.line((31, 0, -5), (34, 0, -6), 0.8, 'steel')
    m.line((43, -2, -6), (46, -2, -5), 0.8, 'steel')
    # round filler port on each flank, grey with a dark centre
    for s in (1, -1):
        m.cyl('y', (33, 1), 2.3, (s * 6, s * 7), 'steel')
        m.paint((33, 33), (s * 7, s * 7), (1, 1), 'black', shade=1)
        m.paint((32, 32), (s * 7, s * 7), (0, 0), 'silver', shade=6)
    # stencilled warning text low on both flanks
    m.decal('both', (38, 2), ['kk.k.kk.kk.k.k', 'k..kk.k.k.kk.k'], {'k': ['black', 1]})
    # dark keel strip along the belly
    m.decal('under', (25, 0), ['k' * 30], {'k': ['black', 2]})


def gauge(m):
    import math
    C, X = (0, -13), 26
    m.cyl('z', (24, 0), 1.8, (-8, -8), 'steel', shade=3)                  # short neck on the deck
    m.cyl('x', C, 5.3, (23, X), 'gunmetal')                               # the dial's housing
    m.cyl('x', C, 4.4, (22, 22), 'gunmetal', shade=2)                     # domed back
    m.cyl('x', C, 5.3, (X, X), 'silver', hollow=4.2, shade=5)             # chrome bezel toward the player
    m.cyl('x', C, 4.2, (X, X), 'black', shade=1)                          # dark face
    for deg in range(20, 161, 6):                                         # scale: green on the left over yellow to red
        y, z = round(3.5 * math.cos(math.radians(deg))), round(C[1] - 3.5 * math.sin(math.radians(deg)))
        mat, sh = (('red', 5) if deg < 60 else ('orange', 4) if deg < 80 else ('yellow', 6) if deg < 115 else ('green', 5))
        m.paint((X, X), (y, y), (z, z), mat, shade=sh)
    for y, z in ((0, -12), (-1, -13), (-1, -14), (-2, -15)):              # needle, up and to the right
        m.paint((X, X), (y, y), (z, z), 'white', shade=6)
    m.paint((X, X), (0, 0), (-11, -11), 'silver', shade=3)                # hub
    m.paint((23, 25), (-2, 1), (-18, -18), 'silver', shade=6)             # glint on top of the housing


def side_handle(m):
    c = (26, 1)                                                           # (x, z): sticks out to the weapon's left
    m.cyl('y', c, 2.7, (6, 7), 'steel')                                   # socket on the hull
    m.cyl('y', c, 2.0, (8, 15), 'rubber')
    for y in (9, 11, 13):
        m.cyl('y', c, 2.0, (y, y), 'black', shade=5)                      # grip ribs
    m.cyl('y', c, 2.4, (16, 16), 'orange')
    m.cyl('y', c, 2.4, (17, 17), 'yellow', shade=5)
    m.paint((26, 26), (17, 17), (1, 1), 'orange', shade=3)


def spade_grip(m):
    # upper arm: the red fin of the pickup rises behind the bay and runs back over the hand
    m.box((46, 52), (-2, 2), (-9, -8), R)
    m.box((47, 67), (-2, 2), (-11, -10), R)
    m.box((46, 46), (-2, 2), (-9, -9), None)
    m.box((47, 47), (-2, 2), (-11, -11), None)
    m.box((48, 52), (-1, 1), (-12, -12), R, shade=6)
    m.paint((47, 67), (-2, 2), (-11, -11), R, shade=5, only=R)
    for s in (-2, 2):
        m.paint((47, 67), (s, s), (-11, -11), R, shade=6, only=R)
    m.box((67, 67), (-2, 2), (-11, -11), None)
    # lower arm: the pointed tail of the pickup, from under the stern
    m.box((48, 67), (-2, 2), (5, 6), R)
    m.box((50, 66), (-1, 1), (7, 7), R)
    m.box((68, 68), (-1, 1), (5, 6), R)
    m.box((69, 69), (0, 0), (6, 6), R, shade=2)
    m.paint((55, 67), (-2, 2), (5, 5), R, shade=5, only=R)
    # the handle between them: a round raked rubber post with finger ribs
    m.line((62, 0, -9), (65, 0, 4), 2.4, 'rubber')
    for z in (-7, -5, -3, -1, 1, 3):
        m.paint((58, 69), (-3, 3), (z, z), 'black', shade=5, only='rubber')
    # trigger hanging from the upper arm inside the loop
    m.box((57, 59), (0, 0), (-9, -9), 'black', shade=3)
    m.box((58, 58), (0, 0), (-8, -6), 'black', shade=4)
    m.box((57, 57), (0, 0), (-6, -5), 'black', shade=4)
    # thumb button on top of the upper arm (the black knob of HUD 5138 / 5139)
    m.cyl('z', (63, 0), 1.6, (-12, -12), 'gunmetal', shade=3)
    m.cyl('z', (63, 0), 1.2, (-13, -13), 'black', shade=4)


PARTS = {
    'incinerator_burner': (burner, 'Incinerator burner head: round riveted steel shell with a dark underside, nozzle with a muzzle '
                                   'ring, pilot tube, red valve knobs and the olive collar.'),
    'incinerator_hull': (hull, 'Incinerator fuel hull: red deck over a round belly, sunken equipment bay with a hazard-striped rim '
                               'and a valve block, filler ports, stencil marks, keel strip.'),
    'incinerator_gauge': (gauge, 'Incinerator pressure gauge: a round dial on a stalk facing the player, chrome bezel, dark face, '
                                 'green-yellow-red arc and a needle.'),
    'incinerator_side_handle': (side_handle, 'Incinerator side handle for the off hand: steel socket, ribbed rubber bar, orange and yellow end cap.'),
    'incinerator_spade_grip': (spade_grip, 'Incinerator rear spade grip: red upper arm (fin) and pointed tail, raked ribbed rubber post, '
                                           'trigger and thumb button.'),
}
