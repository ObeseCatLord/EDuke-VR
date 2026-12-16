"""Shared by the Demon Throne recipes (the user's rule: the game's own voxels where it has them). Demon Throne
(WGR2, on top of DUKE3D.GRP) ships its pickup voxels loose in WGR2/michaelvoxels/*.KVX (michaelvoxels.def maps
them to the pickup tiles); they are read from the player's install at build time (EDUKE32_GAME_DT = the WGR2
folder) and never shipped. Each recipe pastes one of them centred across its width, sets the grip / support /
trigger / muzzle / casing marks in the pasted voxel's own coordinates (x from the muzzle, y left, z down), the moving
parts and the HUD-tile frames (as recipes/fury/_gun.py: `hud` every HUD tile as `rest`, `frames` the tiles that show
a moving part away from rest as fire_NN, NN >= 5, `poses` {NN: {part: key}}). Without the install nothing is built
(the game draws its own 2D weapon)."""
import os
from pathlib import Path
import numpy as np

_ORG = np.array([96, 80, 96])


def root():
    src = os.environ.get('EDUKE32_GAME_DT')
    if not src:
        return None
    p = Path(src)
    for cand in (p / 'michaelvoxels', p / 'WGR2' / 'michaelvoxels'):
        if cand.is_dir():
            # copied once into the game cache outside the pack with a lower-case .kvx (the kit's reader's name)
            cache = Path(os.environ.get('EDUKE32_GAME_CACHE', Path(os.environ.get('XDG_CACHE_HOME', Path.home() / '.cache'))
                                        / 'eduke32-vr/gamecache')) / 'dt' / 'voxels'
            cache.mkdir(parents=True, exist_ok=True)
            for f in cand.iterdir():
                if f.suffix.lower() == '.kvx' and not (cache / (f.stem + '.kvx')).is_file():
                    (cache / (f.stem + '.kvx')).write_bytes(f.read_bytes())
            return cache
    return None


def hud_ranges(lines):
    tile = {}
    for a, b, f in lines:
        for t in range(a, b + 1):
            tile[t] = f
    out = []
    for t in sorted(tile):
        if out and out[-1][1] == t - 1 and out[-1][2] == tile[t]:
            out[-1][1] = t
        else:
            out.append([t, t, tile[t]])
    return out


