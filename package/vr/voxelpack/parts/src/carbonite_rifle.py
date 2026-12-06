"""Alien Armageddon carbonite rifle (HUD 20962-20964, pickup 20960): an angular bullpup-looking freezer carbine:
a tall pale front frame, a plated receiver with a grey top housing and a red ring sight, a striped carbonite
cell, a fore grip, a thumbhole grip and a ribbed stock tube."""

MATERIALS = {
    'carb_ring': ([209, 210, 211, 212, 213, 214, 215], (255, 110, 50)),     # the sight's lit ring
    'carb_glow': ([138, 141, 143, 208, 209, 210, 212], (230, 70, 30)),      # the red glow in the vents and the cell
}


def receiver(m):
    # front frame: a tall pale plate, wider than the gun, leaning back toward its top, with a visor over the muzzle
    for z in range(0, 37):
        x0 = 1 + round((36 - z) * 4 / 36)
        m.box((x0, x0 + 3), (-6, 6), (z, z), 'silver')
        m.box((x0 + 1, x0 + 2), (-7, 7), (z, z), 'silver')
    m.box((5, 13), (-5, 5), (-2, -1), 'silver')
    m.box((4, 6), (-5, 5), (-1, 0), 'silver')
    m.box((2, 6), (-7, 7), (33, 36), 'steel')
    for z in (8, 20, 30):
        m.paint((0, 9), (-7, 7), (z, z), 'gunmetal', shade=3, only='silver')       # seams across the plate
    # emitter in the plate: a dark round nozzle with a frosted lip
    m.cyl('x', (0, 15), 3.2, (-1, 5), 'gunmetal')
    m.cyl('x', (0, 15), 3.2, (-1, -1), 'white', shade=6, hollow=2.0)
    m.cyl('x', (0, 15), 2.0, (-1, 0), 'black', shade=0)
    # receiver: 11 wide with chamfered edges, pale plated flanks above, darker steel below
    m.box((8, 46), (-5, 5), (7, 18), 'steel')
    m.box((8, 46), (-4, 4), (6, 19), 'steel')
    for s in (-5, 5):
        m.paint((8, 46), (s, s), (7, 11), 'silver', shade=5)
        m.paint((8, 46), (s, s), (12, 12), 'gunmetal', shade=2)
    m.paint((8, 46), (-4, 4), (6, 6), 'silver', shade=6)
    # top housing: grey, narrower, with a row of raised vent ribs and a stepped rear
    m.box((9, 40), (-4, 4), (0, 5), 'gunmetal')
    m.box((9, 38), (-3, 3), (-1, -1), 'gunmetal')
    for x in range(20, 37, 3):
        m.box((x, x), (-3, 3), (-2, -2), 'steel', shade=4)
        m.paint((x + 1, x + 1), (-3, 3), (-1, -1), 'black', shade=2)
    m.box((11, 16), (-3, 3), (-2, -2), 'steel', shade=3)
    for s in (-4, 4):
        m.paint((12, 38), (s, s), (2, 2), 'black', shade=2)                        # a panel line along the housing
        m.paint((36, 39), (s, s), (3, 4), 'steel', shade=4)
    # the red ring sight behind the housing: a dark red hood open to the player, a lit ring inside
    m.box((40, 46), (-4, 4), (0, 6), 'darkred')
    m.box((42, 46), (-3, 3), (1, 5), None)
    m.box((41, 41), (-3, 3), (1, 5), 'darkred', shade=1)
    for y, z in ((-1, 1), (0, 1), (1, 1), (-2, 2), (2, 2), (-3, 3), (3, 3), (-2, 4), (2, 4), (-1, 5), (0, 5), (1, 5)):
        m.box((42, 42), (y, y), (z, z), 'carb_ring', shade=5 if z < 4 else 3)
    m.box((40, 46), (-4, 4), (-1, -1), 'gunmetal')
    m.paint((40, 46), (-4, 4), (0, 0), 'red', shade=3)
    # recessed vent panel low on each flank: dark slots with a red glow behind them
    for s in (-5, 5):
        m.box((10, 24), (s, s), (14, 18), None)
        i = s - (1 if s > 0 else -1)
        m.paint((10, 24), (i, i), (14, 18), 'black', shade=1)
        for x in range(11, 24, 3):
            m.paint((x, x), (i, i), (14, 17), 'carb_glow', shade=2 + (x % 2))
            m.box((x + 1, x + 1), (s, s), (14, 18), 'steel', shade=4)
    # engraved slits along the pale flank plates (the markings of the HUD frames)
    rows = ['.d.dd.d..d.ddd.d.d..dd.d.....',
            '.d.dd.d..d.d.d.d.d..d..d.....']
    m.decal('both', (12, 8), rows, {'d': ['gunmetal', 2]})


