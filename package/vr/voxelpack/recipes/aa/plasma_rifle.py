"""Alien Armageddon: Duke's plasma rifle (family plasma_rifle; HUD 10420-10422, pickup voxel 10423_plasma_rifle).

A dark bullpup energy rifle: a round pale barrel, a thin emitter rod with an orange tip under it, a dark
front block with four vent holes and an oval slot, two red status bars on the side, two pale slabs on top
(the HUD frames are mostly those slabs seen from behind) with a two-hole sight block between them, a pistol
grip in the middle and the tall power pack behind it. The body is AA's own pickup voxel resampled to 3/5 of
its size (Voxel Duke density); rebuilt by hand with kit primitives: the round barrel and emitter rod, the top
slabs, vent holes, the lit red bars, the pistol grip (wide enough for a hand), trigger and its opening.
Nothing from Voxel Duke.
Since 2026-12-08 build() pastes AA's voxel at FULL resolution with hand-set marks; the resampled body above is
kept as resampled() for reference.
"""

RELEASE = True      # done (2026-12-08): AA's voxel at full resolution, grip, HUD-tile map checked in the model viewer
AAVOX = '10423_plasma_rifle'   # built from AA's own voxel (this recipe's build() pastes it): no sprite trace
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


def resampled(m):
    """The previous model: AA's voxel resampled to Voxel Duke density plus kit primitives (kept for reference)."""
    _aa_scaled(m, '10423_plasma_rifle', 3, 5)
    # barrel: a round pale tube with a darker collar and a bore
    m.box((0, 23), (0, 6), (0, 8), None)
    m.cyl('x', (3, 4), 2.6, (5, 24), 'silver')
    m.cyl('x', (3, 4), 2.6, (4, 4), 'white')
    m.cyl('x', (3, 4), 1.3, (4, 4), 'black', shade=0)
    m.cyl('x', (3, 4), 3.0, (21, 23), 'gunmetal')
    # emitter rod under it, orange tip (lit)
    m.box((0, 16), (0, 6), (12, 16), None)
    m.cyl('x', (3, 14), 1.5, (1, 18), 'steel')
    m.cyl('x', (3, 14), 1.5, (0, 0), 'orange', shade=4)
    m.glow((0, 0), (0, 6), (12, 16))
    # the two pale slabs on top, bevelled, and the sight block between them
    for x0, x1, z0 in ((48, 67, 0), (72, 84, -1)):
        m.box((x0, x1), (1, 5), (z0, z0 + 2), 'silver')
        m.box((x0, x1), (2, 4), (z0, z0), 'white')
        m.box((x0, x1), (1, 1), (z0, z0), None)
        m.box((x0, x1), (5, 5), (z0, z0), None)
    m.box((68, 71), (1, 5), (-1, 2), 'gunmetal')
    m.box((69, 69), (3, 3), (-1, -1), 'black', shade=0)
    m.box((71, 71), (3, 3), (-1, -1), 'black', shade=0)
    # front block: raised rail, four vent holes, an oval slot on each side
    m.box((25, 46), (1, 5), (0, 1), 'gunmetal')
    m.box((34, 46), (2, 4), (-1, -1), 'gunmetal')
    for x in (26, 28, 30, 32):
        m.box((x, x), (3, 3), (0, 0), 'black', shade=0)
    m.decal('both', (28, 4), ['.ss.', 's..s', 's..s', 's..s', '.ss.'], {'s': ['steel', 4]})
    # two red status bars on each side, lit
    m.paint((42, 47), (0, 6), (6, 10), 'black', shade=2)
    for x in (43, 45):
        m.paint((x, x), (0, 6), (6, 9), 'red', shade=5)
        m.glow((x, x), (0, 6), (6, 9))
    # trigger opening and trigger
    m.box((46, 51), (0, 6), (12, 14), None)
    m.box((45, 52), (2, 4), (15, 16), 'gunmetal')
    m.box((50, 50), (3, 3), (12, 14), 'steel')
    # pistol grip: raked, 5 wide with rounded edges
    m.box((52, 62), (0, 6), (17, 28), None)
    for i, z in enumerate(range(15, 28)):
        x0 = 52 + i // 3
        m.box((x0 + 1, x0 + 6), (1, 5), (z, z), 'gunmetal')
        m.box((x0, x0 + 7), (2, 4), (z, z), 'gunmetal')
    for z in range(19, 27, 2):
        m.paint((54, 62), (1, 5), (z, z), 'black', shade=3, only='gunmetal')
    m.mark('grip', x=(52, 63), y=(1, 5), z=(17, 27))
    m.mark('trigger', x=(50, 50), z=(12, 14))
    m.mark('muzzle', x=(4, 6), z=(1, 7))
    m.mark('support', x=(20, 40), z=(12, 17))
    m.option(flash_colours=((255, 235, 255), (230, 40, 230)))


def build(m):
    # AA's own pickup voxel at full resolution (142 x 12 x 58), a bullpup: the upper barrel (the muzzle, x 6-9) over a
    # lower tube, the receiver, the raked ribbed pistol grip x 89-101 with its trigger ahead (the pickup sprite's
    # front hanging part), the tall butt block behind (a stock, not a grip); the off hand under the fore-end.
    # HUD (displayplasmagun, PLASMAHUD 10420): 10420 idle, 10421 the lamp lit, 10422 firing (+2 while weaponcount < 5):
    # no moving part, all at rest. No casing (plasma).
    if not A.aavox(m, AAVOX,
                   marks=dict(grip=dict(x=(89, 101), y=(-3, 3), z=(30, 45)), trigger=dict(x=(85, 87), z=(27, 31)),
                              support=dict(x=(40, 70), z=(21, 27)), muzzle=dict(x=(6, 9), z=(3, 12))),
                   grip_axis=(0.3, 1.0), support_hold=dict(kind='cradle'), hud=[(10420, 10422)]):
        raise RuntimeError('plasma_rifle: needs the Alien Armageddon install (AA voxel 10423_plasma_rifle)')
    m.option(flash_colours=((255, 235, 255), (230, 40, 230)))
