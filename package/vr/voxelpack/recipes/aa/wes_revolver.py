"""Alien Armageddon: Wes's revolver (family wes_revolver; HUD 19684-19688, pickup 19681).

A huge silver hand cannon: a slab barrel (the bore tube on top, a deeper and wider underlug with vent slots, a
keel), the long serrated rib of HUD 19687 along the top, a fat fluted cylinder nine voxels across with the
orange cartridge rims showing at its back, a top strap with the black rear sight block, the recoil shield and
hammer the HUD shows from behind, a trigger guard, and a raked dark walnut grip with a silver butt cap.
All original parts (parts/wes_revolver_*.vox, drawn by parts/src/wes_revolver.py). AA's pickup voxel
19681_Wes_gun (71 long: 0.0049 m per voxel as it is, 0.0097 at half resolution) fits the pack's density at
neither scale, so it was redrawn 48 long after it; none of its voxels are used.
"""

AAVOX = '19681_Wes_gun'   # AA's own pickup voxel (recipes/aa/_aavox.py); by_hand() without the AA install
RELEASE = True      # done (2026-12-08): grip, HUD-tile frames, casing, handle checked in the model viewer (ledger)
from importlib.util import spec_from_file_location as _sffl, module_from_spec as _mfs
from pathlib import Path as _P
_s = _sffl('aa_aavox', _P(__file__).with_name('_aavox.py')); A = _mfs(_s); _s.loader.exec_module(A)



def by_hand(m):
    m.part('wes_revolver_barrel')
    m.part('wes_revolver_frame')
    m.part('wes_revolver_grip')
    m.mark('grip', x=(34, 47), y=(-2, 2), z=(16, 30))
    m.mark('trigger', x=(29, 30), z=(16, 18))
    m.mark('muzzle', x=(0, 2), z=(2, 8))


def build(m):
    # AA's own pickup voxel (71 x 15 x 47): Wes's revolver, the cylinder x 32-50 / z 4-20 in the frame, the wooden
    # grip x 55-70 / z 18-46 behind the trigger guard.
    # HUD (weapons_hud.CON draw_wes_weapons, PISTOL_WEAPON): 19684 idle, 19685 shot (counters 2-3), 19686 the reload
    # begun / ended (10-14, 26-30), 19687 the cylinder out (15-25). Frames: fire_05 the cylinder turned a chamber
    # (19685), fire_06 swung out a little to the left (19686), fire_07 swung out (19687); the hands never move.
    # No casing: a revolver keeps its cases.
    if not A.aavox(m, AAVOX,
                   marks=dict(grip=dict(x=(50, 68), y=(-4, 4), z=(18, 44)), support=None, trigger=dict(x=(39, 42), z=(20, 26)),
                              muzzle=dict(x=(0, 2), z=(2, 12))),
                   grip_axis=(0.6, 1.0),
                   parts=[('cylinder', (32, 50), (-7, 7), (6, 20))],
                   hud=[(19684, 19688)], frames=[(19685, 19685, 5), (19686, 19686, 6), (19687, 19687, 7)],
                   poses={5: {'cylinder': dict(rot=('x', 60.0, (41.0, 0.0, 13.0)))}, 6: {'cylinder': dict(move=(0, 4, 2))},
                          7: {'cylinder': dict(move=(0, 9, 4))}}):
        by_hand(m)
