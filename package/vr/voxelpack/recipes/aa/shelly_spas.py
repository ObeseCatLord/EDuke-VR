"""Alien Armageddon: Shelly's SPAS-12 (HUD 7700-7705, pickup 7707).

The stockless SPAS-12 of the HUD frames: a round barrel over a round magazine tube, the long weathered heat
shield with its two rows of oval slots over the barrel, a ribbed pump under it, a slab receiver with the
ejection port on the right and a black pistol grip at the very rear. All original parts (parts/aa_spas_*.vox,
drawn by parts/src/aa_spas.py); AA's pickup voxel 7707_Spas-12 (a 12-voxel slab) was used as reference only;
nothing from Voxel Duke.
"""

AAVOX = '7707_Spas-12'   # AA's own pickup voxel (recipes/aa/_aavox.py); by_hand() without the AA install
RELEASE = True      # done (2026-12-08): grip, HUD-tile frames, casing, handle checked in the model viewer (ledger)
from importlib.util import spec_from_file_location as _sffl, module_from_spec as _mfs
from pathlib import Path as _P
_s = _sffl('aa_aavox', _P(__file__).with_name('_aavox.py')); A = _mfs(_s); _s.loader.exec_module(A)



def by_hand(m):
    m.part('aa_spas_front')
    m.part('aa_spas_receiver')
    m.mark('grip', x=(71, 80), y=(-2, 2), z=(11, 22))
    m.mark('trigger', x=(67, 68), z=(12, 13))
    m.mark('muzzle', x=(0, 2), z=(1, 5))
    m.mark('support', x=(23, 49), z=(6, 11))


def build(m):
    # AA's own pickup voxel (136 x 12 x 34), a pump shotgun with a rear pistol grip: the ribbed pump x 30-75 under the
    # barrel, the receiver behind it, the raked grip at the rear (x 121-135, z 15-33).
    # HUD (weapons_hud.CON draw_shelly_weapons, SHOTGUN_WEAPON): 7700 idle, 7705 / 7706 shot, 7701-7704 the pump
    # worked back and forward (7703 / 7704 at its rearmost) and the shell reload. Frames: fire_07 / 08 / 09 the pump
    # 3 / 6 / 9 voxels back (7701 / 7702 / 7703-7704); the hands never move.
    if not A.aavox(m, AAVOX,
                   marks=dict(grip=dict(x=(122, 135), y=(-4, 4), z=(16, 33)), trigger=dict(x=(112, 115), z=(13, 17)),
                              support=dict(x=(38, 68), y=(-5, 5), z=(8, 14)), muzzle=dict(x=(0, 2), z=(1, 7)),
                              casing=dict(x=(80, 90), y=(-6, -5), z=(3, 8))),
                   grip_axis=(0.45, 1.0), support_hold=dict(kind='cradle'),
                   parts=[('pump', (30, 76), (-6, 6), (7, 15))],
                   hud=[(7700, 7706)], frames=[(7701, 7701, 7), (7702, 7702, 8), (7703, 7704, 9)],
                   poses={7: {'pump': dict(move=(3, 0, 0))}, 8: {'pump': dict(move=(6, 0, 0))}, 9: {'pump': dict(move=(9, 0, 0))}}):
        by_hand(m)
