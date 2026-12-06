"""Life's a Beach Conchanator (reskin of the devastator; HUD 2510 / 2511, pickup 29).

A big grey-mauve conch shell: the body whorl with ten winding ribs and blunt shoulder knobs, its flared mouth
(pale pink lining, dark throat) to the front with the outer lip flaring on the upper left and running out into
the curled canal tip of HUD 2510, and behind it the ribbed whorls of the spire winding back to a point (a tube
swept along a shrinking helix); warm brown patches and the art's greenish spots. Held by one long blunt spine
under the first whorl (the art shows no hand; all fingers wrap, there is no trigger). The devastator's two
muzzles are the right and left halves of the mouth. Smaller than the devastator it replaces (0.70 m).
All original (parts/conchanator_shell.vox, drawn by parts/src/conchanator.py); nothing from Voxel Duke.
"""


def build(m):
    m.part('conchanator_shell')
    m.mark('grip', x=(34, 46), y=(-2, 2), z=(8, 19))
    m.mark('muzzle', x=(0, 3), y=(-12, 12), z=(-12, 12))
    m.mark('flash_r', x=(0, 3), y=(-12, -4), z=(-9, 9))
    m.mark('flash_l', x=(0, 3), y=(4, 12), z=(-9, 9))
    m.mark('support', x=(8, 22), z=(8, 13))
    m.option(length_m=0.70)
