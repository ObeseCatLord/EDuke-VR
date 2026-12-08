"""Alien Armageddon: the alien blaster (family alien_blaster; HUD 5861-5864, 19955-19956, 20966-20967,
22272-22273; pickup 5860).

A faceted silver alien pistol, fat like the HUD shows it from behind: an octagonal hull with darker plates and
panel seams, a tapered nose with two amber emitters, a hump along the front of the top, the dark sloped panel
between two ridges on the rear deck, amber strips on the flanks, and the black round back cap with the glowing
yellow crescent that faces the shooter in every HUD frame. Underneath, the pickup's knuckle-bow: a strut
sweeping back from the belly and the handle behind it, joined by a foot.
All original parts (parts/alien_blaster_*.vox, drawn by parts/src/alien_blaster.py). AA's pickup voxel
5860_alienpistol (63 long: 0.0045 m per voxel as it is, 0.0089 at half resolution) fits the pack's density at
neither scale, so it was redrawn 42 long after it; none of its voxels are used.
"""

AAVOX = '5860_alienpistol'   # AA's own pickup voxel (recipes/aa/_aavox.py); by_hand() without the AA install
RELEASE = True      # done (2026-12-08): grip, HUD-tile frames, casing, handle checked in the model viewer (ledger)
from importlib.util import spec_from_file_location as _sffl, module_from_spec as _mfs
from pathlib import Path as _P
_s = _sffl('aa_aavox', _P(__file__).with_name('_aavox.py')); A = _mfs(_s); _s.loader.exec_module(A)



def by_hand(m):
    m.part('alien_blaster_body')
    m.part('alien_blaster_grip')
    m.glow((41, 41), (-2, 2), (2, 8))
    m.glow((0, 0), (0, 0), (5, 8))
    m.glow((21, 26), (-3, 3), (4, 4))
    m.mark('grip', x=(33, 41), y=(-2, 2), z=(11, 20))
    m.mark('trigger', x=(30, 31), z=(10, 12))
    m.mark('muzzle', x=(0, 1), z=(4, 9))
    m.option(flash_colours=((255, 240, 170), (250, 170, 40)))


def build(m):
    # AA's own pickup voxel (63 x 8 x 37): the curved handle behind the trigger (x 48-60, z 14-34); the automatic
    # choice took the whole lower loop.
    # HUD (weapons_hud.CON displaylaserpistol): each character's idle / shot tiles light up; nothing moves (`rest`).
    if not A.aavox(m, AAVOX,
                   marks=dict(grip=dict(x=(47, 60), y=(-4, 4), z=(14, 34)), support=None, trigger=dict(x=(37, 41), z=(18, 24)),
                              muzzle=dict(x=(0, 2), z=(2, 14))),
                   grip_axis=(0.35, 1.0)):
        by_hand(m)
