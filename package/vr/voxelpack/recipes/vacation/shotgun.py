"""Life's a Beach Super Soak'em (reskin of the shotgun; HUD 2613-2619, pickup 28).

A grey pump water gun: a round barrel with a muzzle ring over a thinner pump tube and a ribbed pump handle, a
boxy receiver with the black-and-yellow SUPER SOAK'EM label, a ribbed stock, and the blue water tank riding on
the top right with its two pale bands, two wire hoops, a coiled hose and the hose tail into the stock, as the
HUD frames show it from behind. All original parts (parts/super_soaker_*.vox, drawn by
parts/src/super_soaker.py); nothing from Voxel Duke.
"""


def by_hand(m):
    m.part('super_soaker_gun')
    m.part('super_soaker_tank')
    m.mark('grip', x=(57, 66), y=(-2, 2), z=(13, 21))
    m.mark('trigger', x=(53, 55), z=(12, 14))
    m.mark('muzzle', x=(0, 3), z=(1, 7))
    m.mark('support', x=(21, 36), z=(6, 12))
    m.option(flash_colours=((235, 245, 255), (120, 170, 235)))

def traced(m):
    """Life's a Beach pickup 28 traced (87 x 25; the sprite shows the right side, muzzle to the right: flipped):
    the Super Soak'em with its round tank on top."""
    ok = m.trace(28, [
        dict(x=(24, 66), z=(0, 8), section='round', half=4.5),             # the tank
        dict(x=(0, 86), z=(8, 15), section='box', half=3, chamfer=1),      # gun body and ribbed pump
        dict(x=(0, 86), section='box', half=2, chamfer=0),                 # grip, guard and what hangs below
    ], flip=True)
    if not ok:
        return False
    # the ribbed pump handle at the front (x 0-19 under the barrel's top row): pulled out forward and pushed home
    # with the HUD's pump frames (2616-2619, the base shotgun's counters), as a water gun's pump works
    m.assign('pump', (0, 19), (-9, 9), (10, 24))
    m.animate('pump', {10: dict(move=(-2, 0, 0)), 11: dict(move=(-4, 0, 0)), 12: dict(move=(-4, 0, 0)), 14: dict(move=(-2, 0, 0)), 16: {}})
    m.mark('grip', x=(50, 58), y=(-2, 2), z=(15, 24))
    m.option(hold=dict(fist={}))           # a closed fist round the grip
    m.mark('trigger', x=(46, 49), z=(14, 16))
    m.mark('muzzle', x=(0, 2), z=(8, 14))
    m.mark('support', x=(4, 18), z=(12, 15))
    m.option(support_hold=dict(kind='cradle'))      # how the off hand closes on it (solve_supports.py)
    m.option(flash_colours=((235, 245, 255), (120, 170, 235)))
    return True


def build(m):
    """The pickup sprite traced when the build has game data; the hand-modelled shape otherwise."""
    if not traced(m):
        by_hand(m)
