"""Alien Armageddon Mando's WSTE-M8 (HUD 20681-20686, pickup 20680): a short twin-barrel scattergun: two pale
perforated barrels side by side with an orange strip between them, a block of cooling fins, a rounded grey
receiver with an orange vent plate on its left, a bolt knob, a pale blue switch on top and a black sawn-off
pistol-grip stock with a lever loop. Original shapes; AA's voxel and tiles were looked at as reference only."""

BY, BZ = 2.2, 3


def barrels(m):
    for y in (-BY, BY):
        m.cyl('x', (y, BZ), 2.5, (0, 28), 'white')
        m.cyl('x', (y, BZ), 1.5, (0, 1), 'black', shade=0)
        m.cyl('x', (y, BZ), 2.7, (0, 0), 'steel')
    # perforations: a row of blue-grey dimples along the outer top of each barrel and along each side
    for x in range(3, 27, 3):
        m.paint((x, x), (-3, -3), (0, 1), 'lblue', shade=1)
        m.paint((x, x), (3, 3), (0, 1), 'lblue', shade=1)
        m.paint((x + 1, x + 1), (-5, 5), (3, 3), 'lblue', shade=2)
    # orange strip in the valley between the barrels, a dark tube under them
    m.box((2, 28), (0, 0), (0, 1), 'orange')
    for x in range(3, 28, 2):
        m.paint((x, x), (0, 0), (0, 0), 'amber', shade=6)
    m.cyl('x', (0, 6.5), 1.8, (3, 28), 'gunmetal')
    m.box((4, 26), (0, 0), (8, 8), 'lblue', shade=3)                      # the blue line along the underside
    m.box((1, 1), (0, 0), (-1, -1), 'steel')                              # bead


def receiver(m):
    # cooling fins: three plates wider and taller than the barrels
    for x in (29, 31, 33):
        m.box((x, x), (-5, 5), (0, 7), 'steel')
        m.box((x, x), (-4, 4), (-1, 8), 'steel')
    m.box((29, 33), (-4, 4), (1, 7), 'gunmetal')
    m.box((34, 35), (-1, 1), (-1, -1), 'orange', shade=5)                 # orange tab behind the fins
    # rounded receiver, 9 wide, narrowing to the stock
    m.cyl('x', (0, 4), 4.5, (34, 46), 'steel')
    m.box((34, 46), (-4, 4), (4, 8), 'steel')
    m.box((34, 46), (-3, 3), (9, 9), 'gunmetal')
    m.cyl('x', (0, 4), 4.5, (47, 51), 'steel', r2=3.0)
    m.box((47, 50), (-3, 3), (4, 8), 'steel')
    m.paint((37, 44), (0, 0), (-1, 0), 'gunmetal', shade=1)               # groove along the top
    m.box((45, 47), (-1, 1), (-1, -1), 'lblue', shade=5)                  # the pale switch
    m.box((46, 46), (0, 0), (-1, -1), 'white', shade=6)
    # bolt knob on the left
    m.cyl('y', (36, 6), 1.0, (5, 7), 'silver')
    # lever loop and trigger
    m.box((39, 39), (-1, 1), (10, 13), 'gunmetal', shade=2)
    m.box((39, 50), (-1, 1), (14, 14), 'gunmetal', shade=2)
    m.box((50, 51), (-1, 1), (11, 14), 'gunmetal', shade=2)
    m.box((43, 44), (0, 0), (10, 11), 'silver', shade=3)


def stock(m):
    # black sawn-off pistol-grip stock, 5 wide, rounded, swept down
    for x in range(49, 64):
        zc = int(round(4.0 + (x - 49) * 0.5))
        h = 3 if x < 60 else 4
        m.box((x, x), (-2, 2), (zc - 3, zc + h), 'black')
        m.box((x, x), (-1, 1), (zc - 4, zc + h + 1), 'black')
    for x in range(54, 63, 2):                                            # chequering
        m.paint((x, x), (-2, 2), (6, 12), 'gunmetal', shade=2)


PARTS = {
    'aa_wstem8_barrels': (barrels, 'WSTE-M8 barrels: two pale perforated tubes side by side, orange strip between them, '
                                   'dark tube with a blue line beneath.'),
    'aa_wstem8_receiver': (receiver, 'WSTE-M8 receiver: cooling fins, orange tab, rounded grey body, pale switch, bolt knob, '
                                     'lever loop and trigger.'),
    'aa_wstem8_stock': (stock, 'WSTE-M8 black sawn-off pistol-grip stock.'),
}
