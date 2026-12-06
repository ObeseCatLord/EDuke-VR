"""Alien Armageddon: Wes's revolver (HUD 19684-19688, pickup 19681): a huge silver slab-barrelled revolver."""


def barrel(m):
    # slab barrel, 22 long: the bore tube on top (5 wide), the deeper and wider underlug below, a keel under it
    m.box((0, 21), (-2, 2), (2, 8), 'silver')
    m.box((0, 21), (-1, 1), (1, 1), 'silver')
    m.box((0, 21), (-3, 3), (9, 12), 'silver')
    m.box((0, 21), (-2, 2), (13, 13), 'silver')
    m.box((1, 18), (-1, 1), (14, 15), 'steel')
    m.box((1, 2), (-1, 1), (15, 15), None)
    # the long serrated rib on top (HUD 19687)
    for x in range(2, 21):
        m.paint((x, x), (-1, 1), (1, 1), 'silver', shade=6 if x % 2 else 2)
    m.box((1, 1), (0, 0), (0, 0), 'black', shade=2)                        # front sight
    m.box((2, 2), (0, 0), (0, 0), 'black', shade=3)
    # muzzle face: dark crown, large bore, the lug's ejector hole
    m.paint((0, 0), (-2, 2), (2, 8), 'steel', shade=3)
    m.paint((0, 0), (-1, 1), (3, 6), 'black', shade=0)
    m.paint((0, 0), (0, 0), (2, 7), 'black', shade=0)
    m.paint((0, 0), (-3, 3), (9, 13), 'steel', shade=2)
    m.paint((0, 0), (0, 0), (10, 11), 'black', shade=1)
    for side, s2 in ((-2, -3), (2, 3)):
        m.paint((3, 12), (side, side), (4, 4), 'steel', shade=2)           # flute along the bore tube
        m.paint((1, 21), (side, side), (8, 8), 'steel', shade=1)           # the step onto the lug
        m.paint((0, 21), (s2, s2), (9, 9), 'silver', shade=6)
        for x in (13, 15, 17):                                             # three vent slots in the lug
            m.paint((x, x), (s2, s2), (10, 11), 'black', shade=1)
        m.paint((4, 9), (s2, s2), (11, 11), 'steel', shade=2)


def frame(m):
    # the big cylinder, 9 across, fluted; cartridge rims show at its back face
    m.cyl('x', (0, 7), 4.6, (22, 33), 'silver')
    m.cyl('x', (0, 7), 4.6, (22, 22), 'steel', shade=3)
    m.cyl('x', (0, 7), 4.6, (33, 33), 'steel', shade=2)
    for y, z in ((-4, 7), (4, 7), (-2, 3), (2, 3), (-2, 11), (2, 11)):
        m.paint((25, 31), (y, y), (z, z), 'steel', shade=1)                # flutes
    for y, z in ((-4, 6), (4, 6), (-4, 8), (4, 8), (-3, 4), (3, 4), (-3, 10), (3, 10)):
        m.paint((33, 33), (y, y), (z, z), 'orange', shade=4)               # cartridge rims (HUD 19687)
    # top strap and the black rear sight block
    m.box((20, 37), (-2, 2), (1, 2), 'silver')
    m.paint((20, 37), (-2, 2), (1, 1), 'silver', shade=6)
    m.paint((22, 33), (0, 0), (1, 1), 'steel', shade=3)
    m.box((33, 37), (-2, 2), (0, 0), 'black', shade=2)
    m.box((33, 37), (0, 0), (0, 0), None)
    m.box((35, 37), (-2, 2), (1, 1), 'black', shade=3)
    # recoil shield and hammer shroud behind the cylinder, sloping back
    for z in range(2, 14):
        xb = 39 + (1 if 4 <= z <= 12 else 0) + (1 if 6 <= z <= 9 else 0)
        m.box((34, xb), (-2, 2), (z, z), 'silver')
        m.paint((xb, xb), (-2, 2), (z, z), 'silver', shade=5)
    m.box((34, 35), (-3, 3), (4, 10), 'silver')                            # the shield is wider than the frame
    m.paint((34, 35), (-3, 3), (4, 4), 'silver', shade=6)
    m.box((39, 42), (0, 0), (3, 6), 'black', shade=2)                      # hammer in its slot (HUD 19684)
    m.box((42, 42), (0, 0), (3, 4), None)
    m.paint((39, 41), (0, 0), (3, 3), 'black', shade=4)
    # lower frame under the cylinder, crane, trigger guard, trigger
    m.box((20, 36), (-2, 2), (12, 15), 'silver')
    m.box((22, 33), (-2, 2), (12, 12), None)
    m.cyl('x', (0, 7), 4.6, (23, 32), 'silver')
    for y, z in ((-2, 11), (2, 11)):
        m.paint((25, 31), (y, y), (z, z), 'steel', shade=1)
    m.paint((20, 36), (-2, 2), (15, 15), 'steel', shade=3)
    m.paint((24, 25), (2, 2), (13, 14), 'steel', shade=2)                  # cylinder latch
    m.box((19, 20), (-1, 1), (14, 19), 'silver', shade=4)
    m.box((20, 35), (-1, 1), (19, 19), 'silver', shade=3)
    m.box((19, 19), (-1, 1), (19, 19), None)
    m.box((30, 30), (0, 0), (16, 18), 'black', shade=3)
    m.box((29, 29), (0, 0), (17, 18), 'black', shade=2)


def grip(m):
    # raked dark walnut grip, 5 wide with rounded straps, and the silver butt cap cut across its heel
    for z in range(14, 31):
        t = (z - 14) / 16.0
        xf = 33 + int(round(6 * t))
        xb = 41 + int(round(min(6.0, (z - 14) * 0.6))) - (0 if z < 26 else (z - 25))
        for x in range(xf, xb + 1):
            hw = 1 if x in (xf, xb) else 2
            cap = z > 28.5 - (x - 39) * 0.85
            if cap:
                m.box((x, x), (-hw, hw), (z, z), 'silver')
            else:
                m.box((x, x), (-hw, hw), (z, z), 'wood', shade=(1, 0, 2, 1, 0)[(x * 3 + z * 2) % 5])
    for side in (-2, 2):
        m.paint((36, 44), (side, side), (16, 16), 'wood', shade=3)
        m.paint((37, 37), (side, side), (18, 18), 'silver', shade=5)       # grip screw


PARTS = {
    'wes_revolver_barrel': (barrel, 'Wes revolver: silver slab barrel, bore tube over a wider underlug with vent slots, '
                                    'serrated top rib, front sight, keel.'),
    'wes_revolver_frame': (frame, 'Wes revolver: fluted 9-wide cylinder with cartridge rims, top strap with black rear '
                                  'sight, recoil shield, hammer, lower frame, trigger guard and trigger.'),
    'wes_revolver_grip': (grip, 'Wes revolver: raked dark walnut grip, 5 wide, with a silver butt cap across the heel.'),
}
