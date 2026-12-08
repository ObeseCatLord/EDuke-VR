#!/usr/bin/env python3
"""Worn gear of a game character, modelled in metres and voxelised: a shield on the off hand, a character's own kick
boot. Recipes: recipes/<game>/_<item>.py with

    STEM = 'vr_shield'            # output file stem (exports/eduke32/games/<game>/<STEM>.{md3,png})
    VOXEL = 0.006                 # metres per voxel
    BOUNDS = ((x0, y0, z0), (x1, y1, z1))   # metres, model axes (see below)
    TAGS = {'tag_grip': (x, y, z)}          # metres
    RAMPS = {'wood': [kit palette indices, dark -> light], ...}   # sampled from the game's art (spritecolour.py way)
    LIGHT = (lx, ly, lz)          # direction the light comes FROM, model axes
    def build(g): ...             # g: Gear (box / ellipsoid / cylinder / disc / line / carve / paint / pattern)

    python3 -I build_gear.py game=dt item=shield     (recipes/dt/_shield.py)
    python3 -I build_gear.py game=dt item=boot_knight

Model axes are the MD3's: +X forward, +Y left, +Z up, 64 units per metre (a held / worn model's own frame: a shield's
origin is the off hand's grip point, a boot's the ankle joint as vr_boot's contract in build_boot.py). Shading is
smooth form shading, no mottle: brightness from the voxel shape's normal against LIGHT plus ambient occlusion
(convex edges lighter, creases darker), the colour interpolated along the material's ramp (the kit palette colours
of the game art's own percentile ramp), so a part reads like the HUD art without speckles. A material may carry a
painted pattern (wood grain) as a brightness offset. The record goes to metadata/assets/<game>_gear_<item>.json
(no 'md3' key: build_vr_def.py does not take it for a held weapon).
"""
import importlib.util
import json
import os
import sys
from pathlib import Path
import numpy as np

HERE = Path(__file__).resolve().parent
ROOT = Path(os.environ.get('EDUKE32_VOXEL_PACK', HERE.parent))   # the pack folder being built
sys.path.insert(0, str(HERE))
from voxmesh import mesh_parts, signed_volume, weld_check, save_png  # noqa: E402
from md3io import write_md3  # noqa: E402
import kitpalette  # noqa: E402


class Gear:
    def __init__(self, voxel, bounds):
        self.s = float(voxel)
        self.lo = np.array(bounds[0], float)
        hi = np.array(bounds[1], float)
        self.shape = tuple(int(np.ceil(v)) for v in (hi - self.lo) / self.s)
        self.occ = np.zeros(self.shape, bool)
        self.mat = np.full(self.shape, -1, np.int16)
        self.shade = np.zeros(self.shape, float)        # painted brightness offset per voxel
        self.names = []
        idx = np.indices(self.shape).transpose(1, 2, 3, 0)
        self.c = self.lo + (idx + 0.5) * self.s            # voxel centres, metres

    def _mid(self, name):
        if name not in self.names:
            self.names.append(name)
        return self.names.index(name)

    def put(self, mask, mat, shade=0.0):
        """mat None carves."""
        if mat is None:
            self.occ[mask] = False
            return
        self.occ[mask] = True
        self.mat[mask] = self._mid(mat)
        self.shade[mask] = shade

    def paint(self, mask, mat, shade=0.0, only=None):
        sel = mask & self.occ
        if only is not None:
            ids = [self.names.index(n) for n in ([only] if isinstance(only, str) else only) if n in self.names]
            sel &= np.isin(self.mat, ids)
        self.mat[sel] = self._mid(mat)
        self.shade[sel] = shade

    def x(self): return self.c[..., 0]
    def y(self): return self.c[..., 1]
    def z(self): return self.c[..., 2]

    def box(self, x, y, z):
        c = self.c
        return ((c[..., 0] >= x[0]) & (c[..., 0] <= x[1]) & (c[..., 1] >= y[0]) & (c[..., 1] <= y[1])
                & (c[..., 2] >= z[0]) & (c[..., 2] <= z[1]))

    def ellipsoid(self, centre, radii):
        d = (((self.c - np.array(centre, float)) / np.array(radii, float)) ** 2).sum(-1)
        return d <= 1.0

    def cylinder(self, axis, centre, r, span, r2=None, squash=1.0):
        """Along axis 'x'/'y'/'z'; centre = the other two coordinates in axis order; r2: cone end radius."""
        a = 'xyz'.index(axis)
        o = [i for i in range(3) if i != a]
        t = self.c[..., a]
        rr = r if r2 is None else r + (r2 - r) * np.clip((t - span[0]) / (span[1] - span[0]), 0, 1)
        d = np.hypot(self.c[..., o[0]] - centre[0], (self.c[..., o[1]] - centre[1]) / squash)
        return (d <= rr) & (t >= span[0]) & (t <= span[1])

    def line(self, p0, p1, r):
        p0, p1 = np.array(p0, float), np.array(p1, float)
        d = p1 - p0
        t = np.clip(((self.c - p0) @ d) / max(float(d @ d), 1e-12), 0, 1)
        return np.linalg.norm(self.c - (p0 + t[..., None] * d), axis=-1) <= r


