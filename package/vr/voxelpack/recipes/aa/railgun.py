"""Alien Armageddon: the railgun (family railgun; HUD 5335-5340, pickup voxel 5329_railgunstriker).

A chrome-and-black rail rifle with a faceted steel body, a heavy fore-end, a slab stock and a big black scope
whose blue eyepiece fills the HUD frames. The body is AA's own pickup voxel, which is coarser than Voxel Duke,
resampled to 5/4 of its size; rebuilt by hand with kit primitives: the round scope (bell, tube, rings, turret,
lit blue eyepiece, mounts), the round muzzle with its bore, the pistol grip (wide enough for a hand), the
trigger guard and trigger. Nothing from Voxel Duke.
Since 2026-12-08 build() pastes AA's voxel at FULL resolution with hand-set marks; the resampled body above is
kept as resampled() for reference.
"""

RELEASE = True      # done (2026-12-08): AA's voxel at full resolution, grip, HUD-tile map checked in the model viewer
AAVOX = '5329_railgunstriker'   # built from AA's own voxel (this recipe's build() pastes it): no sprite trace
from importlib.util import spec_from_file_location as _sffl, module_from_spec as _mfs
from pathlib import Path as _P
_s = _sffl('aa_aavox', _P(__file__).with_name('_aavox.py')); A = _mfs(_s); _s.loader.exec_module(A)