def paste(m, kvx, at=(0, 0, 0), orient=None, flip=(), box=None):
    r = root()
    if r is None:
        return False
    name = next((p.stem for p in r.iterdir() if p.stem.lower() == kvx.lower()), kvx)

    def put(a):
        p = m._piece(r, name, box, a, orient, flip, (), (), None, None, False, None, False)
        m._log('game_voxel', file=f'WGR2/michaelvoxels/{name}.KVX', game='dt', box=None, at=list(a), ops=p.log['ops'],
               voxels=int(p.occ.sum()), credit="Demon Throne: the game's own voxel model (the player's install)")
    put(at)
    idx = np.argwhere(m.occ) - _ORG
    y0, y1 = idx[:, 1].min(), idx[:, 1].max()
    if y0 + y1:
        m.occ[:] = False
        m.record.pop()
        put((at[0], at[1] - int((y0 + y1) // 2), at[2]))
    return True


def gun(m, kvx, length_m, hud, grip, muzzle, trigger=None, support=None, support_hold=None, casing=None, note=None,
        grip_axis=(0.2, 1.0), hold=None, frames=(), poses=None, parts=(), at=(0, 0, 0), orient=None, flip=(), after=None,
        extra=None):
    if not paste(m, kvx, at, orient, flip):
        return False
    if after:
        after(m)
    for group, x, y, z in parts:
        m.assign(group, x, y, z)
    m.mark('grip', **grip)
    m.mark('muzzle', **muzzle)
    for k, v in (('trigger', trigger), ('casing', casing), ('support', support)):
        if v:
            m.mark(k, **v)
    if support and support_hold is not None:
        m.option(support_hold=support_hold)
    for part in sorted({g for pose in (poses or {}).values() for g in pose}):
        m.animate(part, {n: dict(pose.get(part, {})) for n, pose in poses.items()})
    m.option(length_m=length_m, grip_axis=grip_axis, hold=hold if hold is not None else dict(fist={}),
             hud_tiles=hud_ranges([(a, b, 'rest') for a, b in hud] + [(a, b, 'fire_%02d' % n) for a, b, n in frames]),
             **({'hold_note': note} if note else {}), **(extra or {}))
    return True


_ARRS = ('occ', 'mat', 'fix', 'rgb', 'glowm', 'grp')


def rotate_y(m, deg, centre=(0.0, 0.0)):
    """Turn every voxel of the model by `deg` degrees in the side (x-z) plane about `centre` (x, z), resampled by the
    nearest source voxel of each target cell (no holes; a 1-voxel line stays connected): a pickup voxel drawn on the
    diagonal (the bow) stood up. Positive deg turns +x toward +z (the muzzle end down). Returns the new x / z extents."""
    idx = np.argwhere(m.occ) - _ORG
    if not len(idx):
        return None
    a = np.radians(deg)
    c, s = np.cos(a), np.sin(a)
    cx, cz = centre
    px, pz = idx[:, 0] - cx, idx[:, 2] - cz
    nx, nz = px * c - pz * s + cx, px * s + pz * c + cz
    x0, x1, z0, z1 = int(np.floor(nx.min())) - 1, int(np.ceil(nx.max())) + 1, int(np.floor(nz.min())) - 1, int(np.ceil(nz.max())) + 1
    y0, y1 = idx[:, 1].min(), idx[:, 1].max()
    old = {k: getattr(m, k).copy() for k in _ARRS}
    m.occ[:] = False
    tx, ty, tz = np.meshgrid(np.arange(x0, x1 + 1), np.arange(y0, y1 + 1), np.arange(z0, z1 + 1), indexing='ij')
    tx, ty, tz = tx.ravel(), ty.ravel(), tz.ravel()
    sx = np.rint((tx - cx) * c + (tz - cz) * s + cx).astype(int)        # inverse rotation
    sz = np.rint(-(tx - cx) * s + (tz - cz) * c + cz).astype(int)
    src = np.stack([sx, ty, sz], 1) + _ORG
    dst = np.stack([tx, ty, tz], 1) + _ORG
    ok = ((src >= 0) & (src < np.array(m.occ.shape))).all(1) & ((dst >= 0) & (dst < np.array(m.occ.shape))).all(1)
    src, dst = src[ok], dst[ok]
    hit = old['occ'][tuple(src.T)]
    src, dst = src[hit], dst[hit]
    for k in _ARRS:
        getattr(m, k)[tuple(dst.T)] = old[k][tuple(src.T)]
    m._log('rotate_y', deg=float(deg), centre=[float(cx), float(cz)], voxels=int(len(dst)))
    return (x0, x1), (z0, z1)


def pickup(m, tile, rot=1, peel=2):
    """A Demon Throne pickup sprite (the player's WGR2 art, m.tiles) made ready to trace: cropped, turned by rot x 90
    degrees counter-clockwise (an upright sprite of a sword or a hammer lies with its tip / head at the left = the
    muzzle end), and its pickup outline (the 1-2 pixel red / blue / green glow the game draws round item sprites)
    peeled off: the edge pixels whose colours occur mostly on the edge. m.tiles then holds just this tile.
    False without the art."""
    img = m.sprite(tile)
    if img is None:
        return False
    img = img.copy()
    if peel:
        from scipy import ndimage
        depth = ndimage.distance_transform_cdt(img != 255, metric='taxicab')    # 1 = on the edge
        rim = (img != 255) & (depth <= peel + 1)
        tot = np.bincount(img[img != 255].ravel(), minlength=256)
        on_rim = np.bincount(img[rim].ravel(), minlength=256)
        outline = (on_rim >= 4) & (on_rim >= 0.8 * np.maximum(tot, 1))         # colours that live on the rim only
        img[rim & outline[img.astype(int)]] = 255
    op = img != 255
    ys, xs = np.nonzero(op)
    img = np.rot90(img[ys.min():ys.max() + 1, xs.min():xs.max() + 1], rot)
    m.tiles = {tile: np.ascontiguousarray(img)}            # the recipe traces this one tile
    return True


def melee(m, tile, parts, grip, length_m, hud, rot=1, peel=3, pitch_deg=-50.0, note=None, frames=(), poses=None):
    """A Demon Throne hand weapon with no voxel (the knight's swords, hammer, axe): its pickup sprite (pickup()) traced
    with hand-set sections, the tip / head at the muzzle end. Held as Alien Armageddon's swords: the fist round the
    handle, pitched `pitch_deg` point-up so the handle lies in the fist like a raked grip and the weapon rises forward
    as the HUD carries it; one-handed (the off hand stays free); no flash. `length_m` is the pitched model's length
    along the bore (about 0.65 of the weapon's own length for a slim one). False without the art."""
    if not pickup(m, tile, rot, peel) or not m.trace(tile, parts):
        return False
    for part in sorted({g for pose in (poses or {}).values() for g in pose}):
        m.animate(part, {n: dict(pose.get(part, {})) for n, pose in poses.items()})
    m.mark('grip', **grip)
    m.mark('muzzle', x=(0, 2))
    m.option(length_m=length_m, pitch_deg=pitch_deg, flash=False, support_hold=False, hold=dict(fist=dict(r=.023,half=.016),wrist_pitch_deg=None,palm_sink=.002),
             hud_tiles=hud_ranges([(a, b, 'rest') for a, b in hud] + [(a, b, 'fire_%02d' % n) for a, b, n in frames]),
             **({'hold_note': note} if note else {}))
    return True
