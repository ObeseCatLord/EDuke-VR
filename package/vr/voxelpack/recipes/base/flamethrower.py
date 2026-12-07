"""World Tour Incinerator (the flamethrower; pickup 5134, HUD 5138-5140, pilot light 5174).

What the art shows: a red, boat-shaped fuel hull with orange lit edges and a pointed tail, a sunken black
equipment bay with a hazard-striped rim and a valve block standing in it, a big riveted steel burner head at
the front with a dark nozzle, a pressure gauge on a stalk between the head and the hull (its dial toward the
player), red valve knobs, a handle on the left for the off hand with an orange and yellow end, and the right
hand behind the hull on an upright handle with a black thumb button over it. Here the rear handle is a spade
grip: the red fin of the pickup is its upper arm, the pointed tail its lower arm, the trigger hangs inside.
All original parts (parts/incinerator_*.vox, drawn by parts/src/incinerator.py); nothing from Voxel Duke in
the model. The flame (Voxel Duke's fire effect voxels) and the pilot light are added by effects.py at the
muzzle mark, which is the nozzle.
"""


def by_hand(m):
    m.part('incinerator_hull')
    m.part('incinerator_burner')
    m.part('incinerator_gauge')
    m.part('incinerator_side_handle')
    m.part('incinerator_spade_grip')
    m.mark('grip', x=(59, 69), y=(-2, 2), z=(-8, 3))
    m.mark('trigger', x=(57, 58), y=(0, 0), z=(-8, -5))
    m.mark('muzzle', x=(0, 3), y=(-3, 3), z=(-3, 3))
    m.mark('support', x=(24, 28), y=(8, 15), z=(-1, 3))

def traced(m):
    """Pickup 5134 traced (71 x 35; World Tour's Incinerator: the Freezethrower's hull in red, a gauge on top).
    Voxel Duke has no model of it: widths as for the freezer."""
    ok = m.trace(5134, [
        dict(x=(16, 26), z=(0, 11), section='round', half=3.5),             # the gauge on its stalk: round, in the middle
        dict(x=(30, 49), z=(0, 21), section='box', half=5, chamfer=1),      # the machinery: a narrow strip, the hull's red shoulders either side
        dict(x=(0, 3), section='round', half=3),
        dict(x=(4, 16), section='round', half=7.5, small=2.5),
        dict(x=(17, 24), section='box', half=10, chamfer=4, small=2.5),
        dict(x=(25, 54), section='box', half=12.5, chamfer=4, small=3),
        dict(x=(55, 63), section='box', half=8, chamfer=3, small=3),
        dict(x=(64, 70), section='box', half=3.5, chamfer=1),
    ])
    if not ok:
        return False
    # Held like the Freezethrower it is built on: a fist on each side handle (they stick out inside the outline).
    m.material('handle', [1, 2, 3, 4, 6, 8, 11], sprite=True)
    m.cyl('y', (33, 22), 2.0, (12, 22), 'handle')                          # left (off hand)
    m.cyl('y', (33, 22), 2.6, (22, 23), 'handle')
    m.cyl('y', (57, 22), 2.0, (-20, -7), 'handle')                         # right rear (trigger hand)
    m.cyl('y', (57, 22), 2.6, (-21, -20), 'handle')
    m.mark('grip', x=(55, 59), y=(-19, -11), z=(20, 24))
    m.mark('muzzle', x=(0, 2))
    m.mark('support', x=(31, 35), y=(14, 21), z=(20, 24))
    m.option(support_hold=dict(kind='bar'))      # how the off hand closes on it (solve_supports.py)
    m.option(handlebar=True, hold=dict(fist=dict(r=0.021, half=0.021, top=0.05, clear=0.05), wrap_deg=10),
             hold_note='held by its two side handles like the Freezethrower: the trigger hand on the right rear handle')
    return True


def build(m):
    """The pickup sprite traced when the build has game data; the hand-modelled shape otherwise."""
    if not traced(m):
        by_hand(m)
