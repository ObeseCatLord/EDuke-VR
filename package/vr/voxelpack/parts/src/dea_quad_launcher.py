"""Alien Armageddon DEA quad launcher (HUD 21989-21994, pickup 21987): four steel barrels in a square round a
dark core with flared open mouths, dark window panels, blue trim and green lights; a blue chrome body with a
hood and a two-button panel tapering into a ribbed tail; a dark grip with a foot and a skid in front."""

MATERIALS = {
    'led_green': ([249, 249, 250, 250, 251, 251, 251], (40, 255, 60)),
}
BARRELS = ((-3.5, 5), (3.5, 5), (-3.5, 11), (3.5, 11))


def barrels(m):
    m.box((3, 36), (-3, 3), (3, 13), 'black')                           # dark core
    for y, z in BARRELS:
        m.cyl('x', (y, z), 3.0, (2, 36), 'silver')
        m.lathe('x', (y, z), [(0, 3.7), (2, 3.5), (5, 3.0)], 'white')   # flared mouth
        m.cyl('x', (y, z), 1.9, (0, 3), None)
        m.cyl('x', (y, z), 1.9, (4, 4), 'black', shade=0)
    m.box((2, 34), (-1, 1), (0, 1), 'silver')                           # top rail
    m.box((2, 34), (0, 0), (0, 0), 'white', shade=6)
    for s in (-1, 1):
        for z in (5, 11):
            m.paint((9, 29), (s * 6, s * 7), (z - 1, z + 1), 'black', shade=1)       # window panels
            m.paint((31, 32), (s * 6, s * 7), (z, z), 'black', shade=0)               # the round hole (HUD)
            for x in (7, 15, 21):
                m.paint((x, x), (s * 5, s * 7), (z - 2, z - 2), 'led_green')          # lights along the top edge
        m.box((5, 36), (s * 5, s * 5), (8, 8), 'blue')                  # blue trim between the barrels
        m.box((5, 36), (s * 6, s * 6), (8, 8), 'blue', shade=5)
    m.box((34, 37), (-6, 6), (2, 14), 'navy')                           # collar frame
    m.box((34, 37), (-7, 7), (4, 12), 'navy')


def body(m):
    for x in range(37, 58):                                             # blue chrome body tapering to the tail
        t = (x - 37) / 20.0
        hw, top, bot = int(round(5 - 3 * t)), int(round(4 + 3 * t)), int(round(13 - 2 * t))
        m.box((x, x), (-hw, hw), (top, bot), 'lblue')
        m.box((x, x), (-hw, -hw), (top, top), None)
        m.box((x, x), (hw, hw), (top, top), None)
        m.box((x, x), (-hw, hw), (bot, bot), 'blue')
    m.box((57, 69), (-2, 2), (7, 11), 'lblue')                          # tail
    m.box((57, 69), (-2, -2), (7, 7), None)
    m.box((57, 69), (2, 2), (7, 7), None)
    for x in (62, 64, 66):
        m.box((x, x), (-2, 2), (7, 11), 'navy', shade=3)
    m.box((69, 69), (-1, 1), (8, 10), 'white', shade=6)
    # hood over the front of the body, a dark gap under its rear edge
    m.box((35, 45), (-3, 3), (1, 3), 'lblue')
    m.box((35, 45), (-4, 4), (2, 3), 'lblue')
    m.box((42, 45), (-4, 4), (3, 3), None)
    m.box((42, 44), (-3, 3), (3, 3), 'black', shade=0)
    m.box((35, 36), (-4, 4), (1, 3), 'blue')
    # the plate with two dark trapezoid buttons behind the hood
    m.decal('top', (47, -3), ['wwwww', 'wkkww', 'wkkkw', 'wwwww', 'wkkkw', 'wkkww', 'wwwww'], {'w': ['steel', 5], 'k': ['navy', 0]})
    for s in (-1, 1):                                                   # dark panel line along each side
        m.paint((38, 50), (s * 3, s * 5), (9, 9), 'navy', shade=3)


def grip(m):
    for i, z in enumerate(range(12, 22)):                               # dark raked grip
        x0 = 50 + (i + 1) // 3
        m.box((x0, x0 + 5), (-2, 2), (z, z), 'navy')
    for z in (15, 17, 19):
        m.paint((50, 60), (-2, 2), (z, z), 'blue', shade=1)
    m.box((47, 48), (0, 0), (13, 14), 'white', shade=4)                 # trigger
    m.box((48, 48), (0, 0), (15, 15), 'white', shade=4)
    m.box((53, 60), (-2, 2), (21, 22), 'navy')                          # foot (AA's strut to the tail would cross the wrist)
    m.line((44, 0, 13), (39, 0, 18), 1.6, 'lblue')                      # blue strut down to the skid
    m.box((24, 41), (-3, 3), (18, 20), 'navy')                          # skid, pointed at the front
    m.wedge((18, 24), (-3, 3), (18, 20), 'navy', ('x', 'z', 2, 0))
    m.box((18, 41), (-3, -3), (18, 18), None)
    m.box((18, 41), (3, 3), (18, 18), None)
    m.box((26, 38), (-1, 1), (18, 18), 'blue', shade=3)


PARTS = {
    'dea_quad_launcher_barrels': (barrels, 'DEA quad launcher barrels: four open steel tubes with flared mouths round a dark '
                                           'core, top rail, window panels, blue trim, green lights, collar frame.'),
    'dea_quad_launcher_body': (body, 'DEA quad launcher body: blue chrome body tapering into a ribbed tail, hood, two-button plate.'),
    'dea_quad_launcher_grip': (grip, 'DEA quad launcher grip: dark raked grip with a foot, trigger, blue strut and skid.'),
}
