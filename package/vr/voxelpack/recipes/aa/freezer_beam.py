"""Alien Armageddon: the freezer beam, Duke's upgraded freezethrower (family freezer_beam; HUD 10395-10397,
pickup voxel 8956_freezer_upgrade).

A fat yellow-orange barrel body with a lit blue coolant tube along its top, blue coolant pipes slanting down
both flanks, a blue gauge ball on each side, a ringed emitter with three prongs at the front, and on top of
the rear the black carrying bar with red end caps and two hoses that fills the HUD frames. The body is AA's own
pickup voxel resampled to 2/3 of its size (Voxel Duke density); rebuilt by hand with kit primitives: the lit
coolant tube, pipes and gauge balls, the lit emitter rings, the carrying bar with its caps and hoses. AA's
voxel has no handle at all, so a pistol grip, trigger guard and trigger are added under the tail (the rear
pods are cut short to make room for the hand). Nothing from Voxel Duke.
Since 2026-12-08 build() pastes AA's voxel at FULL resolution with hand-set marks; the resampled body above is
kept as resampled() for reference.
"""

RELEASE = True      # done (2026-12-08): AA's voxel at full resolution, grip, HUD-tile map checked in the model viewer
AAVOX = '8956_freezer_upgrade'   # built from AA's own voxel (this recipe's build() pastes it): no sprite trace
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


C = 10                                                    # the model's centre line (y)


def resampled(m):
    """The previous model: AA's voxel resampled to Voxel Duke density plus kit primitives (kept for reference)."""
    _aa_scaled(m, '8956_freezer_upgrade', 2, 3)
    m.material('frz_lit', [86, 89, 92, 95, 65, 68, 71])
    m.material('frz_ice', [64, 66, 68, 70, 73, 76, 79])
    m.glow_material('frz_lit', 'frz_ice')
    # coolant tube along the top: a round glass tube with a highlight, in a dark cradle
    m.box((20, 38), (C - 2, C + 2), (2, 4), None)
    m.box((20, 38), (C - 2, C + 2), (5, 5), 'black', shade=2)
    m.cyl('x', (C, 4), 2.2, (21, 37), 'frz_lit')
    m.paint((22, 36), (C + 1, C + 1), (2, 2), 'frz_ice', shade=6)
    for x in (20, 38):
        m.cyl('x', (C, 4), 2.6, (x, x), 'steel')
    # coolant pipes: three slanting down each flank
    m.box((19, 42), (0, 2), (7, 21), None)
    m.box((19, 42), (18, 21), (7, 21), None)
    for y in (2.5, 17.5):
        for k in range(3):
            m.line((21 + 6 * k, y, 9), (29 + 6 * k, y, 19), 0.85, 'frz_ice')
        m.line((20, y, 8), (35, y, 8), 1.0, 'steel')                      # manifold the pipes hang from
    # gauge ball on each flank
    for y in (2.5, 17.5):
        m.ellipsoid((47, y, 12), (3.0, 2.2, 3.0), 'steel')
        m.ellipsoid((47, y + (-0.8 if y < C else 0.8), 12), (2.0, 1.6, 2.0), 'frz_lit')
    # emitter: a lit ring on the front disc, a lit nozzle ring, a dark bore
    m.cyl('x', (C, 10.5), 8.6, (6, 6), 'frz_ice', hollow=7.2, shade=4)
    m.cyl('x', (C, 10.5), 3.6, (3, 6), 'steel')
    m.cyl('x', (C, 10.5), 3.6, (3, 3), 'frz_ice', hollow=2.2, shade=5)
    m.cyl('x', (C, 10.5), 2.2, (3, 4), 'black', shade=0)
    # carrying bar on top of the rear: black, red end caps (lit), two hoses down the left flank
    m.box((43, 61), (C - 3, C + 3), (-2, 2), None)
    m.cyl('x', (C, 0.5), 2.4, (45, 59), 'black')
    for x in (47, 57):
        m.cyl('x', (C, 0.5), 2.8, (x, x + 1), 'gunmetal')
    for x in (44, 60):
        m.cyl('x', (C, 0.5), 2.0, (x, x), 'red', shade=5)
        m.glow((x, x), (C - 2, C + 2), (-2, 3))
    for x in (49, 55):
        m.box((x, x + 1), (C - 1, C + 1), (3, 4), 'gunmetal')             # posts
        m.line((x, C + 2, 2), (x, C + 6, 4), 0.9, 'black')
        m.line((x, C + 6, 4), (x, C + 7, 9), 0.9, 'black')
    # pistol grip, trigger guard and trigger under the tail (the rear pods cut short)
    m.box((58, 77), (0, 21), (12, 30), None)
    m.box((58, 70), (C - 2, C + 2), (11, 12), 'black')
    m.box((58, 58), (C - 1, C + 1), (13, 17), 'black', shade=3)
    m.box((58, 66), (C - 1, C + 1), (17, 17), 'black', shade=3)
    m.box((62, 63), (C, C), (13, 14), 'steel')
    m.box((63, 63), (C, C), (15, 15), 'steel')
    for i, z in enumerate(range(13, 25)):
        x0 = 64 + (i + 1) // 3
        m.box((x0 + 1, x0 + 6), (C - 2, C + 2), (z, z), 'black')
        m.box((x0, x0 + 7), (C - 1, C + 1), (z, z), 'black')
    for z in (16, 18, 20, 22):
        m.paint((64, 76), (C - 2, C + 2), (z, z), 'gunmetal', shade=4, only='black')
    m.mark('grip', x=(65, 75), y=(C - 2, C + 2), z=(14, 24))
    m.mark('trigger', x=(62, 63), z=(13, 15))
    m.mark('muzzle', x=(0, 4), y=(C - 4, C + 4), z=(6, 15))
    m.mark('support', x=(46, 58), y=(C - 2, C + 2), z=(-2, 3))
    m.option(flash_colours=((235, 250, 255), (90, 160, 255)))


def build(m):
    # AA's own pickup voxel at full resolution (117 x 32 x 33): the frost emitter with its blue coils, the orange and
    # yellow hull, the blue gauge, the dark machinery under the rear. It has no pistol grip (the HUD's hand holds the
    # rear underside), so a raked handle coloured like that dark machinery is added under the rear (queue item 4,
    # _aavox.handle) for the fist to close on; the off hand under the hull's middle.
    # HUD (FREEZE_WEAPON upgrade, 10395 idle, 10396 firing): no moving part, both at rest. No casing.
    def grip(m):
        return A.handle(m, 84, 26, 15, ((84, 94), (-4, 4), (24, 30)), rake=0.3)
    if not A.aavox(m, AAVOX, after=grip,
                   marks=dict(support=dict(x=(40, 62), z=(27, 31)), muzzle=dict(x=(0, 3), z=(8, 22))),
                   grip_axis=(0.3, 1.0), support_hold=dict(kind='cradle'), hud=[(10395, 10396)]):
        raise RuntimeError('freezer_beam: needs the Alien Armageddon install (AA voxel 8956_freezer_upgrade)')
    m.option(flash_colours=((235, 250, 255), (90, 160, 255)))
