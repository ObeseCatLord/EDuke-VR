"""Alien Armageddon Mando's slugthrower (HUD 20692-20697, pickup 20690).

A chunky blue-and-steel repeater: an octagonal steel shroud whose rear half is blue with two pale bands, a
dark ribbed rail under it, round pivot knobs on the flanks, a railed receiver with blue side panels, the big
reflex sight of the HUD frames (steel housing, thin arched hood round an open window), a trigger in a ring
guard with its lit blue dot, a ribbed grip and a thumbhole stock with a steel cheek piece.
All original parts (parts/mando_slugthrower_*.vox, drawn by parts/src/mando_slugthrower.py) at Voxel Duke
density: AA's own pickup voxel (mando_chaingun) is twice as fine and loses its shapes when halved, so it was
only looked at for the proportions. Nothing from AA's voxels or Voxel Duke is in the model.
"""

AAVOX = 'mando_chaingun'   # AA's own pickup voxel (recipes/aa/_aavox.py); by_hand() without the AA install
RELEASE = True      # done (2026-12-08): grip, HUD-tile frames, casing, handle checked in the model viewer (ledger)
from importlib.util import spec_from_file_location as _sffl, module_from_spec as _mfs
from pathlib import Path as _P
_s = _sffl('aa_aavox', _P(__file__).with_name('_aavox.py')); A = _mfs(_s); _s.loader.exec_module(A)



def by_hand(m):
    m.part('mando_slugthrower_shroud')
    m.part('mando_slugthrower_body')
    m.part('mando_slugthrower_sight')
    m.part('mando_slugthrower_stock')
    m.material('lit', [92, 95, 65, 67, 69, 71, 73])
    m.box((38, 38), (0, 0), (15, 16), 'lit', shade=5)                 # the trigger: AA's lit blue dot
    m.glow_material('lit')
    m.mark('grip', x=(41, 47), y=(-2, 2), z=(15, 22))
    m.mark('trigger', x=(38, 38), z=(15, 16))
    m.mark('muzzle', x=(0, 1), y=(-2, 2), z=(6, 10))
    m.mark('support', x=(5, 17), y=(-3, 3), z=(11, 14))
    m.option(flash_colours=((255, 250, 220), (250, 190, 70)))


def build(m):
    # AA's own pickup voxel (111 x 12 x 45): pistol grip x 82-90 / z 33-44, the long fore-body the off hand holds.
    # HUD (weapons_hud.CON draw_mando_weapons, CHAINGUN_WEAPON): 20692 idle, 20693 shot, 20694 / 20695 the reload
    # tilt (the gun turns, nothing on it moves), 20696-20699 the scope: every tile `rest`.
    if not A.aavox(m, AAVOX,
                   marks=dict(grip=dict(x=(82, 90), y=(-4, 4), z=(31, 44)), trigger=dict(x=(77, 80), z=(30, 34)),
                              support=dict(x=(30, 60), y=(-5, 5), z=(26, 33)), muzzle=dict(x=(0, 2), z=(15, 25)),
                              casing=dict(x=(60, 70), y=(-6, -5), z=(12, 18))),
                   grip_axis=(0.25, 1.0), support_hold=dict(kind='cradle'), hud=[(20692, 20699)]):
        by_hand(m)
