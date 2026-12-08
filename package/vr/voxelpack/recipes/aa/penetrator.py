"""Alien Armageddon: the Penetrator sniper rifle (family penetrator; HUD 8187-8190 ..., pickup voxel 8186_sniper).

A long black anti-materiel rifle: a thin barrel with a boxy muzzle brake, a ribbed silver top cover, a big black
scope with a pale eyepiece (it fills the HUD frames), a folded bipod under the barrel, a box magazine behind
the pistol grip and blue energy strips along the barrel and receiver. The body is AA's own pickup voxel at half
its size (Voxel Duke density); rebuilt by hand with kit primitives: the round barrel with its lit blue strips,
the muzzle brake, the scope (bell, tube, rings, turrets, lit eyepiece), the ribbed top cover, the pistol grip,
trigger guard and trigger. Nothing from Voxel Duke.
Since 2026-12-08 build() pastes AA's voxel at FULL resolution with hand-set marks; the resampled body above is
kept as resampled() for reference.
"""

RELEASE = True      # done (2026-12-08): AA's voxel at full resolution, grip, HUD-tile map checked in the model viewer
AAVOX = '8186_sniper'   # built from AA's own voxel (this recipe's build() pastes it): no sprite trace
from importlib.util import spec_from_file_location as _sffl, module_from_spec as _mfs
from pathlib import Path as _P
_s = _sffl('aa_aavox', _P(__file__).with_name('_aavox.py')); A = _mfs(_s); _s.loader.exec_module(A)


# The automatic trace (build_recipes.auto_trace_aa) took the shoulder stock / a magazine for the grip: the
# trigger hand's grip (and the off hand's support) set by hand, in the traced sprite's pixels
AUTO_MARKS = dict(grip=dict(x=(108, 117), z=(30, 44)), support=dict(x=(55, 75), z=(27, 33)))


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


C = 3.5                                                   # the model's centre line (y)


