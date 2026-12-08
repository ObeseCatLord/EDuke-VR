"""Alien Armageddon: the commando gun (HUD 17495-17498, pickup 17494).

The alien commander's cannon carried as a gun, as the HUD frames show it from behind: a fat armoured grey
housing with a stepped round nose and a glowing lens, a raised stepped deck along the left of the top, a
recessed panel with two buttons that light green, a window of three cells on the right, a black strap round
the rear with a carrying loop, a mounting block underneath and a black handle where v6 has the hand. AA's
voxel 17494_torpedo is this weapon (its silhouette is pickup tile 17494: stepped nose, block underneath, loop
at the rear top) but it is an open sleeve whose rear, the face the player looks at, is a hole, and it has no
handle; it was used as reference only. All original parts (parts/aa_commgun_*.vox, drawn by
parts/src/aa_commgun.py); nothing from Voxel Duke.
"""

AAVOX = '17494_torpedo'   # AA's own pickup voxel (recipes/aa/_aavox.py); by_hand() without the AA install
RELEASE = True      # done (2026-12-08): grip, HUD-tile frames, casing, handle checked in the model viewer (ledger)
from importlib.util import spec_from_file_location as _sffl, module_from_spec as _mfs
from pathlib import Path as _P
_s = _sffl('aa_aavox', _P(__file__).with_name('_aavox.py')); A = _mfs(_s); _s.loader.exec_module(A)



def by_hand(m):
    m.part('aa_commgun_housing')
    m.part('aa_commgun_carry')
    m.cyl('x', (0, 9), 1.2, (0, 0), 'yellow', shade=6)                    # the lens
    m.cyl('x', (0, 9), 2.0, (0, 0), 'green', shade=5, hollow=1.2)
    m.glow((0, 0), (-2, 2), (7, 11))
    m.glow((25, 30), (-4, -3), (2, 2))
    m.mark('grip', x=(36, 45), y=(-2, 2), z=(16, 25))
    m.mark('trigger', x=(32, 33), z=(16, 17))
    m.mark('muzzle', x=(0, 1), z=(7, 11))
    m.mark('support', x=(15, 28), z=(15, 20))
    m.option(flash_colours=((235, 255, 215), (110, 235, 60)))


def _handle(m):
    # no handle in AA's voxel (HUD 17495-17498 show no hands): a raked pistol grip under the rear of the body
    # (top at x 74 / z 43, 20 voxels = 8.6 cm), coloured like the body's dark lower module
    return A.handle(m, 74, 43, 20, src=((40, 60), (-4, 4), (44, 50)), rake=0.3, hx=4.0, hy=3.5)


def build(m):
    # AA's own pickup voxel (98 x 46 x 51): the bulky alien body, the lens at the front, a lower module under the
    # fore-body (x 32-68, z 41-50) where the off hand cradles it; a pistol grip is added under the rear (_handle).
    # HUD (weapons_hud.CON displaycommgun): 17495 idle, 17496-17498 the green charge glowing up and down: a light,
    # nothing moves, so every tile is `rest`. No casing (energy).
    if not A.aavox(m, AAVOX, after=_handle,
                   marks=dict(support=dict(x=(36, 56), y=(-8, 8), z=(44, 50)), muzzle=dict(x=(0, 2), z=(15, 35))),
                   grip_axis=(0.3, 1.0), support_hold=dict(kind='cradle'),
                   hud=[(17495, 17498)]):
        by_hand(m)
