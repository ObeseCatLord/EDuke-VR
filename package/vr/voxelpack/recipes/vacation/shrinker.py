"""Life's a Beach Voodoo Ring, green eye (reskin of the shrinker; HUD 2556-2557, pickup 25).

Not a gun: a dark metal skull ring on the middle finger, two bone charms hanging from it on cords; the skull's
eye lights up green when it fires.

Traced from pickup 25 (39 x 13), which shows the ring from above: the square skull bezel (x 0-14) and the two
bone charms on their black cords trailing behind it. The trace is laid flat (`lay_flat`), so the sprite is what
the player sees on the back of the hand, as in the HUD frames: bezel on the first phalanx of the middle finger,
charms over the back of the hand toward the wrist. What the sprite cannot show is the band round the finger,
added under the bezel in the bezel's own tones. Without game data the hand-modelled ring (parts/voodoo_ring_*.vox)
is built instead. Nothing from Voxel Duke (it has no such item).

Worn, not held (`hold worn`): the hand is open and relaxed, back up (the HUD's view), and the middle of the
middle finger's first phalanx sits in the band (`palm` = the band's centre). The model is symmetric about y = 0
and lies on top of the hand, so the left hand wears it the same way. The shot leaves the skull's eye (the muzzle
mark; the flash is the eye lighting up).
"""

EYES = {'green': ([249, 249, 250, 250, 250, 251, 251], ((225, 255, 190), (70, 220, 50))),
        'red': ([246, 246, 247, 247, 247, 248, 248], ((255, 225, 190), (240, 50, 30)))}
PALM = (8, -0.5, 1.5)
HOLD = dict(wrap_deg=0.0, wrist_pitch_deg=0.0, knuckle_gap=-0.044)
DENSITY = 0.004                                   # metres per voxel: the band fits the hand model's finger


VOXEL_M = 0.0026                                  # the 13-pixel bezel is 3.4 cm: a little wider than the finger


def traced(m, eye):
    ok = m.trace(25, [
        dict(x=(0, 14), section='box', half=1.5),                 # the bezel: a plate three voxels thick
        dict(x=(15, 38), section='round', half=1.5),              # cords (thin) and bones (round)
    ])
    if not ok:
        return False
    img = m.sprite(25)
    m.lay_flat()                                                  # x along the finger, y across (row 6 on y = 0), z 0-2
    ramp, flash = EYES[eye]
    m.material('voodoo_band', [98, 4, 7, 10, 12, 18, 25], sprite=True)          # the bezel's own tones (spritecolour.py)
    m.cyl('x', (0, 7.5), 6.6, (4, 10), 'voodoo_band', hollow=5.4)               # the band round the finger, under the bezel
    # the skull's eye sockets: the darkest pixels of the skull's upper half light up
    import numpy as np
    pal = m.palette[img[2:7, 5:11].astype(int)].astype(float) @ np.array([0.299, 0.587, 0.114])
    pal[img[2:7, 5:11] == 255] = 1e9
    m.material(f'voodoo_eye_{eye}', ramp)
    r, c = np.unravel_index(int(np.argmin(pal)), pal.shape)
    ex, ey = 5 + int(c), 6 - (2 + int(r))
    m.paint((ex, ex), (ey, ey), (0, 0), f'voodoo_eye_{eye}', shade=3)
    m.mark('grip', x=(4, 10), y=(-6, 6), z=(2, 14))
    m.mark('muzzle', x=(ex, ex), y=(ey, ey), z=(0, 0))
    m.option(length_m=VOXEL_M * 39, handlebar=True, palm=(7, 0, 7.5), flash_colours=flash,
             hold=dict(worn=dict(segment='middle_proximal', at=0.5), dorsal=[0, 0, 1]),
             hold_note='a worn item: the open hand, back up, with the ring on the middle finger')
    return True


def by_hand(m, eye='green'):
    ramp, flash = EYES[eye]
    m.part('voodoo_ring_ring')
    m.part('voodoo_ring_charms')
    m.material(f'voodoo_eye_{eye}', ramp)
    m.paint((-8, -8), (-1, -1), (-1, -1), f'voodoo_eye_{eye}', shade=3)      # unlit at rest, but green or red
    m.mark('grip', x=(-5, 5), y=(-1, 1), z=(-5, 5))
    m.mark('muzzle', x=(-8, -8), y=(-1, -1), z=(-1, -1))
    lo, hi = m.bounds()
    m.option(length_m=DENSITY * (int(hi[0]) - int(lo[0]) + 1), upright=True, palm=PALM, hold=HOLD, flash_colours=flash)


def build(m, eye='green'):
    if not traced(m, eye):
        by_hand(m, eye)
