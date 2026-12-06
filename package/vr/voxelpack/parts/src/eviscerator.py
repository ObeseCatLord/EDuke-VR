"""Alien Armageddon Eviscerator (HUD 22263-22266, pickup 22262): an alien gun, black round body under bright
green carapace plates with copper bands, a long flat two-tined prong for a barrel and a loop handle behind."""

MATERIALS = {
    'ev_green': ([105, 110, 115, 119, 122, 124, 126], (150, 215, 80)),       # the carapace
    'ev_olive': ([96, 97, 98, 99, 100, 102, 104], (58, 62, 34)),             # dark olive of the handle and rings
    'ev_copper': ([44, 46, 48, 50, 52, 54, 57], (176, 112, 70)),             # the copper bands
    'ev_vent': ([146, 148, 150, 152, 154, 156, 158], (220, 180, 40)),        # the vents under the plates
}
BZ = 6                                         # body axis height


def prong(m):
    # lower tine: a dark rail; upper tine: a green blade, wider, with a raised spine; a black slot between
    m.box((3, 27), (-2, 2), (7, 8), 'ev_olive')
    m.box((5, 27), (-1, 1), (6, 6), 'black', shade=1)
    m.box((1, 27), (-3, 3), (4, 5), 'ev_green')
    m.box((3, 26), (-1, 1), (3, 3), 'ev_green')
    for x, hw in ((0, 1), (1, 2)):                                    # the pointed tip
        m.box((x, x), (-hw, hw), (4, 5), 'ev_green')
        m.box((x, 2), (hw + 1, 3), (4, 5), None)
        m.box((x, 2), (-3, -hw - 1), (4, 5), None)
    m.box((3, 4), (-2, 2), (7, 8), None)
    m.box((3, 4), (-1, 1), (7, 7), 'ev_olive')
    m.paint((0, 27), (-3, 3), (5, 5), 'ev_green', shade=2)            # the blade's shaded underside edge
    m.paint((3, 26), (0, 0), (3, 3), 'ev_green', shade=6)
    for x in range(8, 26, 4):                                         # notches along the blade's edges
        m.paint((x, x), (-3, -3), (4, 5), 'ev_olive', shade=3)
        m.paint((x, x), (3, 3), (4, 5), 'ev_olive', shade=3)
    m.paint((6, 20), (-2, -2), (8, 8), 'ev_olive', shade=5)
    m.paint((6, 20), (2, 2), (8, 8), 'ev_olive', shade=5)
    # the emitter between the tines, at the mouth of the slot
    m.box((3, 4), (-1, 1), (6, 6), 'ev_vent', shade=5)
    # a strut from the lower tine back to the body's underside
    m.line((20, 0, 9), (28, 0, 11), 1.1, 'black')


def body(m):
    # round black body with olive rings, a second smaller drum on top at the back (the pickup's black cylinder)
    m.cyl('x', (0, BZ), 4.6, (25, 46), 'black')
    m.cyl('x', (0, BZ), 3.4, (23, 24), 'black')
    for x in (38, 42):
        m.cyl('x', (0, BZ), 4.9, (x, x), 'ev_olive', shade=4, hollow=3.8)
    m.cyl('x', (0, 1.5), 2.7, (35, 47), 'black')
    m.cyl('x', (0, 1.5), 3.0, (37, 37), 'ev_olive', shade=5, hollow=2.0)
    m.cyl('x', (0, 1.5), 3.0, (44, 44), 'ev_olive', shade=4, hollow=2.0)
    m.cyl('x', (0, 1.5), 1.6, (47, 47), 'ev_olive', shade=2)          # its rear cap
    m.box((47, 47), (0, 0), (1, 2), 'ev_vent', shade=5)
    # angular grey housing on each flank with a copper bevel along its upper front edge (HUD 22263)
    for s in (-1, 1):
        m.box((27, 35), (5 * s, 5 * s), (5, 9), 'gunmetal')
        m.box((28, 34), (6 * s, 6 * s), (6, 8), 'gunmetal', shade=3)
        m.box((27, 35), (5 * s, 5 * s), (4, 4), 'ev_copper', shade=5)
        m.box((27, 27), (5 * s, 5 * s), (5, 8), 'ev_copper', shade=4)
        m.box((30, 33), (6 * s, 6 * s), (8, 8), 'ev_olive', shade=4)
    # lower receiver and the lump slung under it
    m.box((26, 47), (-3, 3), (9, 11), 'black')
    m.box((26, 47), (-3, -3), (11, 11), None)
    m.box((26, 47), (3, 3), (11, 11), None)
    m.box((30, 37), (-2, 2), (12, 14), 'black')
    m.box((30, 30), (-2, 2), (14, 14), None)
    m.box((37, 37), (-2, 2), (14, 14), None)
    m.paint((31, 36), (-2, 2), (12, 12), 'ev_olive', shade=3)
    m.paint((27, 46), (-3, -3), (9, 9), 'ev_olive', shade=2)
    m.paint((27, 46), (3, 3), (9, 9), 'ev_olive', shade=2)


