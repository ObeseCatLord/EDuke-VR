"""Alien Armageddon: the incinerator, Duke's upgraded flame weapon (family incinerator; HUD 7792-7793,
10399, pickup voxel 7791_Incinerator).

A glossy red flame gun: two grey nozzles one over the other, a ribbed red body under a red top fin, a glowing
cream fuel cell with amber bands on each shoulder (the lit thing of the HUD frames), a black hose looping over
the left shoulder, three orange lamps on each flank, a fore-grip block and a pistol grip. The body is AA's own
pickup voxel, which is coarser than Voxel Duke, resampled to 5/4 of its size; rebuilt by hand with kit
primitives: the round nozzles with bores and rings, the lit fuel cells, the hose, the lamps, the trigger guard
and trigger. Nothing from Voxel Duke.
Since 2026-12-08 build() pastes AA's voxel at FULL resolution with hand-set marks; the resampled body above is
kept as resampled() for reference.
"""

RELEASE = True      # done (2026-12-08): AA's voxel at full resolution, grip, HUD-tile map checked in the model viewer
AAVOX = '7791_Incinerator'   # built from AA's own voxel (this recipe's build() pastes it): no sprite trace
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


C = 7.5                                                   # the model's centre line (y)


def resampled(m):
    """The previous model: AA's voxel resampled to Voxel Duke density plus kit primitives (kept for reference)."""
    _aa_scaled(m, '7791_Incinerator', 5, 4)
    m.material('inc_cell', [208, 212, 216, 218, 220, 222, 223])
    m.material('inc_band', [198, 200, 202, 204, 206, 208, 212])
    m.glow_material('inc_cell', 'inc_band')
    # nozzles: two round grey tubes with rings and dark bores
    m.box((0, 9), (0, 15), (5, 20), None)
    m.cyl('x', (C, 9.5), 2.7, (0, 11), 'steel')
    m.cyl('x', (C, 9.5), 3.2, (3, 4), 'gunmetal')
    m.cyl('x', (C, 9.5), 3.2, (7, 8), 'gunmetal')
    m.cyl('x', (C, 9.5), 1.6, (0, 1), 'black', shade=0)
    m.cyl('x', (C, 16.5), 2.2, (0, 11), 'steel')
    m.cyl('x', (C, 16.5), 2.7, (4, 5), 'gunmetal')
    m.cyl('x', (C, 16.5), 1.2, (0, 1), 'black', shade=0)
    m.box((5, 9), (7, 8), (12, 14), 'gunmetal')                           # web between them
    # fuel cells: a glowing cream cylinder with amber bands on each shoulder
    for y in (2.5, 12.5):
        m.box((35, 55), (int(y - 2.5), int(y + 2.5)), (3, 9), None)
        m.cyl('x', (y, 6.5), 2.6, (37, 53), 'inc_cell')
        for x in (40, 44, 48):
            m.cyl('x', (y, 6.5), 2.6, (x, x), 'inc_band', shade=3)
        for x in (36, 54):
            m.cyl('x', (y, 6.5), 2.9, (x, x), 'steel')
    # black hose looping over the left shoulder
    m.line((22, 11, 7), (28, 13, 2), 1.0, 'black')
    m.line((28, 13, 2), (46, 13, 1), 1.0, 'black')
    m.line((46, 13, 1), (57, 11, 5), 1.0, 'black')
    # three orange lamps on each flank, lit
    for x, z in ((57, 10), (59, 12), (61, 14)):
        m.decal('both', (x, z), ['o'], {'o': ['inc_band', 6]})
    m.glow((57, 61), (0, 15), (10, 14))
    # trigger guard and trigger
    m.box((44, 51), (0, 15), (19, 23), None)
    m.box((44, 53), (7, 8), (23, 23), 'black', shade=3)
    m.box((48, 48), (7, 8), (19, 20), 'steel')
    m.box((49, 49), (7, 8), (21, 21), 'steel')
    m.mark('grip', x=(52, 62), y=(5, 10), z=(20, 27))
    m.mark('trigger', x=(48, 49), z=(19, 21))
    m.mark('muzzle', x=(0, 2), y=(4, 11), z=(6, 13))
    m.mark('support', x=(29, 42), z=(19, 24))
    m.option(flash_colours=((255, 245, 190), (255, 110, 20)))


def build(m):
    # AA's own pickup voxel at full resolution (58 x 13 x 22, AA's own coarse density): the red flamer with the
    # yellow tank cells, the ribbed barrel shroud, the small pistol grip x 41-47 under the rear with the trigger ahead,
    # the bar under the middle for the off hand.
    # HUD (Shelly 7792, Duke's upgrade 10399: the gun and hand; 7793-7796 the flame overlays are not the gun): no
    # moving part, all at rest. No casing.
    if not A.aavox(m, AAVOX,
                   marks=dict(grip=dict(x=(41, 47), y=(-2, 2), z=(14, 21)), trigger=dict(x=(39, 40), z=(14, 16)),
                              support=dict(x=(22, 31), z=(14, 17)), muzzle=dict(x=(0, 2), z=(5, 11))),
                   grip_axis=(0.3, 1.0), support_hold=dict(kind='cradle'), hud=[(7792, 7792), (10399, 10399)]):
        raise RuntimeError('incinerator: needs the Alien Armageddon install (AA voxel 7791_Incinerator)')
    m.option(flash_colours=((255, 245, 190), (255, 110, 20)))