def resampled(m):
    """The previous model: AA's voxel resampled to Voxel Duke density plus kit primitives (kept for reference)."""
    _aa_scaled(m, '8186_sniper', 1, 2)
    m.material('pen_glow', [86, 89, 92, 95, 65, 68, 71])
    # barrel: a round tube with a lit blue strip along each side, and the boxy muzzle brake with its port
    m.box((0, 33), (0, 7), (8, 13), None)
    m.cyl('x', (C, 10.5), 1.6, (3, 36), 'gunmetal')
    m.paint((8, 33), (2, 5), (10, 10), 'pen_glow', shade=4)
    m.glow((8, 33), (2, 5), (10, 10))
    m.box((0, 5), (1, 6), (8, 13), 'black')
    m.box((0, 5), (1, 1), (8, 8), None)
    m.box((0, 5), (6, 6), (8, 8), None)
    m.box((0, 5), (1, 1), (13, 13), None)
    m.box((0, 5), (6, 6), (13, 13), None)
    m.box((2, 3), (1, 6), (10, 11), None)                                 # the brake's side port
    m.box((2, 3), (3, 4), (10, 11), 'black', shade=0)
    m.box((0, 0), (3, 4), (10, 11), 'black', shade=0)
    m.paint((0, 5), (1, 6), (8, 8), 'gunmetal', shade=4)
    for x in (14, 24):
        m.cyl('x', (C, 10.5), 2.2, (x, x), 'black')                       # barrel bands
    # ribbed silver top cover
    m.box((35, 45), (2, 5), (7, 8), 'silver')
    m.box((35, 45), (3, 4), (6, 6), 'silver')
    for x in range(36, 45, 2):
        m.paint((x, x), (0, 7), (6, 7), 'gunmetal', shade=2, only='silver')
    # scope: objective bell toward the muzzle, tube, eyepiece with a pale lit lens, rings, turrets, rail
    m.box((44, 71), (0, 7), (-3, 6), None)
    m.box((46, 70), (2, 5), (6, 7), 'black')
    m.cyl('x', (C, 2.5), 1.8, (47, 68), 'black')
    m.lathe('x', (C, 2.5), [(44, 2.9), (48, 2.9), (51, 1.8)], 'black')
    m.cyl('x', (C, 2.5), 2.9, (44, 44), 'gunmetal', shade=5)
    m.cyl('x', (C, 2.5), 2.1, (44, 44), 'navy', shade=2)
    m.lathe('x', (C, 2.5), [(63, 1.8), (65, 2.7), (70, 2.7)], 'black')
    m.cyl('x', (C, 2.5), 2.7, (70, 70), 'gunmetal', shade=5)
    m.cyl('x', (C, 2.5), 2.0, (70, 70), 'steel', shade=5)
    m.paint((70, 70), (4, 4), (1, 2), 'white', shade=6)                   # glint
    m.glow((70, 70), (2, 5), (1, 4))
    for x in (53, 61):
        m.cyl('x', (C, 2.5), 2.4, (x, x + 1), 'gunmetal')
        m.box((x, x + 1), (3, 4), (4, 6), 'gunmetal')
    m.box((57, 58), (3, 4), (-1, 0), 'gunmetal')                          # elevation turret
    m.box((57, 58), (5, 6), (2, 3), 'gunmetal')                           # windage turret (left)
    # receiver: lit blue strip on each flank
    m.paint((36, 66), (0, 7), (10, 10), 'pen_glow', shade=3)
    m.glow((36, 66), (0, 7), (10, 10))
    # trigger guard and trigger
    m.box((44, 54), (0, 7), (13, 19), None)
    m.box((55, 66), (0, 7), (15, 24), None)
    m.box((50, 50), (3, 4), (13, 18), 'black', shade=3)
    m.box((50, 58), (3, 4), (19, 19), 'black', shade=3)
    m.box((54, 54), (3, 4), (13, 16), 'steel')
    m.box((55, 55), (3, 4), (16, 16), 'steel')
    # pistol grip: raked, 4 wide
    for i, z in enumerate(range(15, 25)):
        x0 = 57 + (i + 1) // 3
        m.box((x0 + 1, x0 + 5), (2, 5), (z, z), 'gunmetal')
        m.box((x0, x0 + 6), (3, 4), (z, z), 'gunmetal')
    for z in (18, 20, 22):
        m.paint((57, 68), (2, 5), (z, z), 'black', shade=3, only='gunmetal')
    m.mark('grip', x=(58, 67), y=(2, 5), z=(16, 24))
    m.mark('trigger', x=(54, 55), z=(13, 16))
    m.mark('muzzle', x=(0, 2), z=(8, 13))
    m.mark('support', x=(24, 42), z=(12, 17))
    m.mark('casing', x=(45, 52), y=(-1, 0), z=(6, 10))           # the ejection port on the right of the receiver
    m.option(flash_colours=((255, 250, 220), (255, 170, 60)))


def build(m):
    # AA's own pickup voxel at full resolution (176 x 15 x 47): the long barrel, the scope on top, the receiver with
    # the ejection port on its right, the raked pistol grip x 114-124 with the trigger ahead, the stock with its
    # monopod block behind (not a grip); the off hand under the receiver's front.
    # HUD (weapons_hud.CON penetrator, 8187-8190 Duke / Shelly idle and firing, 19907 / 19908 Wes; 8191 the scope
    # overlay is not the gun): no moving part shows (the bolt is never drawn open), all at rest.
    if not A.aavox(m, AAVOX,
                   marks=dict(grip=dict(x=(114, 124), y=(-3, 3), z=(31, 45)), trigger=dict(x=(110, 112), z=(29, 33)),
                              support=dict(x=(78, 98), z=(25, 31)), muzzle=dict(x=(0, 2), z=(17, 24)),
                              casing=dict(x=(92, 104), y=(-7, -4), z=(16, 22))),
                   grip_axis=(0.3, 1.0), support_hold=dict(kind='cradle'), hud=[(8187, 8190), (19907, 19908)]):
        raise RuntimeError('penetrator: needs the Alien Armageddon install (AA voxel 8186_sniper)')
    m.option(flash_colours=((255, 250, 220), (255, 170, 60)))
