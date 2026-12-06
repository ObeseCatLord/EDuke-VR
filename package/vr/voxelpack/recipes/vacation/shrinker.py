"""Life's a Beach Voodoo Ring, green eye (reskin of the shrinker; HUD 2556-2557, pickup 25).

Not a gun: a dark metal skull ring on the middle finger, two bone charms hanging from it on cords; the skull's
eye lights up green when it fires. All original parts (parts/voodoo_ring_*.vox, drawn by parts/src/voodoo_ring.py
and shared with the expander's red-eyed ring); nothing from Voxel Duke.

Worn, not held. The hold solver has no open-hand pose (a finger that meets nothing closes into a fist, one that
is stopped at once is tucked), so the hand is the fist that really holds the controller, and the ring sits on
the middle finger's first phalanx, which in a fist lies across the hand with its back to the front: the skull
looks down the aiming line and the shot leaves its eye (the muzzle mark; the flash shell is the eye lighting
up). The charms hang down in front of the ring and little fingers. The model is symmetric about y = 0 and the
palm point lies on that plane, so the left hand wears it the same way.

`palm` (the worn-item point) and `knuckle_gap` put the solved fist's middle finger through the band: with
wrap_deg 0 the palm joint sits at palm + dorsal 2.5 cm, and the middle knuckle `front + knuckle_gap` ahead of
the palm point, where front = the skull face. The bezel, its top lug and the charms stop all four fingers at
the start of their sweep in every hand position the solver tries, so it tucks them all (75 / 95 / 60 degrees)
and does not slide the hand; the tucked middle phalanx then runs through the band (checked in the preview).
"""

EYES = {'green': ([249, 249, 250, 250, 250, 251, 251], ((225, 255, 190), (70, 220, 50))),
        'red': ([246, 246, 247, 247, 247, 248, 248], ((255, 225, 190), (240, 50, 30)))}
PALM = (8, -0.5, 1.5)
HOLD = dict(wrap_deg=0.0, wrist_pitch_deg=0.0, knuckle_gap=-0.044)
DENSITY = 0.004                                   # metres per voxel: the band fits the hand model's finger


def build(m, eye='green'):
    ramp, flash = EYES[eye]
    m.part('voodoo_ring_ring')
    m.part('voodoo_ring_charms')
    m.material(f'voodoo_eye_{eye}', ramp)
    m.paint((-8, -8), (-1, -1), (-1, -1), f'voodoo_eye_{eye}', shade=3)      # unlit at rest, but green or red
    m.mark('grip', x=(-5, 5), y=(-1, 1), z=(-5, 5))
    m.mark('muzzle', x=(-8, -8), y=(-1, -1), z=(-1, -1))
    lo, hi = m.bounds()
    m.option(length_m=DENSITY * (int(hi[0]) - int(lo[0]) + 1), upright=True, palm=PALM, hold=HOLD, flash_colours=flash)
