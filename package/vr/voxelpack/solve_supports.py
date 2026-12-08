#!/usr/bin/env python3
"""Solve the off hand's support poses (`support_<weapon>`) of the recipe-built weapons, for two-handed aiming.

python3 -I solve_supports.py [names=a,b]        (the pack environment as for solve_holds.py; run after it)

A weapon whose recipe marks a `support` gets one (record `support_hold`; `m.option(support_hold=False)` leaves
it out, and the off hand is then drawn at its own controller). The off hand closes into a fist on the support
(the hold solver's `fist` mode, see MODELLING.md) in one of three ways, chosen from the shape of the model within
7 cm of the support point or named by the recipe (`support_hold=dict(kind=...)`):

  bar     a handle across the weapon (a side handle): palm down on top of it
  cradle  a part along the barrel (a pump, a fore-end, the underside of a body): held from below, palm up, the
          thumb toward the muzzle, the forearm turned toward the rear (`wrist_back_deg`, default 40)
  peg     an upright part (a fore grip, a peg): held like a pistol grip, the palm on its outer side
  carry   a carry handle along the top of the weapon (the Ion Fury Chaingun's): palm down on top of it, the
          fingers round its far side, the forearm coming in from the off hand's side (named by the recipe only)

Other keys of `support_hold` go to the solver (`fist=dict(r=, half=)`, `slide_up`, `wrap_deg`, ...). Both sides are
written (`left`: the support hand of a right-handed player; `right`: of a left-handed one) into
metadata/hand_poses_flat.json, with the solver's notes in metadata/support_stats.json. The approach is the
original set's (v7-original/scripts/holds/solve_supports.py); the fist mode replaces its finger closing.
"""
import json, os, sys
from pathlib import Path
import numpy as np

sys.dont_write_bytecode = True
HERE = Path(__file__).resolve().parent
ROOT = Path(os.environ.get('EDUKE32_VOXEL_PACK', HERE.parent))
sys.path.insert(0, str(HERE))
import poses as P  # noqa: E402
import hands as H  # noqa: E402

MIRROR = np.array([1.0, -1.0, 1.0])


def ray_first_hit(tris, origin, direction):
    """Nearest intersection of a ray with the triangles (Moller-Trumbore), or None."""
    a, b, c = tris[:, 0], tris[:, 1], tris[:, 2]
    e1, e2 = b - a, c - a
    p = np.cross(direction, e2)
    det = (e1 * p).sum(1)
    ok = np.abs(det) > 1e-12
    inv = np.where(ok, 1.0 / np.where(ok, det, 1.0), 0.0)
    s = origin - a
    u = (s * p).sum(1) * inv
    q = np.cross(s, e1)
    v = (direction * q).sum(1) * inv
    t = (e2 * q).sum(1) * inv
    hit = ok & (u >= 0) & (v >= 0) & (u + v <= 1) & (t > 1e-6)
    if not hit.any():
        return None
    return origin + direction * t[hit].min()


def classify(tris, support):
    verts = tris.reshape(-1, 3)
    near = verts[np.linalg.norm(verts - support, axis=1) < 0.07]
    if len(near) < 4:
        return 'peg'
    w, v = np.linalg.eigh(np.cov((near - near.mean(0)).T))
    return ('cradle', 'bar', 'peg')[int(np.argmax(np.abs(v[:, -1])))]


def solve_side(tris, support, kind, cfg, side):
    """`side` is the hand: 'left' solves a right hand on the mirrored weapon, as poses.hold_records does."""
    T, s = ((tris * MIRROR)[:, ::-1], support * MIRROR) if side == 'left' else (tris, support)
    cfg = dict(cfg)
    cfg.setdefault('fist', {})
    cfg.setdefault('palm_sink', 0.0)        # the off hand rests on its support (the sink is for the trigger hand)
    if kind == 'peg':
        ray, axis = np.array([0, -1.0, 0]), np.array([0.0, 0, 1])
    elif kind == 'cradle':
        ray, axis = np.array([0, 0, -1.0]), np.array([1.0, 0, 0])
        cfg.setdefault('dorsal', [0.0, 0.0, -1.0]); cfg.setdefault('wrist_back_deg', 40.0); cfg.setdefault('wrap_deg', 0.0)
    elif kind == 'carry':                   # the bar's axis toward the rear, so the forearm comes in from the hand's own side
        ray, axis = np.array([0, 0, 1.0]), np.array([-1.0, 0, 0])
        cfg.setdefault('dorsal', [0.0, 0.0, 1.0]); cfg.setdefault('wrap_deg', 0.0)
    else:
        ray, axis = np.array([0, 0, 1.0]), np.array([0, 1.0, 0])
        cfg.setdefault('dorsal', [0.0, 0.0, 1.0]); cfg.setdefault('wrap_deg', 0.0)
    palm = ray_first_hit(T, s + ray * 0.15, -ray)
    if palm is None:
        palm = s
    ang, root, info = P.solve_hold(T, palm, axis, cfg, None)
    W = H.fk(ang, root)
    joints = []
    for j in H.SHORT:
        M = W[j]
        Rm, p = M[:3, :3], M[:3, 3]
        if side == 'left':
            Rm = P.S_Y @ Rm @ H.S_X
            p = P.S_Y @ p
        joints.append([round(float(x), 6) for x in list(p * MIRROR) + list(H.quat(P.A_W.T @ Rm))])
    return joints, dict(info, kind=kind)


def job(name):
    meta = json.loads((ROOT / 'metadata' / 'assets' / f'{name}.json').read_text())
    md3 = ROOT / meta['md3'] if meta.get('md3') else ROOT / 'exports' / 'eduke32' / f'{meta["stem"]}.md3'
    tris, tags = P.weapon_tris(md3)
    support = tags['tag_support']
    tris = tris[np.linalg.norm(tris - support, axis=2).min(1) < 0.25]
    cfg = dict(meta['support_hold'])
    kind = cfg.pop('kind', None) or classify(tris, support)
    return meta.get('hold', {}).get('name', name), {side: solve_side(tris, support, kind, cfg, side) for side in ('left', 'right')}


def main():
    args = dict(a.split('=', 1) for a in sys.argv[1:])
    have = sorted(p.stem for p in (ROOT / 'metadata' / 'assets').glob('*.json') if json.loads(p.read_text()).get('support_hold') is not None)
    names = have if args.get('names', 'all') == 'all' else [n for n in args['names'].split(',') if n in have]
    flat_path = ROOT / 'metadata' / 'hand_poses_flat.json'
    stats_path = ROOT / 'metadata' / 'support_stats.json'
    results = [job(n) for n in names]
    from portlock import exclusive   # fcntl is not on Windows
    with open(ROOT / 'metadata' / '.holds.lock', 'w') as lock:
        exclusive(lock)
        flat = json.loads(flat_path.read_text())
        stats = json.loads(stats_path.read_text()) if stats_path.exists() else {}
        for name, rec in results:
            for side in ('left', 'right'):
                flat['poses'][side][f'support_{name}'] = dict(frame=f'weapon:{name}', joints=rec[side][0])
            stats[name] = {side: rec[side][1] for side in ('left', 'right')}
            print('support', name, rec['left'][1].get('kind'), flush=True)
        tmp = flat_path.with_suffix('.tmp')
        tmp.write_text(json.dumps(flat, indent=1))
        tmp.replace(flat_path)
        stats_path.write_text(json.dumps(stats, indent=1, default=str))


if __name__ == '__main__':
    main()
