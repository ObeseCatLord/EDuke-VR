"""Alien Armageddon Chronolator (family chronolator; HUD 22246 / 22247, pickup 22245).

Deanova's time rifle: the barrel is a shaft of dark drums inside an open blue cage (light-blue rails and cross
bars on top, windowed side walls), and four square orange frames stand round the cage, leaning back, as the HUD
frames show them from behind. Behind it an orange receiver with a faceted ribbed roof and the blue rail running
on along both flanks, a lower frame with a slung bar under the fore-end, a black ribbed raked magazine, and a
raked grip closed into a skeleton stock by a strut from the butt (the pickup's side view). All original parts
(parts/chronolator_*.vox, drawn by parts/src/chronolator.py); nothing from Voxel Duke or AA's voxels. That is
by_hand(), used without the AA install; with it the model is AA's pickup sprite traced (AA has no voxel for it).
"""

RELEASE = True      # done (2026-12-08): pickup traced with hand-set sections, grip, HUD tiles (model viewer)
AATRACE = 22245      # AA's pickup sprite (no AA voxel exists): traced by build() with hand-set sections
from importlib.util import spec_from_file_location as _sffl, module_from_spec as _mfs
from pathlib import Path as _P
_s = _sffl('aa_aavox', _P(__file__).with_name('_aavox.py')); A = _mfs(_s); _s.loader.exec_module(A)


def by_hand(m):
    m.part('chronolator_frames')
    m.part('chronolator_cage')
    m.part('chronolator_receiver')
    m.part('chronolator_frame')
    m.part('chronolator_stock')
    m.mark('grip', x=(65, 74), y=(-2, 2), z=(15, 25))
    m.mark('trigger', x=(61, 62), z=(16, 18))
    m.mark('muzzle', x=(0, 2), y=(-4, 4), z=(1, 8))
    m.mark('support', x=(22, 38), z=(9, 15))
    m.option(flash_colours=((215, 230, 255), (70, 110, 255)))


def build(m):
    # Pickup 22245 (121 x 39, muzzle left) traced: the open blue cage (x 0-85, rows 0-10) a wide box, its orange
    # frames lean through it; the brown fore-end frame under it (rows 11-28) narrower; the black ribbed magazine
    # (x 60-90, rows 25-38) thin; the receiver (x 86-121, rows 0-19) a chamfered box; the raked grip and the strut
    # to the butt (rows 20-38) round. Inside the outline (the side stays the sprite): the cage's top is open between
    # its rails, the drums show through.
    # HUD (draw_dea_weapons): 22246 idle, 22247 firing (the frames glow): no moving part, both at rest. No casing.
    if not A.trace(m, AATRACE, [
            dict(x=(60, 90), z=(25, 38), section='box', half=2.5, chamfer=1),
            dict(x=(0, 85), z=(0, 10), section='box', half=7.0, chamfer=2),
            dict(x=(0, 85), z=(11, 28), section='box', half=4.0, chamfer=1),
            dict(x=(86, 121), z=(0, 19), section='box', half=5.5, chamfer=2),
            dict(x=(86, 121), z=(20, 38), section='round', half=3.0)]):
        return by_hand(m)
    m.carve_inside((4, 80), (-5, 5), (0, 1))                 # the cage open on top between its side rails
    m.mark('grip', x=(97, 108), y=(-3, 3), z=(22, 35))
    m.mark('trigger', x=(92, 94), z=(20, 23))
    m.mark('support', x=(30, 55), z=(22, 28))
    m.mark('muzzle', x=(0, 2), z=(0, 10))
    m.option(grip_axis=(0.5, 1.0), support_hold=dict(kind='cradle'), flash_colours=((215, 230, 255), (70, 110, 255)))
    A.animate(m, hud=[(22246, 22247)])
