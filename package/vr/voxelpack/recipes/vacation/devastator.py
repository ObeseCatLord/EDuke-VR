"""Life's a Beach Conchanator (reskin of the devastator; HUD 2510 / 2511, pickup 29).

A big grey-mauve conch shell: the body whorl with ten winding ribs and blunt shoulder knobs, its flared mouth
(pale pink lining, dark throat) to the front with the outer lip flaring on the upper left and running out into
the curled canal tip of HUD 2510, and behind it the ribbed whorls of the spire winding back to a point (a tube
swept along a shrinking helix); warm brown patches and the art's greenish spots. Held by one long blunt spine
under the first whorl (the art shows no hand; all fingers wrap, there is no trigger). The devastator's two
muzzles are the right and left halves of the mouth. Smaller than the devastator it replaces (0.70 m).
All original (parts/conchanator_shell.vox, drawn by parts/src/conchanator.py); nothing from Voxel Duke.
"""


def by_hand(m):
    m.part('conchanator_shell')
    m.mark('grip', x=(34, 46), y=(-2, 2), z=(8, 19))
    m.mark('muzzle', x=(0, 3), y=(-12, 12), z=(-12, 12))
    m.mark('flash_r', x=(0, 3), y=(-12, -4), z=(-9, 9))
    m.mark('flash_l', x=(0, 3), y=(4, 12), z=(-9, 9))
    m.mark('support', x=(8, 22), z=(8, 13))
    m.option(length_m=0.70)

def traced(m):
    """Life's a Beach pickup 29 traced (83 x 43): the Conchanator, a round conch shell with its mouth to the
    front. The sprite shows no handle; a stub is added under it for the trigger hand."""
    if not m.trace(29, [dict(x=(0, 82), section='round', small=1.5, under='mirror')]):
        return False
    m.material('shell', [8, 10, 12, 14, 16, 18, 21], sprite=True)
    for z in range(38, 52):
        m.cyl('z', (46 + (z - 38) * 0.25, 0), 2.5, (z, z), 'shell')
    m.cyl('z', (22, 0), 2.2, (36, 43), 'shell')
    m.mark('grip', x=(45, 53), y=(-2, 2), z=(41, 51))
    m.mark('muzzle', x=(0, 3))
    m.mark('flash_r', x=(0, 3), y=(-12, -2))
    m.mark('flash_l', x=(0, 3), y=(2, 12))
    m.mark('support', x=(20, 24), z=(37, 43))
    m.option(support_hold=dict(kind='peg'))      # how the off hand closes on it (solve_supports.py)
    m.option(length_m=0.34, hold=dict(fist={}))   # a closed fist round the rear grip, the thumb round its far side
    return True


def build(m):
    """The pickup sprite traced when the build has game data; the hand-modelled shape otherwise."""
    if not traced(m):
        by_hand(m)