def plates(m):
    # front carapace: a wide green plate rising from the prong back over the body, overhanging its flanks, a
    # copper band across it, a black tail
    for x in range(21, 41):
        z = 2 - (x - 21) // 4                                         # 2 .. -2
        hw = 3 if x < 23 else 4 if x < 26 else 5
        m.box((x, x), (-hw, hw), (z, z + 1), 'ev_green')
        m.box((x, x), (-hw + 1, hw - 1), (z - 1, z - 1), 'ev_green')
        m.box((x, x), (-hw + 3, hw - 3), (z - 2, z - 2), 'ev_green', shade=6)        # the spine
        if 28 <= x <= 31:
            m.paint((x, x), (-hw, hw), (z - 2, z + 1), 'ev_copper')
        if x >= 37:
            m.paint((x, x), (-hw, hw), (z - 2, z + 1), 'black', shade=3)
        elif x % 2 == 0 and not 28 <= x <= 31:                        # the serrated edge of HUD 22263
            m.paint((x, x), (-hw, -hw), (z, z + 1), 'ev_olive', shade=4)
            m.paint((x, x), (hw, hw), (z, z + 1), 'ev_olive', shade=4)
        # the vent under the plate's edge (it glows yellow when the gun fires)
        if 26 <= x <= 35:
            for s in (-1, 1):
                m.box((x, x), (s * (hw - 1), s * (hw - 1)), (z + 2, z + 2), 'ev_vent', shade=3 if x % 3 else 5)
    # rear hood: a green half shell over the back of the body, its crown reaching forward, a dark groove
    # across it and copper skirts under its edges (HUD, nearest the eye)
    for x in range(41, 50):
        m.cyl('x', (0, BZ), 5.7, (x, x), 'ev_green', hollow=4.5)
    m.box((41, 49), (-6, 6), (BZ, BZ + 6), None)
    for x, cut in ((41, 3), (42, 2), (43, 1)):                        # the sides start further back than the crown
        m.box((x, x), (-6, 6), (BZ - cut, BZ), None)
    m.paint((45, 45), (-6, 6), (0, BZ - 1), 'ev_olive', shade=3)
    m.paint((49, 49), (-6, 6), (0, BZ - 1), 'ev_green', shade=1)
    for s in (-1, 1):
        m.box((44, 49), (5 * s, 5 * s), (BZ, BZ + 1), 'ev_copper', shade=4)
        m.paint((44, 49), (5 * s, 5 * s), (BZ + 1, BZ + 1), 'ev_copper', shade=2)


def handle(m):
    # the loop behind the body: top bar, rear bar raked back toward its foot (the grip, 5 wide), bottom bar
    # back to the receiver; the hole is 10 deep and 11 high, the trigger hangs in it
    m.box((46, 60), (-2, 2), (4, 6), 'ev_olive')
    m.box((46, 61), (-2, 2), (18, 20), 'ev_olive')
    m.box((46, 47), (-2, 2), (6, 18), 'black')
    m.box((46, 46), (-2, 2), (20, 20), None)
    for i, z in enumerate(range(5, 21)):
        x0 = 58 + int(i * 0.2)
        m.box((x0, x0 + 3), (-2, 2), (z, z), 'ev_olive')
        m.box((x0, x0 + 4), (-1, 1), (z, z), 'ev_olive')
        if i % 3 == 2 and 7 <= z <= 17:
            m.paint((x0, x0 + 3), (-2, -2), (z, z), 'ev_olive', shade=1)
            m.paint((x0, x0 + 3), (2, 2), (z, z), 'ev_olive', shade=1)
    m.box((60, 63), (-1, 1), (3, 4), 'ev_olive')                      # the hooked heel on top
    m.paint((47, 62), (0, 0), (3, 4), 'ev_olive', shade=6, only='ev_olive')
    m.paint((47, 60), (-2, 2), (20, 20), 'ev_olive', shade=1)
    for s in (-2, 2):
        m.paint((49, 56), (s, s), (5, 5), 'ev_green', shade=1)        # a green flash along the top bar
        m.paint((49, 56), (s, s), (19, 19), 'ev_olive', shade=5)
    # trigger in the loop
    m.box((52, 52), (0, 0), (7, 10), 'black', shade=4)
    m.box((51, 51), (0, 0), (10, 10), 'black', shade=4)


PARTS = {
    'eviscerator_prong': (prong, 'Eviscerator barrel: a flat two-tined prong, green blade with a spine and notched edges over '
                                 'a dark rail, black slot between them, the emitter at its mouth, a strut to the body.'),
    'eviscerator_body': (body, 'Eviscerator body: round black body with olive rings, a smaller drum on top at the back, angular '
                               'grey flank housings with copper bevels, lower receiver and the slung lump.'),
    'eviscerator_plates': (plates, 'Eviscerator carapace: the green front plate rising over the body with a copper band, '
                                   'serrated edges and vents under them; the green rear hood with copper skirts.'),
    'eviscerator_handle': (handle, 'Eviscerator loop handle: olive loop behind the body, rear bar raked back to its foot as the 5-wide grip, '
                                   'hooked heel, trigger inside the loop.'),
}
