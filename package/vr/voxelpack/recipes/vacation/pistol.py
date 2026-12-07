"""Life's a Beach water pistol (reskin of the pistol; HUD 2524-2531, pickup 21).

A moulded blue plastic squirt gun, fat like the HUD art shows it from behind: an octagonal hull about as wide
as it is high, a tapered nose with a pale collar and a white nozzle, a filler slot in the top deck, a recessed
panel, a row of grooves and a screw on each side, the back plate with its chrome screw right of centre, and a
darker raked grip with finger ribs, a white butt plug, trigger guard and the frame bar under the hull.
All original parts (parts/water_pistol_*.vox, drawn by parts/src/water_pistol.py); nothing from Voxel Duke.
"""


def by_hand(m):
    m.part('water_pistol_body')
    m.part('water_pistol_grip')
    m.mark('grip', x=(27, 41), y=(-2, 2), z=(12, 24))
    m.mark('trigger', x=(24, 26), z=(13, 15))
    m.mark('muzzle', x=(-3, 2), z=(2, 6))
    m.option(flash_colours=((235, 245, 255), (120, 170, 235)))

def traced(m):
    """Life's a Beach pickup 21 traced (36 x 20): the water pistol's left side."""
    ok = m.trace(21, [
        dict(x=(0, 35), z=(0, 10), section='box', half=3, chamfer=1),      # barrel and tank
        dict(x=(17, 25), z=(10, 14), section='box', half=1),              # trigger and guard
        dict(x=(24, 35), z=(10, 19), section='box', half=2.5, chamfer=1),  # grip
    ])
    if not ok:
        return False
    # the water clip: the core of the grip, a moving part of its own. On the reload (HUD 2528-2531) only it moves:
    # out on 6-10, a new one in on 14-19 (the base pistol's counters); the gun and the hand stay where they are.
    m.assign('mag', (26, 32), (-1, 1), (11, 19))
    m.animate('mag', {6: dict(move=(1, 0, 4)), 8: dict(move=(2, 0, 9)), 10: dict(hide=True),
                      14: dict(move=(2, 0, 9)), 17: dict(move=(1, 0, 4)), 19: {}})
    m.animate('all', {2: dict(rot=('y', 3, (30, 0, 14))), 3: dict(rot=('y', 1, (30, 0, 14))), 4: {}})   # a squirt's small kick
    m.mark('grip', x=(25, 34), y=(-2, 2), z=(11, 19))
    m.option(hold=dict(fist={}))           # a closed fist round the grip (it reads as a closed hand from every side)
    m.mark('trigger', x=(20, 23), z=(10, 12))
    m.mark('muzzle', x=(0, 1), z=(1, 8))
    m.option(flash_colours=((235, 245, 255), (120, 170, 235)), grip_axis=(0.25, 1.0))
    return True


def build(m):
    """The pickup sprite traced when the build has game data; the hand-modelled shape otherwise."""
    if not traced(m):
        by_hand(m)
