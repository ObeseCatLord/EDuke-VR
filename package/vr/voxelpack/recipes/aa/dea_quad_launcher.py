"""Alien Armageddon DEA quad launcher (HUD 21989-21994, pickup 21987; AA voxel 21987_dea_rpg as the measure).

Alien hardware: four steel barrels in a square round a dark core, each with a flared open mouth, a dark window
panel and a round hole (the two left ones fill the HUD frames), blue trim between them and the pickup's green
lights (lit); a blue chrome body with the hood and the plate with two dark buttons of the HUD frames, tapering
into a ribbed tail; a dark raked grip with a foot (the thin strut AA's voxel runs from the grip to the tail is left out: it
would pass through the wrist), and the blue strut and dark skid under the front. All original parts (parts/dea_quad_launcher_*.vox, drawn by parts/src/dea_quad_launcher.py); nothing
pasted from AA's voxel or Voxel Duke.
"""

AAVOX = '21987_dea_rpg'   # AA's own pickup voxel (recipes/aa/_aavox.py); by_hand() without the AA install
from importlib.util import spec_from_file_location as _sffl, module_from_spec as _mfs
from pathlib import Path as _P
_s = _sffl('aa_aavox', _P(__file__).with_name('_aavox.py')); A = _mfs(_s); _s.loader.exec_module(A)



def by_hand(m):
    m.part('dea_quad_launcher_barrels')
    m.part('dea_quad_launcher_body')
    m.part('dea_quad_launcher_grip')
    m.glow_material('led_green')
    m.mark('grip', x=(50, 58), y=(-2, 2), z=(13, 21))
    m.mark('trigger', x=(47, 48), z=(13, 15))
    m.mark('muzzle', x=(0, 2), z=(1, 15))
    m.mark('support', x=(24, 40), z=(15, 20))
    m.option(flash_colours=((235, 245, 255), (90, 130, 255)))


def build(m):
    if not A.aavox(m, AAVOX):
        by_hand(m)
