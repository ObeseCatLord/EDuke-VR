"""Alien Armageddon: the blade launcher, the Ripsaw (HUD 19925-19930, pickup 19931).

A two-pronged fork that throws saw blades: two round warm-steel prongs with dark slotted top rails closing in
toward a dark swollen engine (the pickup's top view), the saw blade lying flat between them on its spindle
with the flat bright knob on top (HUD 19927-19929; the blade tile is 19930), a carrier arm with an orange lamp,
steel ribs and a round dial on the engine, a cocking lever at the rear and a pistol grip underneath.
AA's pickup voxel (19931_ripsaw) is the flat top view extruded, 102 long, with no grip and no blade; it was
only looked at. All original parts (parts/blade_launcher_*.vox, drawn by parts/src/blade_launcher.py);
nothing from AA's voxel or Voxel Duke.
"""

AAVOX = '19931_ripsaw'   # AA's own pickup voxel (recipes/aa/_aavox.py); by_hand() without the AA install
RELEASE = True      # done (2026-12-08): grip, HUD-tile frames, casing, handle checked in the model viewer (ledger)
from importlib.util import spec_from_file_location as _sffl, module_from_spec as _mfs
from pathlib import Path as _P
_s = _sffl('aa_aavox', _P(__file__).with_name('_aavox.py')); A = _mfs(_s); _s.loader.exec_module(A)



def by_hand(m):
    m.part('blade_launcher_engine')
    m.part('blade_launcher_fork')
    m.part('blade_launcher_blade')
    m.part('blade_launcher_grip')
    m.mark('grip', x=(47, 55), y=(-2, 2), z=(10, 19))
    m.mark('trigger', x=(44, 45), z=(8, 10))
    m.mark('muzzle', x=(2, 6), y=(-6, 6), z=(-1, -1))
    m.mark('support', x=(24, 34), y=(-2, 2), z=(3, 5))
    m.option(flash_colours=((255, 240, 200), (255, 140, 40)))


def _handle(m):
    # no handle in AA's voxel (a flat body seen from above, HUD 19925 shows no hands): a raked pistol grip under the
    # rear of the body (x 78-88, 14 voxels = 8.5 cm), coloured like the body's dark underside
    return A.handle(m, 78, 19, 14, src=((60, 70), (-3, 3), (15, 19)), rake=0.3, hx=3.0, hy=2.5)


def build(m):
    # AA's own pickup voxel (102 x 44 x 20): the saw disc lies in the fork at the front (x 4-36, z 12-16), the body
    # and its drum behind (x 45-100); a pistol grip is added under the rear (_handle).
    # HUD (weapons_hud.CON, Wes's FREEZE_WEAPON): 19920-19924 idle, the loaded disc spinning (a fifth of a turn of
    # its teeth a tile), 19925 the disc gone (shot), 19926 a new disc rising, 19927-19929 back in place. Frames:
    # fire_05..08 the disc turned 14.4 / 28.8 / 43.2 / 57.6 degrees (19921-19924), fire_09 the disc hidden (19925,
    # 19926); the hands never move. No casing.
    spin = lambda d: {'saw': dict(rot=('z', d, (20.0, 0.0, 14.0)))}
    if not A.aavox(m, AAVOX, after=_handle,
                   marks=dict(support=None, muzzle=dict(x=(0, 2), z=(8, 16))),
                   grip_axis=(0.3, 1.0),
                   parts=[('saw', (4, 36), (-13, 13), (12, 16))],
                   hud=[(19920, 19929)],
                   frames=[(19921, 19921, 5), (19922, 19922, 6), (19923, 19923, 7), (19924, 19924, 8), (19925, 19926, 9)],
                   poses={5: spin(14.4), 6: spin(28.8), 7: spin(43.2), 8: spin(57.6), 9: {'saw': dict(hide=True)}}):
        by_hand(m)
