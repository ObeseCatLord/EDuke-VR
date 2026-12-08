"""Alien Armageddon: the rolly turret (HUD 7725-7730 and 7776, pickup 7727).

A grey keg held in the palm and thrown: two blunt grooved cones, a tan collar each side of the middle, and a
band of chevrons round the middle that is lit blue-white on top (fullbright) between two blue trim lines; an
olive lens sits in each end cap (HUD 7728-7730). AA's pickup voxel (7727_turret) is a perforated shell 84
voxels long that does not survive the downsample to Voxel Duke density, so the shape is lathed again from kit
primitives at half its resolution: all original (parts/rolly_turret_shell.vox, drawn by
parts/src/rolly_turret.py); nothing from AA's voxel or Voxel Duke.
With the AA install (since 2026-12-08) the model is AA's own pickup voxel at full resolution; the lathed shell is
by_hand(), used without it.
"""

RELEASE = True      # done (2026-12-08): AA's voxel at full resolution, held by the rear cone (HUD 7725)
AAVOX = '7727_turret'   # AA's own pickup voxel (recipes/aa/_aavox.py); by_hand() without the AA install
from importlib.util import spec_from_file_location as _sffl, module_from_spec as _mfs
from pathlib import Path as _P
_s = _sffl('aa_aavox', _P(__file__).with_name('_aavox.py')); A = _mfs(_s); _s.loader.exec_module(A)



def by_hand(m):
    m.part('rolly_turret_shell')
    m.glow_material('white', 'lblue')
    m.mark('grip', x=(17, 24))
    m.option(flash=False)


def build(m):
    # AA's own pickup voxel at full resolution (84 x 57 x 57): the grey keg of two grooved cones, the tan collars, the
    # chevron band round the middle, the olive lens in each end cap. HUD 7725 shows it held in the gloved fist by its
    # rear cone, the keg pointing ahead: the fist closes round the rear cone (x 66-80); thrown, no off hand.
    # HUD: 7725 (Shelly) and 7776 held; 7726 the empty hand after the throw is not the turret. No moving part.
    if not A.aavox(m, AAVOX,
                   marks=dict(grip=dict(x=(66, 80), y=(-12, 12), z=(16, 40)), support=None, muzzle=dict(x=(0, 2))),
                   grip_axis=(0.0, 1.0), hud=[(7725, 7725), (7776, 7776)]):
        return by_hand(m)
    m.option(flash=False)
