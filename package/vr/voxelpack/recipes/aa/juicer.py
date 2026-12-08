"""Alien Armageddon juicer (family juicer; HUD 17656-17659, pickup 17660), the sprayer every character carries.

As the HUD frames show it from behind: a fat black pressure can with two blue bands and a chrome-rimmed steel
lid toward the player, riding high on the right, its white neck, blue valve ball and spray head in front; lower
and to the left a chrome pump tube with a collar, a frosted bulb at its mouth and the brown knob toward the
player, a silver lever hanging behind; both saddled on a small dark pistol frame with chrome strakes, lit blue
strips and a raked rubber grip. All original parts (parts/juicer_*.vox, drawn by parts/src/juicer.py); AA's
spray-can voxel (17660) was only looked at, nothing is taken from it or from Voxel Duke.
Since 2026-12-08 the can is AA's own pickup voxel (17660_spray, the juicer's pickup) laid along the bore and
resampled 3:5 to the frame's density; the drawn can is by_hand(), used without the AA install.
"""

RELEASE = True      # done (2026-12-08): AA's can voxel (3:5) on the drawn frame, HUD tiles mapped
AAVOX = '17660_spray'   # built from AA's own voxel (the can): no sprite trace
from importlib.util import spec_from_file_location as _sffl, module_from_spec as _mfs
from pathlib import Path as _P
_s = _sffl('aa_aavox', _P(__file__).with_name('_aavox.py')); A = _mfs(_s); _s.loader.exec_module(A)
def by_hand(m):
    m.part('juicer_frame')
    m.part('juicer_tube')
    m.part('juicer_can')
    m.glow_material('juicer_glow')
    m.mark('grip', x=(42, 55), y=(-2, 2), z=(14, 26))
    m.mark('trigger', x=(38, 39), z=(13, 16))
    m.mark('muzzle', x=(2, 5), y=(1, 5), z=(-2, 4))
    m.mark('support', x=(14, 30), z=(5, 12))
    m.option(flash_colours=((235, 245, 255), (120, 170, 235)))


def build(m):
    # The pistol frame and the pump tube (original parts, after the HUD frames: AA's pickup is the can alone) and AA's
    # own can voxel (17660_spray, 25 x 25 x 40 upright, nozzle on top) laid along the bore with the nozzle forward
    # and resampled 3:5 (24 x 15 x 15), its lid toward the player in the drawn can's place.
    # HUD: Duke 17656-17659, Wes 19675 / 19676, Mando 20968 / 20969, Dea 22274 / 22275 (spraying lights the tube):
    # no moving part, all at rest. No casing.
    m.part('juicer_frame')
    m.part('juicer_tube')
    if not A.paste_scaled(m, '17660_spray', 3, 5, at=(23, -9, -16), orient='zyx', note='the can (the juicer pickup)'):
        m.part('juicer_can')
    m.glow_material('juicer_glow')
    m.mark('grip', x=(42, 55), y=(-2, 2), z=(14, 26))
    m.mark('trigger', x=(38, 39), z=(13, 16))
    m.mark('muzzle', x=(2, 5), y=(1, 5), z=(-2, 4))
    m.mark('support', x=(14, 30), z=(5, 12))
    m.option(flash_colours=((235, 245, 255), (120, 170, 235)))
    A.animate(m, hud=[(17656, 17659), (19675, 19676), (20968, 20969), (22274, 22275)])