def shade_rgb(g, ramps, light):
    from scipy import ndimage
    pal = np.asarray(kitpalette.palette(), float)
    f = g.occ.astype(float)
    pad = 3
    fp = np.pad(f, pad)
    sm = ndimage.gaussian_filter(fp, 1.2)
    gx, gy, gz = np.gradient(sm)
    n = -np.stack([gx, gy, gz], -1)
    n /= np.maximum(np.linalg.norm(n, axis=-1, keepdims=True), 1e-6)
    L = np.array(light, float)
    L /= np.linalg.norm(L)
    lam = (n @ L)
    ao = ndimage.gaussian_filter(fp, 2.2)
    b = 0.52 + 0.34 * lam + (0.5 - ao) * 0.6
    b = b[pad:-pad, pad:-pad, pad:-pad] + g.shade
    rgb = np.zeros(g.shape + (3,), np.uint8)
    for i, name in enumerate(g.names):
        m = g.occ & (g.mat == i)
        if not m.any():
            continue
        cols = pal[np.array(ramps[name], int)]
        t = np.clip(b[m], 0, 1) * (len(cols) - 1)
        k = np.clip(np.floor(t).astype(int), 0, len(cols) - 2)
        w = (t - k)[:, None]
        rgb[m] = np.round(cols[k] * (1 - w) + cols[k + 1] * w).astype(np.uint8)
    return rgb


def main():
    args = dict(a.split('=', 1) for a in sys.argv[1:] if '=' in a)
    game, item = args['game'], args['item']
    spec = importlib.util.spec_from_file_location(f'gear_{game}_{item}', HERE / 'recipes' / game / f'_{item}.py')
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    g = Gear(mod.VOXEL, mod.BOUNDS)
    mod.build(g)
    from kvx import fill_solid
    solid = fill_solid(g.occ)
    # interior cells take the nearest surface voxel's material (fill_solid closes cavities)
    from scipy import ndimage
    _, ind = ndimage.distance_transform_edt(~g.occ, return_indices=True)
    g.mat = np.where(solid, g.mat[tuple(ind)], -1).astype(np.int16)
    g.shade = np.where(solid, g.shade[tuple(ind)], 0.0)
    g.occ = solid
    rgb = shade_rgb(g, mod.RAMPS, mod.LIGHT)
    s = g.s
    A = np.concatenate([np.eye(3) * s * 64, (g.lo * 64)[:, None]], 1)
    m = mesh_parts([dict(solid=solid, rgb=rgb, A=A)])
    pos, tris = m['pos'], m['tris']
    vol = signed_volume(pos, tris)
    assert vol > 0, vol
    tags = [{k: tuple(np.array(v, float) * 64) for k, v in mod.TAGS.items()}]
    out = ROOT / 'exports/eduke32/games' / game
    out.mkdir(parents=True, exist_ok=True)
    write_md3(out / f'{mod.STEM}.md3', mod.STEM, ['rest'],
              [dict(name=mod.STEM, shader=f'{mod.STEM}.png', tris=tris, st=m['st'], pos=[pos], nrm=[m['nrm']])], tags)
    save_png(m['tex'], out / f'{mod.STEM}.png')
    P = pos / 64
    rec = dict(name=item, stem=mod.STEM, gear=True, source=f'recipes/{game}/_{item}.py (original)',
               about=(mod.__doc__ or '').strip(), metres_per_voxel=s,
               bounds_m=[P.min(0).round(4).tolist(), P.max(0).round(4).tolist()],
               tags_m={k: list(v) for k, v in mod.TAGS.items()}, verts=len(m['st']), tris=len(tris),
               voxels=int(solid.sum()), signed_volume_units3=round(vol, 1), weld=weld_check(pos, tris),
               atlas=list(m['stats']['atlas']), ramps={k: list(v) for k, v in mod.RAMPS.items()})
    (ROOT / 'metadata/assets').mkdir(parents=True, exist_ok=True)
    (ROOT / 'metadata/assets' / f'{game}_gear_{item}.json').write_text(json.dumps(rec, indent=1))
    print(json.dumps({k: rec[k] for k in ('stem', 'bounds_m', 'verts', 'tris', 'voxels', 'weld')}))


if __name__ == '__main__':
    main()
