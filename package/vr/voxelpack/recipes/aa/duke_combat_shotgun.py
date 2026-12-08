"""Alien Armageddon: Duke's combat shotgun (HUD 8910-8915, pickup 8909).

A dark bullpup pump shotgun: a fat silver tube along the top of the body under a slotted rail on posts, green
fins and a ring sight at the front, a rear sight block, a ribbed pump, a drum magazine behind the pistol grip
and a glowing green atomic trefoil on each side. All original parts (parts/aa_combat_shotgun_*.vox, drawn by
parts/src/aa_combat_shotgun.py); AA's pickup voxel 8909_Atom_sht was used as reference only (downsampled it
turns to noise next to the stock shotgun), nothing from Voxel Duke.
"""

AAVOX = '8909_Atom_sht'   # AA's own pickup voxel (recipes/aa/_aavox.py); by_hand() without the AA install
RELEASE = True      # done (2026-12-08): grip, HUD-tile frames, casing, handle checked in the model viewer (ledger)
from importlib.util import spec_from_file_location as _sffl, module_from_spec as _mfs
from pathlib import Path as _P
_s = _sffl('aa_aavox', _P(__file__).with_name('_aavox.py')); A = _mfs(_s); _s.loader.exec_module(A)


# The automatic trace (build_recipes.auto_trace_aa) took the shoulder stock / a magazine for the grip: the
# trigger hand's grip (and the off hand's support) set by hand, in the traced sprite's pixels
AUTO_MARKS = dict(grip=dict(x=(48, 58), z=(20, 34)), support=None)

TREFOIL = ['..ggg..',
           '.kkgkk.',
           'gkkgkkg',
           'gggkggg',
           'ggkkkgg',
           '.gkkkg.',
           '..ggg..']


def by_hand(m):
    m.part('aa_combat_shotgun_gun')
    m.part('aa_combat_shotgun_rail', at=(0, 0, 1))        # sunk one voxel into the tube clamps
    m.decal('both', (45, 4), TREFOIL, {'g': ['green', 6], 'k': ['black', 1]})
    m.glow_material('green')
    m.mark('grip', x=(40, 48), y=(-2, 2), z=(12, 22))
    m.mark('trigger', x=(37, 38), z=(12, 13))
    m.mark('muzzle', x=(0, 2), z=(3, 7))
    m.mark('support', x=(14, 32), z=(9, 14))
    m.option(flash_colours=((255, 245, 200), (255, 150, 40)))


def build(m):
    # AA's own pickup voxel (150 x 23 x 47), a bullpup: the raked pistol grip x 80-93 / z 26-46 behind the trigger
    # guard (x 63-80), the drum magazine behind the grip (x 107-131, z 24-41), the barrel shroud forward of it where
    # the off hand cradles it (HUD 8910: the left hand under the fore-end).
    # HUD (weapons_hud.CON EVENT_DRAWWEAPON, Duke's SHOTGUN_WEAPON upgrade): 8910 idle, 8912 shot, 8913 / 8914 / 8915
    # the reload tilt (counters 8-10 and 25-27 / 11-15 and 20-24 / 16-19), 8916-8919 the zoom; 8920-8929 their
    # lit overlays. Frames: fire_05 the drum lowered out (8914), fire_06 the drum gone (8915); the hands never move.
    if not A.aavox(m, AAVOX,
                   marks=dict(grip=dict(x=(81, 93), y=(-4, 4), z=(27, 44)), trigger=dict(x=(72, 76), z=(21, 26)),
                              support=dict(x=(30, 50), y=(-5, 5), z=(14, 20)), muzzle=dict(x=(0, 2), z=(5, 17)),
                              casing=dict(x=(100, 107), y=(-11, -9), z=(10, 16))),
                   grip_axis=(0.3, 1.0), support_hold=dict(kind='cradle'),
                   parts=[('drum', (106, 132), (-11, 11), (25, 46))],
                   hud=[(8910, 8929)],
                   frames=[(8914, 8914, 5), (8915, 8915, 6), (8924, 8924, 5), (8925, 8925, 6)],
                   poses={5: {'drum': dict(move=(0, 0, 8))}, 6: {'drum': dict(hide=True)}}):
        by_hand(m)