def _aa_scaled(m, name, up, down, at=(0, 0, 0), box=None, occ_frac=0.45, note=None):
    """Paste AA's own voxel `name` resampled to up/down of its size (m.aa only offers whole-number
    downsampling): the voxel is filled solid, every cell repeated `up` times, then down^3 blocks become one
    voxel (solid when >= occ_frac full; colour = the block's most common surface colour). AA's editor marker
    colour (magenta) takes its neighbour's colour. Returns the pasted size."""
    from pathlib import Path
    import numpy as np
    from scipy import ndimage
    from kitbash import Piece
    from kvx import fill_solid
    from voxmodel import Shape
    p = Piece(Path(m.aa_root) / 'voxels' / 'AA_voxels', name, box=[tuple(b) for b in box] if box else None)
    c = p.rgb.astype(int)
    bad = p.occ & (c[..., 0] > 180) & (c[..., 1] < 80) & (c[..., 2] > 180)
    good = p.occ & ~bad
    _, ind = ndimage.distance_transform_edt(~good, return_indices=True)
    rgb = p.rgb[tuple(ind)]                               # every cell: the nearest real surface colour
    solid = fill_solid(p.occ)
    for ax in range(3):
        solid, rgb = np.repeat(solid, up, ax), np.repeat(rgb, up, ax)
    pads = [(0, (-n) % down) for n in solid.shape]
    solid, rgb = np.pad(solid, pads), np.pad(rgb, pads + [(0, 0)])
    X, Y, Z = (n // down for n in solid.shape)
    ob = solid.reshape(X, down, Y, down, Z, down).transpose(0, 2, 4, 1, 3, 5).reshape(X, Y, Z, -1)
    cb = rgb.reshape(X, down, Y, down, Z, down, 3).transpose(0, 2, 4, 1, 3, 5, 6).reshape(X, Y, Z, -1, 3)
    occ = ob.mean(-1) >= occ_frac
    key = cb[..., 0].astype(np.int32) * 65536 + cb[..., 1].astype(np.int32) * 256 + cb[..., 2]
    sh = Shape((X, Y, Z))
    sh.occ = occ
    for i, j, k in np.argwhere(occ):
        v, n = np.unique(key[i, j, k][ob[i, j, k]], return_counts=True)
        best = int(v[np.argmax(n)])
        sh.rgb[i, j, k] = (best >> 16, (best >> 8) & 255, best & 255)
    m._paste(sh, at)
    m._log('aa_voxel', file=f'voxels/AA_voxels/{name}.kvx', box=[list(b) for b in box] if box else None, at=list(at),
           ops=[f'resample x{up}/{down} (solid fill, occupancy >= {occ_frac}, majority colour)'], recolour=None, note=note,
           voxels=int(occ.sum()), credit="Alien Armageddon 5.66 (the player's install; never redistributed)")
    return X, Y, Z


C = 5                                                     # the model's centre line (y)


def resampled(m):
    """The previous model: AA's voxel resampled to Voxel Duke density plus kit primitives (kept for reference)."""
    _aa_scaled(m, '5329_railgunstriker', 5, 4)
    # scope: bell, tube, eyepiece with the lit blue lens, rings, turret, two mounts
    m.box((10, 44), (0, 10), (-3, 6), None)
    m.cyl('x', (C, 2), 2.3, (14, 40), 'black')
    m.lathe('x', (C, 2), [(11, 3.3), (13, 3.7), (16, 3.5), (20, 2.3)], 'black')
    m.cyl('x', (C, 2), 3.6, (38, 43), 'black')
    m.cyl('x', (C, 2), 3.6, (38, 38), 'gunmetal', shade=5)
    m.cyl('x', (C, 2), 3.7, (11, 11), 'gunmetal', shade=5)
    m.cyl('x', (C, 2), 2.5, (11, 11), 'navy', shade=2)
    m.cyl('x', (C, 2), 2.8, (43, 43), 'blue', shade=4)
    m.paint((43, 43), (C, C + 1), (0, 1), 'blue', shade=6)               # glint
    m.glow((43, 43), (C - 3, C + 3), (-1, 5))
    for x in (22, 32):
        m.cyl('x', (C, 2), 2.9, (x, x + 1), 'gunmetal')
        m.box((x, x + 1), (C - 1, C + 1), (4, 7), 'gunmetal')
    m.box((26, 28), (C - 1, C + 1), (-1, -1), 'gunmetal')
    m.box((27, 27), (C, C), (-2, -2), 'steel', shade=5)
    m.box((16, 37), (C - 2, C + 2), (6, 6), 'black')                      # rail under the mounts
    # muzzle: a round collar and a bore
    m.box((0, 6), (0, 10), (9, 16), None)
    m.cyl('x', (C, 12.5), 2.9, (0, 7), 'gunmetal')
    m.cyl('x', (C, 12.5), 2.9, (0, 0), 'steel')
    m.cyl('x', (C, 12.5), 1.5, (0, 1), 'black', shade=0)
    m.cyl('x', (C, 12.5), 2.9, (4, 4), 'black', shade=2)
    # trigger guard and trigger
    m.box((45, 58), (0, 10), (19, 24), None)
    m.box((45, 45), (C - 1, C + 1), (19, 23), 'black', shade=3)
    m.box((45, 59), (C - 1, C + 1), (24, 24), 'black', shade=3)
    m.box((53, 54), (C, C), (19, 20), 'steel')
    m.box((54, 54), (C, C), (21, 21), 'steel')
    # pistol grip: raked, 5 wide with rounded edges
    m.box((58, 70), (0, 10), (19, 30), None)
    for i, z in enumerate(range(19, 30)):
        x0 = 58 + (i + 1) // 3
        m.box((x0 + 1, x0 + 6), (C - 2, C + 2), (z, z), 'gunmetal')
        m.box((x0, x0 + 7), (C - 1, C + 1), (z, z), 'gunmetal')
    m.paint((58, 70), (0, 10), (29, 29), 'black', shade=2)
    m.mark('grip', x=(59, 69), y=(C - 2, C + 2), z=(20, 29))
    m.mark('trigger', x=(53, 54), z=(19, 21))
    m.mark('muzzle', x=(0, 2), z=(9, 16))
    m.mark('support', x=(14, 34), z=(17, 23))
    m.option(flash_colours=((240, 250, 255), (70, 120, 255)))


def build(m):
    # AA's own pickup voxel at full resolution (79 x 9 x 23, coarser than the rest: AA's own density): the scope with
    # its blue eyepiece on top, the faceted body, the small pistol grip x 47-51 with the trigger ahead, the slab stock.
    # HUD (weapons_hud.CON displayrailgun, RAILGUNIDLE 5335): 5336-5338 the recoil while firing (the whole gun moves:
    # the hands never move, so the model stays at rest), 5339 the gun brought up to the scope. All at rest. No casing.
    if not A.aavox(m, AAVOX,
                   marks=dict(grip=dict(x=(46, 52), y=(-2, 2), z=(15, 22)), trigger=dict(x=(44, 45), z=(15, 17)),
                              support=dict(x=(12, 30), z=(13, 17)), muzzle=dict(x=(0, 2), z=(7, 13))),
                   grip_axis=(0.3, 1.0), support_hold=dict(kind='cradle'), hud=[(5335, 5339)]):
        raise RuntimeError('railgun: needs the Alien Armageddon install (AA voxel 5329_railgunstriker)')
    m.option(flash_colours=((240, 250, 255), (70, 120, 255)))
