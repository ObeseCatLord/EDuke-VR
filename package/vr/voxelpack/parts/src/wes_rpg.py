"""Alien Armageddon Wes's rocket launcher (HUD 19697-19702, pickup 19696): a dark grey tube with a bright steel
warhead in its mouth, a panelled jacket with a carry rail, a boxy sight with a dark red lens on the left, a
framed ribbed foregrip, a raked trigger grip, a ribbed block and a rear post on a lower bar, a rear collar."""

AX = 7                        # z of the tube axis


def tube(m):
    m.cyl('x', (0, AX), 4.2, (16, 80), 'gunmetal')
    m.cyl('x', (0, AX), 4.9, (16, 18), 'black')                         # muzzle collar, open round the rocket
    m.cyl('x', (0, AX), 3.6, (16, 19), None)
    m.cyl('x', (0, AX), 3.6, (20, 20), 'black', shade=0)
    m.cyl('x', (0, AX), 4.6, (24, 25), 'steel')
    # the rocket: bright warhead with a darker tip, narrow neck into the tube
    m.lathe('x', (0, AX), [(0, 1.0), (3, 3.4), (5, 4.4), (10, 4.4), (12, 3.2), (15, 2.6), (20, 2.6)], 'white')
    m.lathe('x', (0, AX), [(0, 1.0), (3, 3.4)], 'steel')
    m.cyl('x', (0, AX), 4.4, (5, 5), 'silver', shade=3)
    # jacket: thicker, with recessed panels on the sides and top (HUD 19697)
    m.cyl('x', (0, AX), 5.0, (31, 78), 'gunmetal')
    m.cyl('x', (0, AX), 5.5, (31, 32), 'black')
    m.cyl('x', (0, AX), 5.5, (55, 56), 'black')
    m.cyl('x', (0, AX), 5.5, (77, 78), 'black')
    for x0, x1 in ((35, 52), (59, 74)):
        m.paint((x0, x1), (-6, 6), (6, 8), 'black', shade=2)
        m.paint((x0, x1), (-6, 6), (5, 5), 'steel', shade=4)
    # rear collar and open exhaust
    m.cyl('x', (0, AX), 4.9, (81, 87), 'black')
    m.cyl('x', (0, AX), 5.3, (86, 87), 'gunmetal')
    m.cyl('x', (0, AX), 3.4, (84, 87), None)
    m.cyl('x', (0, AX), 3.4, (83, 83), 'black', shade=0)
    # carry rail on two posts
    m.box((40, 72), (-1, 1), (-1, 0), 'black')
    m.box((43, 69), (-1, 1), (0, 0), None)
    m.box((40, 42), (-1, 1), (0, 2), 'black')
    m.box((70, 72), (-1, 1), (0, 2), 'black')
    m.box((43, 69), (0, 0), (-1, -1), 'gunmetal', shade=5)


def sight(m):
    # boxy sight on the left with a round dark red lens facing the player
    m.box((31, 46), (5, 9), (3, 9), 'black')
    m.box((31, 46), (9, 9), (3, 3), None)
    m.box((31, 46), (9, 9), (9, 9), None)
    m.box((46, 47), (5, 9), (4, 8), 'gunmetal')
    m.cyl('x', (7, 6), 1.6, (47, 47), 'darkred', shade=3)
    m.box((47, 47), (7, 7), (5, 5), 'red', shade=5)
    m.cyl('x', (7, 6), 1.6, (31, 31), 'navy', shade=2)
    m.box((35, 42), (9, 9), (5, 7), 'gunmetal', shade=4)
    m.box((36, 41), (4, 5), (9, 10), 'black')                           # bracket to the tube


def grips(m):
    # foregrip frame: front post, bottom bar, ribbed grip (the hand of the HUD frames)
    m.box((18, 20), (-1, 1), (11, 20), 'black')
    m.box((18, 31), (-1, 1), (19, 20), 'black')
    m.box((26, 31), (-2, 2), (11, 20), 'gunmetal')
    for z in (13, 15, 17):
        m.paint((26, 31), (-2, 2), (z, z), 'black', shade=1)
    # trigger grip (raked), guard and trigger
    for i, z in enumerate(range(12, 22)):
        x0 = 50 + i // 3
        m.box((x0, x0 + 5), (-2, 2), (z, z), 'gunmetal')
    m.box((52, 59), (-2, 2), (21, 22), 'black')
    m.box((44, 49), (-1, 1), (16, 16), 'black', shade=2)
    m.box((44, 44), (-1, 1), (12, 15), 'black', shade=2)
    m.box((47, 48), (0, 0), (12, 13), 'steel', shade=3)
    m.box((48, 48), (0, 0), (14, 14), 'steel', shade=3)
    # ribbed block with a light plate, lower bar, rear post
    m.box((66, 71), (-2, 2), (12, 20), 'black')
    m.box((68, 70), (-3, 3), (14, 18), 'steel', shade=3)
    for z in (13, 15, 17, 19):
        m.box((66, 66), (-2, 2), (z, z), 'gunmetal', shade=4)
    m.box((66, 78), (-1, 1), (19, 20), 'black')
    m.box((76, 78), (-1, 1), (12, 20), 'black')
    m.box((45, 78), (-2, 2), (11, 11), 'black')


PARTS = {
    'wes_rpg_tube': (tube, "Wes's launcher tube: dark tube with an open muzzle collar round the bright steel warhead, panelled "
                           'jacket, carry rail on posts, rear collar with an open exhaust.'),
    'wes_rpg_sight': (sight, "Wes's launcher sight: black box on the left with a dark red lens at the rear."),
    'wes_rpg_grips': (grips, "Wes's launcher grips: framed ribbed foregrip, raked trigger grip with guard and trigger, ribbed "
                             'block with a light plate, lower bar and rear post.'),
}
