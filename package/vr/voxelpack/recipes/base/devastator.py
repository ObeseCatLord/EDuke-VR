"""Duke's Devastator (weapon 7; HUD 2510 idle, 2511 firing with the glowing coils; pickup 29).

Two rocket pods side by side, each with a block of small launch tubes at the front and a grip under its rear,
joined by a dark central body that carries a ribbed coil block (it glows when firing), a brace running
diagonally across it and a red status window. Original work, procedural shapes only.

Moving parts (counters = kickback_pic): shots on 3; the pods kick back on 2-6, the left one a counter earlier.
"""


def pod(m, y0):
    m.box((2, 52), (y0 - 5, y0 + 5), (-4, 5), 'gunmetal')
    m.box((2, 52), (y0 - 4, y0 + 4), (-5, 6), 'gunmetal')                   # chamfered
    m.box((0, 3), (y0 - 5, y0 + 5), (-5, 6), 'steel')                      # muzzle block
    for dy in (-3, 0, 3):
        for dz in (-3, 0, 3):
            m.box((0, 2), (y0 + dy, y0 + dy), (dz, dz + 1), None)
            m.box((3, 3), (y0 + dy, y0 + dy), (dz, dz + 1), 'black', shade=0)
    for x in range(8, 30, 5):                                              # cooling ribs
        m.paint((x, x + 1), (y0 - 5, y0 + 5), (-5, 6), 'black', shade=2)
    m.box((30, 50), (y0 - 5, y0 + 5), (-6, -5), 'steel')                   # top rail
    m.paint((32, 48), (y0 - 1, y0 + 1), (-6, -6), 'black', shade=1)
    for z in range(6, 19):                                                 # grip under the rear
        dx = int(round((z - 6) * 0.3))
        m.box((42 + dx, 48 + dx), (y0 - 2, y0 + 2), (z, z), 'black')
    m.box((39, 40), (y0, y0), (7, 10), 'steel', shade=2)                   # trigger


