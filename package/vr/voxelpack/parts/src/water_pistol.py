"""Life's a Beach water pistol (vacation.grp HUD 2524-2531, pickup 21): a fat moulded squirt gun."""


def body(m):
    # hull: 40 long, 9 wide, 11 high, chamfered to an octagon (the back plate in HUD 2524 is a rounded square)
    for z, hw in ((0, 2), (1, 3), (2, 4), (3, 4), (4, 4), (5, 4), (6, 4), (7, 4), (8, 4), (9, 3), (10, 2)):
        m.box((3, 39), (-hw, hw), (z, z), 'toyblue')
    # nose: the underside and the flanks close in to the nozzle, the top line stays straight
    for x, cut in ((2, 1), (1, 2), (0, 3)):
        for z, hw in ((0, 2), (1, 3), (2, 4), (3, 4), (4, 4), (5, 4), (6, 4), (7, 4), (8, 4), (9, 3), (10, 2)):
            if z <= 10 - 2 * cut and hw - cut >= 1:
                m.box((x, x), (-(hw - cut) if z else -max(1, hw - cut - 1), (hw - cut) if z else max(1, hw - cut - 1)), (z, z), 'toyblue')
    # nozzle: a pale collar, a white tip, a dark pinhole
    m.cyl('x', (0, 4), 2.2, (-1, -1), 'lblue', shade=5)
    m.cyl('x', (0, 4), 1.2, (-3, -2), 'white')
    m.paint((-3, -3), (0, 0), (4, 4), 'black', shade=0)
    # filler slot in the top deck (the black notch of HUD 2524 / 2528)
    m.box((13, 17), (-1, 1), (0, 0), None)
    m.box((13, 17), (-1, 1), (1, 1), 'black', shade=1)
    for side in (-4, 4):
        # recessed side panel with a lit lower lip
        m.box((17, 28), (side, side), (3, 6), None)
        s1 = side - (1 if side > 0 else -1)
        m.paint((17, 28), (s1, s1), (3, 6), 'toyblue', shade=2)
        m.paint((17, 28), (s1, s1), (6, 6), 'toyblue', shade=5)
        m.paint((17, 17), (s1, s1), (3, 6), 'navy', shade=3)
        # five grooves behind the nose, three low ones under the rear
        for x in (5, 7, 9, 11, 13):
            m.box((x, x), (side, side), (2, 5), None)
            m.paint((x, x), (s1, s1), (2, 5), 'navy', shade=3)
        for x in (30, 32, 34):
            m.box((x, x), (side, side), (6, 8), None)
            m.paint((x, x), (s1, s1), (6, 8), 'navy', shade=3)
        # a small screw ahead of the panel
        m.paint((15, 15), (side, side), (7, 7), 'silver', shade=5)
    # top edges catch the light; the seam line of the two shell halves runs down the top
    m.paint((3, 39), (0, 0), (0, 0), 'toyblue', shade=3, only='toyblue')
    m.paint((3, 39), (-2, -2), (0, 0), 'toyblue', shade=6, only='toyblue')
    m.paint((3, 39), (2, 2), (0, 0), 'toyblue', shade=6, only='toyblue')
    # back plate: a lighter rim and the chrome screw right of centre (HUD 2524)
    m.paint((39, 39), (-4, 4), (0, 10), 'toyblue', shade=4)
    m.box((40, 40), (-3, 3), (2, 8), 'toyblue', shade=5)
    m.box((40, 40), (-2, 2), (1, 9), 'toyblue', shade=5)
    m.box((40, 40), (-3, -1), (4, 6), 'silver', shade=5)
    m.paint((40, 40), (-2, -2), (5, 5), 'gunmetal', shade=1)
    m.paint((40, 40), (-3, -3), (4, 4), 'white', shade=6)


def grip(m):
    # frame under the body, ahead of the trigger (the lower bar of the pickup sprite)
    m.box((10, 22), (-2, 2), (11, 12), 'blue', shade=2)
    m.box((10, 21), (-2, 2), (12, 12), 'blue', shade=1)
    m.box((10, 10), (-2, 2), (11, 12), None)
    m.box((11, 11), (-2, 2), (12, 12), None)
    # raked handle, 5 wide with rounded front and back, 14 high
    for i, z in enumerate(range(11, 25)):
        x0 = 26 + (i + 1) // 3
        m.box((x0 + 1, x0 + 8), (-2, 2), (z, z), 'blue', shade=2)
        m.box((x0, x0 + 9), (-1, 1), (z, z), 'blue', shade=3)
        m.paint((x0 + 9, x0 + 9), (-1, 1), (z, z), 'blue', shade=1)           # back strap
        if i % 2 == 1 and 2 < i < 13:                                         # finger ribs on the sides
            m.paint((x0 + 2, x0 + 7), (-2, -2), (z, z), 'blue', shade=0)
            m.paint((x0 + 2, x0 + 7), (2, 2), (z, z), 'blue', shade=0)
    m.paint((30, 41), (-2, 2), (24, 24), 'white', shade=4)                    # filler plug in the butt
    # trigger guard and trigger
    m.box((20, 20), (-1, 1), (13, 16), 'blue', shade=0)
    m.box((20, 27), (-1, 1), (17, 17), 'blue', shade=0)
    m.box((24, 25), (0, 0), (13, 14), 'black', shade=3)
    m.box((25, 26), (0, 0), (15, 15), 'black', shade=3)


PARTS = {
    'water_pistol_body': (body, 'Water pistol hull: fat octagonal moulded shell, 40 long, 9 wide, 11 high, tapered nose '
                                'with a white nozzle, filler slot, recessed side panels, grooves, back plate with a chrome screw.'),
    'water_pistol_grip': (grip, 'Water pistol grip: raked 5-wide handle with finger ribs and a white butt plug, trigger guard, '
                                'trigger and the frame bar under the hull.'),
}
