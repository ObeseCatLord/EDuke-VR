"""Shared by the Alien Armageddon recipes that are built from AA's OWN pickup voxels (the user's rule, as Ion Fury's:
voxels/AA_voxels/*.kvx of the player's install, read at build time; never shipped). A recipe says
`AAVOX = '<kvx name>'` (build_recipes then skips the sprite trace for it when the AA install is there) and its build()
calls `aavox(m, ...)`; without the install the recipe's hand-modelled `by_hand(m)` is used.

The KVX files follow the kit's convention (x from the muzzle, y to the left, z down). Marks are in the pasted voxel's
own coordinates (y centred on 0). The grip is found as the sprite trace finds it (the rearmost part hanging below the
body) unless `marks` sets it; `marks` = {'grip': dict(x=, z=[, y=]), 'support': ... or None, 'trigger': ..., ...}."""
import numpy as np

_ORG = np.array([96, 80, 96])


def _side(m):
    occ = m.occ
    idx = np.argwhere(occ) - _ORG
    return idx


def aavox(m, kvx, length_m=None, crop=None, downsample=None, marks=None, grip_axis=(0.2, 1.0), hold=None,
          hud=None, frames=(), parts=(), note=None):
    if getattr(m, 'aa_root', None) is None:
        return False
    try:
        m.aa(kvx, box=crop, downsample=downsample)
    except ValueError:                           # bigger than the working volume (a bow, a launcher): 2x2x2 blocks
        m.record.pop() if m.record and m.record[-1].get('kind') == 'aa_voxel' else None
        downsample = 2
        m.occ[:] = False
        m.aa(kvx, box=crop, downsample=downsample)
    # centre across the width: shift so the occupied y range is symmetric about 0
    idx = _side(m)
    y0, y1 = idx[:, 1].min(), idx[:, 1].max()
    if y0 + y1:
        m.occ[:] = False
        m.record.pop()                         # the first paste is replaced by the centred one
        # re-paste centred (Model has no shift; paste again at an offset)
        m.aa(kvx, box=crop, downsample=downsample, at=(0, -int((y0 + y1) // 2), 0))
        idx = _side(m)
    x0, z0 = idx[:, 0].min(), idx[:, 2].min()
    X, Z = idx[:, 0].max() - x0 + 1, idx[:, 2].max() - z0 + 1
    marks = dict(marks or {})
    for group, x, y, z in parts:
        m.assign(group, x, y, z)
    if 'grip' not in marks:
        low = np.full(X, -1)
        for x, z in zip(idx[:, 0] - x0, idx[:, 2] - z0):
            low[x] = max(low[x], z)
        body = np.median(low[low >= 0])
        hang = low > body + max(2, 0.15 * Z)
        cols = np.nonzero(hang)[0]
        if len(cols):
            runs, start = [], cols[0]
            for a, b in zip(cols[:-1], cols[1:]):
                if b != a + 1:
                    runs.append((start, a)); start = b
            runs.append((start, cols[-1]))
            g0, g1 = runs[-1]
            marks['grip'] = dict(x=(int(g0 + x0), int(g1 + x0)), z=(int(body + z0), int(low[g0:g1 + 1].max() + z0)))
            if len(runs) > 1 and 'support' not in marks:
                s0, s1 = runs[0]
                marks['support'] = dict(x=(int(s0 + x0), int(s1 + x0)), z=(int(body + z0), int(low[s0:s1 + 1].max() + z0)))
        else:
            marks['grip'] = dict(x=(int(x0 + X * 0.72), int(x0 + X - 1)), z=(int(z0 + Z * 0.3), int(z0 + Z - 1)))
    if 'muzzle' not in marks:
        marks['muzzle'] = dict(x=(int(x0), int(x0) + 2))
    for k, b in marks.items():
        if b is not None:
            m.mark(k, **b)
    opt = dict(grip_axis=grip_axis)
    if length_m:
        opt['length_m'] = length_m
    if hold is not None:
        opt['hold'] = hold
    if note:
        opt['hold_note'] = note
    m.option(**opt)
    for part in sorted({g for pose in dict(frames).values() for g in pose}) if frames else []:
        m.animate(part, {n: dict(pose.get(part, {})) for n, pose in dict(frames).items()})
    return True
