"""Life's a Beach Coconut Launcher (reskin of the RPG; HUD 2544-2546, pickup 23).

A fat, short bundle of nine bamboo canes round one wide launch tube with a big open mouth (a coconut sits in
it), nodes and staggered cane ends, two rope lashings whose loops cross on the flanks like the pickup sprite's,
a top strand, and the leaf sprig of HUD 2544 on top. A shoulder launcher's layout: a raked bamboo pistol grip
with a trigger peg under the middle, the tube running on behind it, and a fore grip for the off hand. Shorter
than the RPG it replaces (0.84 m), as the art shows a stubby bundle. All original parts
(parts/coconut_launcher_*.vox, drawn by parts/src/coconut_launcher.py); nothing from Voxel Duke.
"""


def by_hand(m):
    m.part('coconut_launcher_canes')
    m.part('coconut_launcher_coconut')
    m.part('coconut_launcher_lashing')
    m.part('coconut_launcher_sprig')
    m.part('coconut_launcher_handle')
    m.mark('grip', x=(45, 53), y=(-2, 2), z=(13, 23))
    m.mark('trigger', x=(41, 43), z=(11, 13))
    m.mark('muzzle', x=(2, 3), y=(-6, 6), z=(-6, 6))
    m.mark('support', x=(20, 25), z=(11, 18))
    m.option(length_m=0.84)

def traced(m):
    """Life's a Beach pickup 23 traced (76 x 25): the Coconut Launcher, a round bundle of bamboo with two crossed
    lashings. The sprite shows no handle; a bamboo stub is added under the rear for the trigger hand and a
    shorter one forward for the off hand."""
    if not m.trace(23, [dict(x=(0, 75), section='round', half=9, small=2)]):
        return False
    m.material('cane', [144, 145, 146, 147, 148, 149, 151], sprite=True)
    for z in range(22, 35):
        m.cyl('z', (56 + (z - 22) * 0.25, 0), 2.4, (z, z), 'cane')
    m.cyl('z', (26, 0), 2.2, (22, 29), 'cane')
    m.mark('grip', x=(54, 62), y=(-2, 2), z=(24, 34))
    m.mark('muzzle', x=(0, 2))
    m.mark('support', x=(24, 28), z=(23, 29))
    m.option(support_hold=dict(kind='peg'))      # how the off hand closes on it (solve_supports.py)
    m.option(length_m=0.56)                # the HUD shows a bundle about as thick as a forearm: 13 cm, not 20
    return True


def build(m):
    """The pickup sprite traced when the build has game data; the hand-modelled shape otherwise."""
    if not traced(m):
        by_hand(m)
