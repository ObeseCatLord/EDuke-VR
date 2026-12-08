"""Alien Armageddon: Mando's wrist blaster (family mando_wrist; HUD 20649-20650; AA voxel mando_glove).

A worn item: a deep blue armoured sleeve on the forearm (black ribbed cuff at the wrist, three plate ridges,
a round boss on the outer flank, the hollow elbow end) with the hood of the HUD frames over its front half:
a plate lying on the sleeve at its back edge and rising to the front and to the outer side, overhanging the
wrist, closed on the inner side, and under it the launcher: a dark block with the red lens facing out, a grey
mount and two copper prongs. The hand is not modelled; it sits ahead of the cuff (`palm`), the forearm inside.
All original parts (parts/mando_wrist_*.vox, drawn by parts/src/mando_wrist.py). AA's glove voxel
(mando_glove, a bare sleeve with a fist; 0.005 m per voxel cropped, 0.010 at half resolution) was only the
reference for the sleeve's size; none of its voxels are used. The sleeve is 36 voxels for 0.26 m (0.0072 m per
voxel, the pistols' density; length_m 0.31 includes the hood's overhang).
Since 2026-12-08 the sleeve is AA's own voxel (mando_glove without its fist) resampled 2:3 to the hood's density;
the drawn sleeve is by_hand(), used without the AA install.
"""

RELEASE = True      # done (2026-12-08): AA's sleeve voxel (2:3) + the drawn hood, worn, HUD tiles mapped
AAVOX = 'mando_glove'   # built from AA's own voxel (the sleeve): no sprite trace
from importlib.util import spec_from_file_location as _sffl, module_from_spec as _mfs
from pathlib import Path as _P
_s = _sffl('aa_aavox', _P(__file__).with_name('_aavox.py')); A = _mfs(_s); _s.loader.exec_module(A)
def by_hand(m):
    m.part('mando_wrist_sleeve')
    m.part('mando_wrist_shroud')
    m.glow((3, 3), (-7, -7), (-9, -5))
    m.mark('grip', x=(0, 3), z=(-6, 6))
    m.mark('muzzle', x=(-7, 3), y=(-8, -4), z=(-14, -5))
    m.option(palm=(-7, 0, 0), grip_axis=(0.0, 1.0), length_m=0.31)
    m.option(hold_note='worn on the hand / forearm, not held by a grip')


def build(m):
    # AA's own voxel mando_glove (67 x 24 x 27: a blue armoured sleeve, x 13-66, with a fist at x 0-12) without the
    # fist (the VR hand is the fist), resampled 2:3 to the hood part's density (36 x 16 x 18), in the drawn sleeve's
    # place; the hood with the launcher (original part, as HUD 20647-20650 show it: AA has no voxel of it) over its
    # front. HUD 20647-20650 (the lens lit while firing): all at rest. No grip: worn (palm ahead of the cuff).
    if not A.paste_scaled(m, 'mando_glove', 2, 3, at=(0, -8, -9), box=[(13, 66), (0, 23), (0, 26)], note='the sleeve, without the fist'):
        return by_hand(m)
    m.part('mando_wrist_shroud')
    m.glow((3, 3), (-7, -7), (-9, -5))
    m.mark('grip', x=(0, 3), z=(-6, 6))
    m.mark('muzzle', x=(-7, 3), y=(-8, -4), z=(-14, -5))
    m.option(palm=(-7, 0, 0), grip_axis=(0.0, 1.0), length_m=0.31)
    m.option(hold_note='worn on the hand / forearm, not held by a grip')
    A.animate(m, hud=[(20647, 20650)])
