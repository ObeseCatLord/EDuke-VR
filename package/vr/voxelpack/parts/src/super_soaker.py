"""Life's a Beach Super Soak'em (vacation.grp HUD 2613-2619, pickup 28): a grey pump water gun with a blue
tank riding on its top right, wire hoops, a coiled hose and a black-and-yellow label."""

TANK = (-3, -4)          # tank axis (y, z): up and to the weapon's right, as the HUD frames show it


def gun(m):
    # barrel: a round grey tube with a flared muzzle ring and a dark bore
    m.cyl('x', (0, 4), 2.3, (0, 44), 'steel')
    m.cyl('x', (0, 4), 3.1, (0, 2), 'silver')
    m.cyl('x', (0, 4), 1.2, (0, 1), 'black', shade=0)
    m.cyl('x', (0, 4), 2.9, (20, 20), 'silver', shade=5)                  # barrel band
    # pump tube under it and the ribbed pump handle
    m.cyl('x', (0, 9), 1.6, (10, 44), 'gunmetal')
    m.cyl('x', (0, 9), 3.2, (21, 36), 'steel')
    for x in range(22, 36, 3):
        m.cyl('x', (0, 9), 3.2, (x, x), 'gunmetal', shade=2, hollow=2.2)
    m.box((8, 10), (-1, 1), (5, 10), 'steel')                             # yoke joining the two tubes
    # receiver: a 7-wide block with bevelled top edges
    m.box((42, 64), (-3, 3), (1, 11), 'silver')
    m.box((42, 64), (-3, -3), (1, 1), None)
    m.box((42, 64), (3, 3), (1, 1), None)
    m.box((42, 42), (-3, 3), (1, 2), None)
    m.wedge((40, 42), (-3, 3), (3, 11), 'silver', ('x', 'z', 2, 0))
    # stock: a boxy ribbed beam, lower at the butt
    m.box((64, 92), (-3, 3), (2, 10), 'steel')
    m.box((64, 92), (-3, -3), (2, 2), None)
    m.box((64, 92), (3, 3), (2, 2), None)
    m.wedge((80, 92), (-3, 3), (10, 12), 'steel', ('x', 'z', -3, 0))
    m.box((92, 93), (-3, 3), (3, 11), 'gunmetal')                         # butt pad
    for x in range(69, 90, 4):                                            # grooves across the top and down the sides
        m.paint((x, x), (-3, 3), (2, 7), 'gunmetal', shade=2)
        m.paint((x + 1, x + 1), (-3, 3), (2, 3), 'silver', shade=6)
    # label: black plate, yellow lettering (top deck and both sides)
    m.box((46, 60), (-2, 2), (0, 0), 'black', shade=1)
    for x, ys in ((47, (-1, 0, 1)), (48, (-1, 1)), (50, (-1, 0, 1)), (51, (0,)), (52, (-1, 0, 1)), (54, (-1, 1)), (55, (-1, 0, 1)),
                  (57, (-1, 0)), (58, (0, 1)), (59, (-1,))):
        for y in ys:
            m.paint((x, x), (y, y), (0, 0), 'yellow', shade=5)
    m.decal('both', (47, 4), ['kkkkkkkkkkkk', 'kyykykyykyyk', 'kykyykykykyk', 'kkkkkkkkkkkk'], {'k': ['black', 1], 'y': ['yellow', 5]})
    # pistol grip, trigger guard, trigger
    for i, z in enumerate(range(12, 22)):
        x0 = 56 + (i + 1) // 3
        m.box((x0 + 1, x0 + 6), (-2, 2), (z, z), 'gunmetal')
        m.box((x0, x0 + 7), (-1, 1), (z, z), 'gunmetal')
    m.box((49, 49), (-1, 1), (12, 15), 'gunmetal', shade=2)
    m.box((49, 57), (-1, 1), (16, 16), 'gunmetal', shade=2)
    m.box((53, 54), (0, 0), (12, 13), 'black', shade=3)
    m.box((54, 55), (0, 0), (14, 14), 'black', shade=3)


def tank(m):
    # the water tank: a fat cylinder with domed ends and two raised paler bands
    m.lathe('x', TANK, [(30, 2.0), (31, 3.6), (33, 4.6), (55, 4.6), (57, 3.6), (58, 2.0)], 'toyblue')
    for x in (35, 36, 52, 53):
        m.cyl('x', TANK, 5.3, (x, x), 'lblue')
    m.cyl('x', TANK, 1.6, (28, 29), 'silver')                             # filler cap at the front
    # two wire hoops strapping it to the gun
    for x in (40, 48):
        m.cyl('x', TANK, 6.5, (x, x), 'steel', hollow=5.5)
    # saddle between the tank and the receiver
    m.box((38, 50), (-3, 0), (0, 1), 'gunmetal')
    # coiled hose beside the tank (left), and its tail from the tank's rear down into the stock
    m.coil('x', (3, -1), 1.5, (41, 51), 'silver', wire=0.75, pitch=2.5)
    m.line((58, -3, -4), (63, -1, -1), 0.8, 'gunmetal')
    m.line((63, -1, -1), (66, 0, 2), 0.8, 'gunmetal')


PARTS = {
    'super_soaker_gun': (gun, "Super Soak'em gun: round grey barrel with a muzzle ring, pump tube and ribbed pump handle, "
                              '7-wide receiver with a black/yellow label on the top and sides, ribbed stock, pistol grip, trigger guard.'),
    'super_soaker_tank': (tank, "Super Soak'em tank: blue domed water tank with two pale bands, filler cap, two wire hoops, "
                                'saddle, coiled hose and the hose tail.'),
}
