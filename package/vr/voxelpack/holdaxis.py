#!/usr/bin/env python3
"""The trigger hand's forearm against the bore, and where the thumb closes, per solved hold.

python3 -I holdaxis.py [names=pistol,shotgun] [json=OUT]      (EDUKE32_VOXEL_PACK = the pack folder)

The hand shell's forearm is skinned to the wrist joint (build_hands.py), which carries the palm joint's
orientation (no wrist angles are solved), so the forearm axis is the wrist joint's +z (toward the elbow).
Author coordinates: x forward (the bore, the muzzle tag at the front), y to the weapon's left, z up.

  yaw      the forearm's direction from above against the bore (0 = straight back; > 0: the hand points to
           the weapon's left of the bore, i.e. the forearm cants to the left)
  pitch    from the side (> 0: the hand points up, the elbow drops)
  roll     the back of the hand about the forearm (0 = facing right, level; > 0 tipped up)
  dy, dz   the forearm axis's offset from the bore line (m; dy > 0: left of the bore, dz > 0: above it)
  thumb    the thumb tip's distance past the grip's centre plane toward the off (left) side, mm: > 0 = the
           thumb has closed round the far side of the handle; fingers = the same for the middle finger tip
  reach    hand frame, any grip (side handles and the off hand's supports too): how deep the thumb tip / middle
           finger tip sit below the palm surface along the back-of-hand axis, mm (a thumb closed round a
           38-42 mm handle reaches about 50-65; a thumb left lying beside the grip about 20 or less)
"""
import json, math, os, sys
from pathlib import Path
import numpy as np

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import hands as H  # noqa: E402
import poses as P  # noqa: E402

ROOT = Path(os.environ.get('EDUKE32_VOXEL_PACK', HERE.parent))
FLIP = np.array([1.0, -1.0, 1.0])


def joint(J, name):
    j = J[H.JI[name]]
    return np.array(j[:3]) * FLIP, P.A_W @ H.quat_to_R(j[3:])


def measure(J, tags, axis):
    w, Rw = joint(J, 'wrist')
    d = Rw[:, 2]                                   # toward the elbow
    f = -d
    yaw = math.degrees(math.atan2(f[1], f[0]))
    pitch = math.degrees(math.atan2(f[2], math.hypot(f[0], f[1])))
    dors = Rw[:, 1]
    roll = math.degrees(math.atan2(dors[2], -dors[1]))
    mz = tags['tag_muzzle']
    dy, dz = float(w[1] - mz[1]), float(w[2] - mz[2])
    a = np.asarray(axis, float); a /= np.linalg.norm(a)
    r, l = tags['tag_palm_right'], tags['tag_palm_left']
    side = l - r
    side = side - (side @ a) * a
    n = np.linalg.norm(side)
    side = side / n if n > 1e-6 else np.array([0, 1.0, 0])
    c = (r + l) / 2
    th = float((joint(J, 'thumb_tip')[0] - c) @ side) * 1000
    fi = float((joint(J, 'middle_tip')[0] - c) @ side) * 1000
    out = dict(yaw=round(yaw, 1), pitch=round(pitch, 1), roll=round(roll, 1), dy=round(dy, 3), dz=round(dz, 3),
               thumb=round(th, 1), fingers=round(fi, 1))
    out.update(reach(J))
    return out


def reach(J):
    p, Rp = joint(J, 'palm')
    d = lambda n: round(float((p - joint(J, n)[0]) @ Rp[:, 1] - H.PALM_HALF_T) * 1000, 1)
    return dict(thumb_reach=d('thumb_tip'), finger_reach=d('middle_tip'))


def main():
    args = dict(a.split('=', 1) for a in sys.argv[1:])
    want = args.get('names', '').split(',') if args.get('names') else None
    flat = json.loads((ROOT / 'metadata/hand_poses_flat.json').read_text())['poses']['right']
    out = {}
    for p in sorted((ROOT / 'metadata/assets').glob('*.json')):
        meta = json.loads(p.read_text())
        if not meta.get('solve_hold') or (want and p.stem not in want):
            continue
        key = f"hold_{meta.get('hold', {}).get('name', p.stem)}"
        if key not in flat or 'grip_axis_author' not in meta:
            continue
        md3 = ROOT / meta['md3'] if meta.get('md3') else ROOT / 'exports/eduke32' / f"{meta['stem']}.md3"
        if not md3.exists():
            continue
        _, tags = P.weapon_tris(md3)
        if 'tag_muzzle' not in tags:
            continue
        m = measure(flat[key]['joints'], tags, meta['grip_axis_author'])
        out[p.stem] = m
        print(f"{p.stem:26s} yaw {m['yaw']:6.1f} pitch {m['pitch']:6.1f} roll {m['roll']:6.1f}  "
              f"dy {m['dy'] * 100:5.1f} cm dz {m['dz'] * 100:5.1f} cm  thumb {m['thumb']:6.1f} mm fingers {m['fingers']:6.1f} mm"
              f"  reach thumb {m['thumb_reach']:5.1f} fingers {m['finger_reach']:5.1f} mm")
    left = json.loads((ROOT / 'metadata/hand_poses_flat.json').read_text())['poses']['left']
    for k in sorted(left):
        if k.startswith('support_') and (not want or k[8:] in want) and not k[8:].startswith(('aa_', 'awol_')):
            r = reach(left[k]['joints'])
            out[k] = r
            print(f"{k:34s} off hand: reach thumb {r['thumb_reach']:5.1f} fingers {r['finger_reach']:5.1f} mm")
    if args.get('json'):
        Path(args['json']).write_text(json.dumps(out, indent=1))


if __name__ == '__main__':
    main()