def by_hand(m):
    m.material('coil', [129, 131, 133, 136, 139, 141, 143])
    with m.group('pod_r'):
        pod(m, -13)
    with m.group('pod_l'):
        pod(m, 13)
    # central body
    m.box((20, 66), (-7, 7), (-3, 7), 'black')
    m.box((24, 62), (-8, 8), (-1, 5), 'gunmetal')
    m.box((26, 46), (-6, 6), (-7, -4), 'gunmetal')                         # the coil block
    for x in range(27, 46, 3):
        m.box((x, x + 1), (-6, 6), (-8, -8), 'coil', shade=2)
        m.box((x, x + 1), (-7, 7), (-7, -5), 'black', shade=3)
    m.line((22, -7, -9), (60, 7, -9), 1.2, 'steel')                        # the diagonal brace
    m.box((50, 58), (-4, 4), (-5, -4), 'gunmetal')
    m.box((51, 57), (-3, 3), (-6, -6), 'black')
    m.box((52, 56), (-2, 2), (-6, -6), 'red', shade=5)                     # status window
    m.glow((52, 56), (-2, 2), (-6, -6))
    m.box((66, 76), (-5, 5), (-2, 6), 'gunmetal')                          # rear housing
    m.box((76, 78), (-3, 3), (0, 4), 'black')
    for y in (-8, 8):                                                      # struts to the pods
        for x in (26, 44):
            m.box((x, x + 3), (min(y, y * 2 // 2), max(y, y)), (0, 3), 'steel')
    m.box((26, 29), (-9, 9), (0, 3), 'steel')
    m.box((44, 47), (-9, 9), (0, 3), 'steel')

    _pods(m)
    m.mark('grip', x=(43, 52), y=(-15, -11), z=(8, 18))
    m.mark('trigger', x=(39, 40), y=(-13, -13), z=(7, 10))
    m.mark('muzzle', x=(0, 3), y=(-18, -8), z=(-5, 6))
    m.mark('flash_r', x=(0, 3), y=(-18, -8), z=(-5, 6))
    m.mark('flash_l', x=(0, 3), y=(8, 18), z=(-5, 6))
    m.mark('support', x=(43, 52), y=(11, 15), z=(8, 18))

KICK = {1: dict(move=(1, 0, 0)), 2: dict(move=(3, 0, 0)), 3: dict(move=(5, 0, 0)), 4: dict(move=(3, 0, 0)),
        5: dict(move=(1, 0, 0)), 6: {}}


def _pods(m):
    """The HUD pushes the firing pod back by 4, 12, 24, 12, 4 pixels on counters 1-5 and fires the two pods in
    turn (the game's hbomb_hold_delay): the left pod's cycle is fire_NN, the right pod's the alternate cycle."""
    m.animate('pod_l', KICK)
    m.animate('pod_r', KICK, alt=True)
    m.option(flash_frames={'flash_l': ['fire_01', 'fire_02', 'fire_03'], 'flash_r': ['alt_01', 'alt_02', 'alt_03']})


def traced(m):
    """Pickup 29 traced (79 x 25, Voxel Duke's size) as Voxel Duke builds it: the side view is one pod, and there
    are two of them side by side (each its own moving part, with its own rear stock) joined by round couplings."""
    ok = m.trace(29, [
        dict(x=(0, 57), section='box', half=5, chamfer=2, small=2, y=(16, -16), group=('pod_l', 'pod_r')),   # Voxel Duke's pods: 42 across
        dict(x=(58, 78), section='box', half=2.5, chamfer=1, small=1.5, y=(16, -16), group=('pod_l', 'pod_r')),  # each pod's own stock, as Voxel Duke has them
    ])
    if not ok:
        return False
    m.material('body', [1, 2, 3, 4, 6, 8, 11], sprite=True)
    # The top of each pod as the HUD frames show it from behind (2510 / 2511): a dark ribbed coil in a recess at
    # the front, a hazard mark, the red read-out window in its frame with three amber marks behind it, vent slots
    # at the rear; and the launch mouth in the pod's front face. Painted on the top faces and cut inside the
    # outline: the side view stays the sprite.
    ribs = 'kwkwkwkwkwkwkw'
    top = [ribs + '..............' + '......' + 'vv.vv.vv',
           ribs + '..kkkkkkkkkk..' + '......' + '........',
           ribs + '..kRRRRRRRRk..' + 'a.a.a.' + 'vv.vv.vv',
           ribs + 'hjkrrrrrrrrk..' + '......' + '........',
           ribs + 'jhkRRRRRRRRk..' + 'a.a.a.' + 'vv.vv.vv',
           ribs + '..kkkkkkkkkk..' + '......' + '........',
           ribs + '..............' + '......' + 'vv.vv.vv']
    legend = {'k': ['black', 1], 'w': ['wood', 1], 'R': ['red', 4], 'r': ['red', 6], 'a': ['amber', 5],
              'h': ['yellow', 5], 'j': ['black', 0], 'v': ['black', 2]}
    for c in (16, -16):
        m.decal('top', (13, c - 2), (top if c > 0 else top[::-1])[1:6], legend)    # not the outermost lines: they are the sprite's own top row
        m.glow((30, 37), (c - 1, c + 1), (0, 6))
        m.carve_inside((0, 1), (c - 3, c + 3), (5, 11))
        m.paint((2, 2), (c - 3, c + 3), (5, 11), 'black', shade=0)
    for x in (12, 26, 46):                                                 # round couplings between the pods (Voxel Duke), no flat body
        m.cyl('y', (x, 12), 3.2, (-11, 11), 'body')
    _pods(m)
    m.mark('grip', x=(48, 52), y=(-18, -14), z=(17, 23))
    m.option(hold=dict(fist={}))           # a closed fist round the guard's rear post under the pod
    m.mark('trigger', x=(46, 46), y=(-16, -16), z=(17, 20))
    m.mark('muzzle', x=(0, 3), y=(-21, -11))
    m.mark('flash_r', x=(0, 3), y=(-21, -11))
    m.mark('flash_l', x=(0, 3), y=(11, 21))
    m.mark('support', x=(48, 52), y=(14, 18), z=(17, 23))
    m.option(support_hold=dict(kind='peg'))      # how the off hand closes on it (solve_supports.py)
    m.option(hold_note='twin pods: each hand holds the grip under its own pod, side by side')
    return True


def build(m):
    """The pickup sprite traced when the build has game data; the hand-modelled shape otherwise."""
    if not traced(m):
        by_hand(m)
