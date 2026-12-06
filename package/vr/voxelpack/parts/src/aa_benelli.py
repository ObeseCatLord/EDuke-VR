"""Alien Armageddon Wes's Benelli (HUD 19455-19460 / 19690-19696, pickup 19689): a chromed tactical shotgun
with a silver stake fixed at the muzzle, a ventilated rib along the top, a black pump, a chromed receiver and
a black pistol-grip stock. Original shapes; AA's voxel and tiles were looked at as reference only."""


def front(m):
    # the stake: a long silver spike on the muzzle
    m.cyl('x', (0, 3), 0.6, (0, 13), 'white', r2=1.5)
    m.cyl('x', (0, 3), 2.7, (13, 18), 'black')                            # muzzle collar holding it
    m.cyl('x', (0, 3), 2.9, (15, 15), 'gunmetal')
    # chromed barrel with the ventilated rib on top
    m.cyl('x', (0, 3), 2.1, (18, 57), 'silver')
    m.box((19, 57), (-1, 1), (-1, -1), 'steel')
    m.box((19, 57), (0, 0), (0, 0), 'gunmetal')
    for x in range(20, 57, 2):
        m.paint((x, x), (-1, 1), (-1, -1), 'black', shade=1)              # the rib's slots
    for x in range(21, 56, 3):                                            # highlight streak down the barrel sides
        m.paint((x, x + 1), (-3, 3), (2, 2), 'white', shade=6)
    # magazine tube and the black pump
    m.cyl('x', (0, 8), 1.8, (20, 57), 'gunmetal')
    m.cyl('x', (0, 8), 2.2, (20, 21), 'silver')
    m.box((23, 24), (-1, 1), (4, 8), 'gunmetal')
    m.cyl('x', (0, 7.5), 3.5, (28, 52), 'black')
    m.box((28, 52), (-4, 4), (0, 4), None)
    m.cyl('x', (0, 3), 2.1, (28, 52), 'silver')
    m.box((28, 52), (-1, 1), (-1, -1), 'steel')
    for x in range(29, 52, 2):
        m.paint((x, x), (-1, 1), (-1, -1), 'black', shade=1)
    m.box((28, 52), (-2, 2), (5, 6), 'black')
    for x in range(30, 51, 4):
        m.paint((x, x + 1), (-4, 4), (6, 12), 'gunmetal', shade=3, only='black')


def receiver(m):
    # chromed receiver, 7 wide, rounded top
    m.box((58, 70), (-3, 3), (1, 10), 'silver')
    m.cyl('x', (0, 3), 3.4, (58, 70), 'silver')
    m.box((58, 70), (-1, 1), (-1, -1), 'steel')                           # the rib runs on over the receiver
    for x in range(59, 70, 2):
        m.paint((x, x), (-1, 1), (-1, -1), 'black', shade=1)
    m.paint((60, 66), (-3, -3), (3, 5), 'black', shade=1)                 # ejection port, right
    m.paint((60, 63), (3, 3), (3, 6), 'white', shade=6)                   # the bright panel on the left
    for x in (65, 67, 69):                                                # three slots at the rear, both sides
        m.paint((x, x), (-3, 3), (6, 7), 'black', shade=1)
    m.paint((58, 58), (-3, 3), (1, 10), 'gunmetal', shade=2)
    m.box((59, 66), (-2, 2), (11, 11), 'gunmetal')
    # trigger guard and trigger
    m.box((61, 61), (-1, 1), (11, 15), 'black', shade=2)
    m.box((61, 68), (-1, 1), (16, 16), 'black', shade=2)
    m.box((65, 66), (0, 0), (12, 13), 'silver', shade=3)


def stock(m):
    # black pistol-grip stock: grip, a comb that drops to the butt, a web under it, the butt pad
    for i, z in enumerate(range(11, 23)):
        x0 = 68 + (i + 1) // 3
        m.box((x0, x0 + 6), (-2, 2), (z, z), 'black')
    for x in range(70, 86):
        top = 1 + (x - 70) // 5
        m.box((x, x), (-2, 2), (top + 1, top + 8), 'black')
        m.box((x, x), (-1, 1), (top, top + 9), 'black')
    for x in range(80, 86):                                               # the toe of the stock
        m.box((x, x), (-2, 2), (10, 9 + (x - 76) // 2 + 3), 'black')
    m.box((85, 86), (-2, 2), (4, 17), 'rubber')
    m.box((72, 73), (-1, 1), (0, 0), 'lblue', shade=5)                     # the blue mark behind the receiver
    for x in (76, 80):
        m.paint((x, x), (-2, 2), (4, 12), 'gunmetal', shade=2)


PARTS = {
    'aa_benelli_front': (front, 'Benelli front: silver stake on a muzzle collar, chromed barrel with a ventilated rib, '
                                'magazine tube and the black grooved pump.'),
    'aa_benelli_receiver': (receiver, 'Benelli receiver: chromed, rounded top, rib, ejection port, bright side panel, '
                                      'three slots, trigger guard.'),
    'aa_benelli_stock': (stock, 'Benelli black pistol-grip stock with butt pad and the blue mark.'),
}
