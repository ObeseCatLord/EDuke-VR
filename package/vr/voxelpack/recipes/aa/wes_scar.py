"""Alien Armageddon: Wes's SCAR (family wes_scar; HUD 19901-19906, pickup voxel 19899_wescar).

A black bullpup-looking assault rifle with a long carry rail over windows that show its blue innards, orange
circuit lines along the sides, a blue magazine, a fat under-barrel launcher tube with lit blue ribs and a short
stock. The body is AA's own pickup voxel resampled to 2/3 of its size (Voxel Duke density); rebuilt by hand
with kit primitives: the round launcher tube and its glowing ribs, the round barrel, the lit orange lines, the
blue cells behind the rail windows, sights, the trigger guard and trigger. Nothing from Voxel Duke.
"""

AAVOX = '19899_wescar'   # built from AA's own voxel (this recipe's build() pastes it): no sprite trace
RELEASE = True      # done (2026-12-08): grip, HUD-tile frames, casing, handle checked in the model viewer (ledger)


# The automatic trace (build_recipes.auto_trace_aa) took the shoulder stock / a magazine for the grip: the
# trigger hand's grip (and the off hand's support) set by hand, in the traced sprite's pixels
AUTO_MARKS = dict(grip=dict(x=(67, 75), z=(20, 32)))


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


def build(m):
    _aa_scaled(m, '19899_wescar', 2, 3)
    # under-barrel launcher: a round tube with a muzzle ring, a dark bore and lit blue ribs
    m.box((0, 30), (0, 7), (13, 20), None)
    m.cyl('x', (C, 16.5), 3.2, (2, 30), 'black')
    m.cyl('x', (C, 16.5), 3.2, (1, 2), 'gunmetal')
    m.cyl('x', (C, 16.5), 1.9, (1, 1), 'black', shade=0)
    m.box((4, 30), (2, 5), (12, 14), 'black')                             # saddle under the handguard
    m.cyl('x', (C, 16.5), 3.2, (30, 30), 'black')
    for x in range(14, 27, 2):
        m.paint((x, x), (0, 7), (15, 19), 'lblue', shade=5)
        m.glow((x, x), (0, 7), (15, 19))
    # barrel: round, with a bore
    m.box((0, 8), (0, 7), (7, 11), None)
    m.cyl('x', (C, 9), 1.6, (1, 9), 'gunmetal')
    m.cyl('x', (C, 9), 2.2, (1, 2), 'gunmetal', squash=0.75)
    m.box((1, 1), (3, 4), (9, 9), 'black', shade=0)
    # blue cells behind the rail's windows
    for x0, x1 in ((15, 18), (23, 26), (31, 33)):
        m.box((x0, x1), (3, 4), (5, 6), 'blue', shade=5)
        m.glow((x0, x1), (3, 4), (5, 6))
    # orange circuit lines, lit, on both sides
    m.material('scar_line', [193, 195, 197, 199, 201, 203, 206])
    for xr, z in (((11, 18), 9), ((29, 36), 9), ((29, 34), 11), ((36, 37), 8), ((22, 23), 10), ((41, 42), 8), ((19, 21), 9)):
        m.paint(xr, (0, 7), (z, z), 'scar_line', shade=4)
        m.glow(xr, (0, 7), (z, z))
    # sights
    m.box((20, 20), (3, 4), (0, 0), 'gunmetal')
    m.box((57, 58), (2, 2), (-1, 0), 'gunmetal')
    m.box((57, 58), (5, 5), (-1, 0), 'gunmetal')
    # trigger guard and trigger
    m.box((49, 58), (3, 4), (17, 22), None)
    m.box((49, 49), (3, 4), (17, 21), 'black', shade=3)
    m.box((49, 58), (3, 4), (22, 22), 'black', shade=3)
    m.box((52, 53), (3, 4), (17, 18), 'steel')
    m.box((53, 53), (3, 4), (19, 19), 'steel')
    m.mark('grip', x=(58, 65), y=(2, 5), z=(18, 26))
    m.mark('trigger', x=(52, 53), z=(17, 19))
    m.mark('muzzle', x=(0, 3), z=(7, 11))
    m.mark('support', x=(8, 26), z=(13, 20))
    m.option(flash_colours=((255, 240, 200), (255, 150, 40)))
    m.mark('casing', x=(44, 52), y=(1, 2), z=(4, 9))
    # HUD (weapons_hud.CON, Wes's SHRINKER_WEAPON slot): 19901 idle, 19902 / 19903 shot (bullet / grenade), 19904
    # the reload begun / ended (counters 8-11, 36-39), 19905 deeper (12-16, 31-35), 19906 the magazine changed
    # (17-30). Frames: fire_06 the blue magazine lowered (19905), fire_07 out (19906); the hands never move.
    from importlib.util import spec_from_file_location as _sffl, module_from_spec as _mfs
    from pathlib import Path as _P
    _s = _sffl('aa_aavox', _P(__file__).with_name('_aavox.py')); A = _mfs(_s); _s.loader.exec_module(A)
    m.assign('mag', (38, 49), (0, 7), (19, 31))
    A.animate(m, hud=[(19901, 19906)], frames=[(19905, 19905, 6), (19906, 19906, 7)],
              poses={6: {'mag': dict(move=(0, 0, 5))}, 7: {'mag': dict(hide=True)}})