def cell(m):
    # centre block under the receiver: the cell housing, narrowing downward, with a skid plate
    m.box((28, 44), (-4, 4), (19, 26), 'gunmetal')
    m.box((30, 43), (-4, 4), (27, 33), 'gunmetal')
    m.box((24, 42), (-3, 3), (34, 36), 'gunmetal')
    m.box((23, 30), (-3, 3), (36, 37), 'silver', shade=4)
    # the carbonite cell: a slanted cartridge showing on both flanks, striped orange and pale, lit
    for s in (-5, 5):
        for i, z in enumerate(range(14, 25)):
            x0 = 37 - (i + 1) // 2
            m.box((x0, x0 + 5), (s, s), (z, z), 'steel', shade=5)
            for k in range(1, 5):
                stripe = (k + i) % 3 == 0
                m.box((x0 + k, x0 + k), (s, s), (z, z), 'carb_glow' if stripe else 'silver', shade=5 if stripe else 6)
        m.box((30, 44), (s - (1 if s > 0 else -1),) * 2, (19, 25), 'gunmetal')
    # diagonal strut from the front frame to the block, and the fore grip between them
    for s in (-2.5, 2.5):
        m.line((8, s, 27), (29, s, 34), 1.2, 'steel')
    m.box((15, 21), (-2, 2), (19, 32), 'gunmetal')
    m.box((16, 20), (-3, 3), (20, 31), 'gunmetal')
    for z in (22, 25, 28):
        m.paint((15, 21), (-3, 3), (z, z), 'black', shade=2)
    m.paint((15, 21), (-3, 3), (19, 19), 'steel', shade=4)


def stock(m):
    # ribbed stock tube running back from the sight (the dark ribbed rail of the HUD frames), on a dark beam
    m.box((46, 80), (-4, 4), (13, 19), 'gunmetal')
    m.box((46, 80), (-3, 3), (12, 19), 'gunmetal')
    m.cyl('x', (0, 9.5), 4.0, (46, 78), 'black')
    for x in range(48, 78, 2):
        m.cyl('x', (0, 9.5), 4.0, (x, x), 'warmgrey', shade=3)
    m.cyl('x', (0, 9.5), 4.4, (78, 79), 'steel')
    for s in (-4, 4):
        m.paint((47, 72), (s, s), (13, 13), 'silver', shade=5)                    # the pale line under the tube
    # butt: a tall dark block narrowing downward, with a rubber pad
    for z in range(11, 35):
        x0 = 74 + max(0, (z - 19) // 4)
        x1 = 86 - max(0, (z - 28) // 2)
        m.box((x0, x1), (-3 - (z < 20), 3 + (z < 20)), (z, z), 'gunmetal')
    m.box((86, 87), (-4, 4), (12, 19), 'rubber')
    m.box((86, 87), (-3, 3), (20, 27), 'rubber')
    for z in (15, 19, 23):
        m.paint((86, 87), (-4, 4), (z, z), 'gunmetal', shade=3)
    # the beam's body behind the trigger and the strut from the butt down to the grip's heel (a thumbhole stock)
    m.box((44, 59), (-4, 4), (19, 23), 'gunmetal')
    m.box((44, 59), (-3, 3), (24, 24), 'gunmetal')
    for s in (-1.5, 1.5):
        m.line((63, s, 35), (77, s, 30), 1.2, 'gunmetal')
    # grip: raked, five wide, ribbed; trigger; the guard bar running forward from the grip's heel to the block
    for i, z in enumerate(range(24, 38)):
        x0 = 53 + (i + 1) // 4
        m.box((x0 + 1, x0 + 7), (-2, 2), (z, z), 'rubber')
        m.box((x0, x0 + 8), (-1, 1), (z, z), 'rubber')
        if i % 3 == 1:
            m.paint((x0 + 8, x0 + 8), (-1, 1), (z, z), 'gunmetal', shade=3)
            m.paint((x0 + 2, x0 + 6), (-2, -2), (z, z), 'gunmetal', shade=2)
            m.paint((x0 + 2, x0 + 6), (2, 2), (z, z), 'gunmetal', shade=2)
    m.box((43, 58), (-1, 1), (38, 39), 'gunmetal')
    m.box((45, 54), (-1, 1), (40, 40), 'gunmetal')
    m.box((43, 44), (-1, 1), (34, 38), 'gunmetal')
    m.box((49, 50), (0, 0), (25, 27), 'silver', shade=4)
    m.box((50, 50), (0, 0), (28, 28), 'silver', shade=3)


PARTS = {
    'carbonite_rifle_receiver': (receiver, 'Carbonite rifle receiver: a tall pale front frame with a visor and a round emitter, a plated '
                                           'receiver with engraved slits and glowing vent panels, a grey ribbed top housing, a red hood with a lit ring sight.'),
    'carbonite_rifle_cell': (cell, 'Carbonite rifle centre block: cell housing with a slanted striped cell on both flanks, a skid, a '
                                   'diagonal strut to the front frame, a ribbed fore grip.'),
    'carbonite_rifle_stock': (stock, 'Carbonite rifle stock: ribbed stock tube on a dark beam, a tall butt with a rubber pad, a strut to '
                                     'the grip heel (thumbhole), a raked rubber grip, trigger and guard bar.'),
}
