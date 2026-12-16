#!/usr/bin/env python3
"""Read back every export and compare with its v6-original counterpart -> metadata/validation.json.

python3 -I scripts/validate.py

Checks per MD3: IDP3 v15, frame names/order == v6, tag names/order == v6, surface count (weapons/boot: 1),
shader == png next to it, vertex/triangle counts (flagged above the Quake 3 MD3 spec 4096/8192; EDuke32 itself
has no such cap), positive signed volume per surface (shown frames), watertight when welded by position,
rest-frame bounds vs v6, tags inside/near the geometry. Also checks hand_poses_flat.json structure.
"""
import json, sys, os
from pathlib import Path
import numpy as np
HERE = Path(__file__).resolve().parent
ROOT = Path(os.environ.get('EDUKE32_VOXEL_PACK', HERE.parent))   # the pack folder being built
sys.path.insert(0, str(HERE))
from md3np import read  # noqa: E402
from voxmesh import signed_volume, weld_check  # noqa: E402

V6 = Path(os.environ.get('EDUKE32_VR_ASSETS', ROOT.parent)) / 'v6-original'
EXP = ROOT / 'exports/eduke32'



# Every model, vr_duke / vr_duke_body included (stored with +Y to the right like v7's), must face
# outward as stored: positive signed volume in file coordinates. (Measuring those two mirrored let an
# inside-out third-person Duke pass: other players and corpses showed their backs through their fronts.)

def check(stem, v6_stem=None, meta_name=None):
    """v6_stem: the v6 file whose contract the model follows when it is not its namesake (an add-on reskin
    follows the base weapon's)."""
    m = read(EXP / f'{stem}.md3')
    v = read(V6 / 'exports/eduke32' / f'{v6_stem or stem}.md3')
    res = dict(file=f'exports/eduke32/{stem}.md3', bytes=m['size'], errors=[], warnings=[])
    E, W = res['errors'], res['warnings']
    if m['version'] != 15:
        E.append('version')
    fn = [f['name'] for f in m['frames']]
    vfn = [f['name'] for f in v['frames']]
    # the contract's frames, in order; a model with moving parts may author more counters between them
    if [f for f in fn if f in vfn] != vfn:
        E.append(f'frames differ: {fn} vs {vfn}')
    meta = ROOT / 'metadata/assets' / ((meta_name or stem.replace('addons/', '').replace('/vr_', '_').replace('aa/', 'aa_').replace('vr_', '')) + '.json')
    if meta.is_file():
        sights = json.loads(meta.read_text()).get('sights') or {}
        res['sights'] = sights
        if sights.get('zero_m'):          # a converging zero: the line dips by atan(sight height / zero range)
            if abs(sights.get('dip_deg', 0) - sights['zero_deg']) > 0.05:
                E.append(f"sight line dips {sights.get('dip_deg')} degrees, not the {sights['zero_deg']} of its {sights['zero_m']} m zero")
        elif sights.get('off_bore_deg', 0) > 0.3:
            E.append(f"sight line {sights['off_bore_deg']} degrees off the bore")
        # Holds: the trigger hand takes the rearmost real grip, the off hand the forward one; the trigger is
        # within reach of the grip. A recipe that really is held otherwise says why (option hold_note=...).
        rec = json.loads(meta.read_text())
        tg = rec.get('tags_m') or {}
        for tname, tpos in tg.items():       # a mark whose box holds no voxel gives a tag at nowhere
            if not np.all(np.isfinite(np.array(tpos, float))):
                E.append(f'{tname} is not a point (its mark holds no voxels)')
        if rec.get('recipe') and 'tag_palm_right' in tg and 'tag_support' in tg and not rec.get('hold_note'):
            palm, sup = np.array(tg['tag_palm_right']), np.array(tg['tag_support'])
            if palm[0] > sup[0] + 0.01:
                E.append(f'trigger-hand grip is {palm[0] - sup[0]:.2f} m forward of the off-hand support')
            trig = rec.get('trigger_author')
            if trig and np.linalg.norm(np.array(trig) * [1, -1, 1] - palm) > 0.12:
                E.append(f'trigger {np.linalg.norm(np.array(trig) * [1, -1, 1] - palm):.2f} m from the grip')
    tn = list(m['tags'][0].keys())
    vtn = list(v['tags'][0].keys())
    import build_weapons
    own = tuple(f'tag_{n}' for n in build_weapons.POINT_MARKS)
    if [t for t in tn if not t.startswith('tag_sight_') and t not in own] != vtn:   # the contract's tags, then sights and point marks
        E.append(f'tags differ: {tn} vs {vtn}')
    res.update(frames=len(fn), tags=tn, surfaces=m['num_surfaces'], v6_surfaces=v['num_surfaces'])
    if stem not in ('vr_duke', 'vr_duke_body') and m['num_surfaces'] != 1:
        E.append('more than one surface')
    png = EXP / f'{stem}.png'
    if not png.is_file():
        E.append('png missing')
    vol_ok = True
    nv = nt = 0
    wt = []
    for s in m['surfaces']:
        if s['shaders'] != [f'{Path(stem).name}.png']:
            E.append(f"shader {s['shaders']}")
        nv += s['num_verts']; nt += s['num_tris']
        if s['num_verts'] > 4096 or s['num_tris'] > 8192:
            W.append(f"surface {s['name']}: {s['num_verts']} verts / {s['num_tris']} tris exceed the Quake 3 MD3 spec "
                     f"limits (EDuke32 loads it: uint16 indices)")
        # the frame where this surface is fully shown = the frame with the largest extent
        ext = [np.ptp(s['xyz'][fi], 0).max() for fi in range(len(fn))]
        fi = int(np.argmax(ext))
        P = s['xyz'][fi] * 64
        vol = signed_volume(P, s['tris'].astype(np.int64))
        if vol <= 0:
            vol_ok = False
        wc = weld_check(P, s['tris'].astype(np.int64))
        wt.append(dict(surface=s['name'], verts=s['num_verts'], tris=s['num_tris'], frame=fn[fi],
                       signed_volume_units3=round(vol, 1), **wc))
        if wc['odd_edges'] or wc['unbalanced_directed']:
            E.append(f"{s['name']} not watertight")
    if not vol_ok:
        E.append('non-positive signed volume')
    res.update(verts=nv, tris=nt, shells=wt)
    lo = np.min([s['xyz'][0].min(0) for s in m['surfaces'] if np.ptp(s['xyz'][0], 0).max() > 0.01], 0)
    hi = np.max([s['xyz'][0].max(0) for s in m['surfaces'] if np.ptp(s['xyz'][0], 0).max() > 0.01], 0)
    vlo = np.min([s['xyz'][0].min(0) for s in v['surfaces']], 0)
    vhi = np.max([s['xyz'][0].max(0) for s in v['surfaces']], 0)
    res['rest_bounds_m'] = [(lo / 64).round(4).tolist(), (hi / 64).round(4).tolist()]
    res['v6_rest_bounds_m'] = [(vlo / 64).round(4).tolist(), (vhi / 64).round(4).tolist()]
    res['size_ratio_vs_v6'] = ((hi - lo) / np.maximum(vhi - vlo, 1e-6)).round(3).tolist()
    # tags: distance of each tag (frame 0) to the nearest vertex of the shown geometry
    allp = np.concatenate([s['xyz'][0] for s in m['surfaces']])
    td = {}
    for t, val in m['tags'][0].items():
        o = np.array(val['origin']) / 64.0
        td[t] = dict(pos_m=(o).round(4).tolist(), nearest_vertex_m=round(float(np.linalg.norm(allp / 64 - o, axis=1).min()), 4))
    res['tags_frame0'] = td
    return res


def check_hand(md3):
    """A skinned hand shell as vr.cpp loads it: one surface, frame `bind`, shader = png beside it, a .skin with
    one valid entry per vertex (<= 16384, joints < 26, weight 0..1), closed and outward when welded."""
    m = read(md3)
    res = dict(file=str(md3.relative_to(ROOT)), bytes=m['size'], errors=[], warnings=[])
    E = res['errors']
    if m['version'] != 15 or m['num_surfaces'] != 1:
        E.append('not a one-surface MD3 v15')
        return res
    s = m['surfaces'][0]
    if [f['name'] for f in m['frames']] != ['bind']:
        E.append('frames are not [bind]')
    if s['shaders'] != [f'{md3.stem}.png'] or not md3.with_suffix('.png').is_file():
        E.append('png missing or shader name')
    skin = md3.with_suffix('.skin')
    if not skin.is_file():
        E.append('skin missing')
        return res
    rows = skin.read_text().split('\n')
    head = rows[0].split()
    n = int(head[2]) if len(head) == 3 and head[:2] == ['skin', '1'] else -1
    if n != s['num_verts'] or n > 16384:
        E.append(f'skin count {n} vs {s["num_verts"]} vertices (max 16384)')
    else:
        v = np.array([[float(x) for x in r.split()] for r in rows[1:1 + n]])
        if v.shape != (n, 9) or (v[:, [0, 5]] < 0).any() or (v[:, [0, 5]] >= 26).any() or (v[:, 1] < 0).any() or (v[:, 1] > 1).any():
            E.append('bad skin rows')
    P = s['xyz'][0] * 64
    vol = signed_volume(P, s['tris'].astype(np.int64))
    wc = weld_check(P, s['tris'].astype(np.int64))
    if wc['odd_edges'] or wc['unbalanced_directed'] or wc['components'] != 1:
        E.append(f'not one closed shell: {wc}')
    if vol <= 0:
        E.append('non-positive signed volume')
    res.update(verts=int(s['num_verts']), tris=int(s['num_tris']), weld=wc, signed_volume_units3=round(vol, 1))
    return res


def main():
    stems = ['vr_pistol', 'vr_shotgun', 'vr_chaingun', 'vr_rpg', 'vr_pipebomb', 'vr_shrinker', 'vr_devastator',
             'vr_tripbomb', 'vr_freezer', 'vr_expander', 'vr_boot', 'vr_duke', 'vr_duke_body', 'vr_detonator', 'vr_flamethrower']
    out = {}
    for st in stems:
        if (EXP / f'{st}.md3').is_file():
            out[st] = check(st)
            r = out[st]
            print(st, 'frames', r['frames'], 'surf', r['surfaces'], 'verts', r['verts'], 'tris', r['tris'],
                  'ratio', r['size_ratio_vs_v6'], 'ERR' if r['errors'] else 'ok', r['errors'][:2], len(r['warnings']), 'warnings')
    # Alien Armageddon held models (build_aa.py): v6's AA contract
    for md3 in sorted((EXP / 'aa').glob('*.md3')):
        st = f'aa/{md3.stem}'
        if not (V6 / 'exports/eduke32' / f'{st}.md3').is_file():
            out[st] = dict(file=f'exports/eduke32/{st}.md3', errors=['no v6 counterpart'], warnings=[])
            continue
        out[st] = r = check(st)
        if r['errors']:
            print(st, 'ERR', r['errors'][:3])
    # add-on reskins (build_recipes.py): the base weapon's v6 contract
    for md3 in sorted(EXP.glob('addons/*/vr_*.md3')):
        st = md3.relative_to(EXP).with_suffix('').as_posix()
        if not (V6 / 'exports/eduke32' / f'{md3.stem}.md3').is_file():
            out[st] = dict(file=f'exports/eduke32/{st}.md3', errors=['no v6 base weapon'], warnings=[])
            continue
        out[st] = r = check(st, md3.stem)
        # a held weapon's reskin needs its own solved hold (hold_<addon>_<weapon>, build_vr_def.py --addon)
        pose = f'hold_{md3.parent.name}_{md3.stem[3:]}'
        poses = json.loads((ROOT / 'metadata/hand_poses_flat.json').read_text())['poses']
        if md3.stem not in ('vr_boot', 'vr_duke', 'vr_duke_body', 'vr_duke_ik') and \
                any(not str(poses[s].get(pose, {}).get('frame', '')).startswith('weapon:') for s in ('left', 'right')):
            r['errors'].append(f'no solved hold {pose}')
        print(st, 'frames', r['frames'], 'verts', r['verts'], 'tris', r['tris'], 'ratio', r['size_ratio_vs_v6'],
              'ERR' if r['errors'] else 'ok', r['errors'][:2])
    print('aa models', sum(1 for k in out if k.startswith('aa/')), 'errors', sum(1 for k in out if k.startswith('aa/') and out[k]['errors']))
    # other games' weapons (recipes/<game>/, exports/eduke32/games/<game>/<name>.md3): the contract of the stock
    # weapon they are held like (the recipe's CONTRACT) and their own solved hold (hold_<game>_<name>)
    poses = json.loads((ROOT / 'metadata/hand_poses_flat.json').read_text())['poses']
    for md3 in sorted(EXP.glob('games/*/*.md3')):
        st = md3.relative_to(EXP).with_suffix('').as_posix()
        g, name = md3.parent.name, md3.stem
        if name == 'vr_boot':                   # a game overlay's foot (build_boot.py game=<game>): the boot contract
            out[st] = r = check(st, 'vr_boot', f'{g}_boot')
            print(st, 'verts', r['verts'], 'ERR' if r['errors'] else 'ok', r['errors'][:2])
            continue
        if name.startswith('vr_boot_'):          # a character's own foot (build_gear.py item=boot_<name>): the boot contract
            out[st] = r = check(st, 'vr_boot', f'{g}_gear_{name[3:]}')
            print(st, 'verts', r['verts'], 'ERR' if r['errors'] else 'ok', r['errors'][:2])
            continue
        if name == 'vr_shield':                  # worn gear (build_gear.py item=shield): one frame, its grip tag, a record
            m = read(md3)
            r = out[st] = dict(file=f'exports/eduke32/{st}.md3', bytes=m['size'], errors=[], warnings=[])
            if m['version'] != 15:
                r['errors'].append('version')
            if [f['name'] for f in m['frames']] != ['rest']:
                r['errors'].append('frames')
            if m['num_surfaces'] != 1:
                r['errors'].append('surfaces')
            if not m['tags'] or 'tag_grip' not in m['tags'][0]:
                r['errors'].append('no tag_grip')
            if not (ROOT / 'metadata/assets' / f'{g}_gear_shield.json').is_file():
                r['errors'].append('no record')
            print(st, 'ERR' if r['errors'] else 'ok', r['errors'][:2])
            continue
        rec_path = ROOT / 'metadata/assets' / f'{g}_{name}.json'
        import arsenal
        like = getattr(arsenal.catalog(g).get(name), 'CONTRACT', 'shotgun')
        recipe = Path(__file__).resolve().parent / 'recipes' / g / f'{name}.py'
        if recipe.is_file():
            import re
            hit = re.search(r"^CONTRACT\s*=\s*'([a-z_]+)'", recipe.read_text(), re.M)
            like = hit.group(1) if hit else like
        out[st] = r = check(st, f'vr_{like}', f'{g}_{name}')
        pose = f'hold_{g}_{name}'
        if any(not str(poses[sd].get(pose, {}).get('frame', '')).startswith('weapon:') for sd in ('left', 'right')):
            r['errors'].append(f'no solved hold {pose}')
        if not rec_path.is_file():
            r['errors'].append('no record')
        print(st, 'frames', r['frames'], 'verts', r['verts'], 'tris', r['tris'], 'ratio', r['size_ratio_vs_v6'],
              'ERR' if r['errors'] else 'ok', r['errors'][:2])
    # skinned hand shells (build_hands.py): the generic hands and every character's
    shells = sorted((EXP / 'hands').glob('vr_hand_*_shell*.md3')) + sorted((EXP / 'characters').glob('*/hands/vr_hand_*_shell.md3'))
    shells += sorted((EXP / 'games').glob('*/hands/**/vr_hand_*_shell.md3'))
    for md3 in shells:
        key = md3.relative_to(EXP).with_suffix('').as_posix()
        out[key] = r = check_hand(md3)
        print(key, 'verts', r.get('verts'), 'ERR' if r['errors'] else 'ok', r['errors'][:3])
    chars = ROOT / 'metadata/characters.json'
    if chars.is_file():
        info = json.loads(chars.read_text())
        bad = [f'{n}: {k} {e}' for n, c in info.items() for k, f in c.get('files', {}).items() for e, rel in f.items()
               if not (ROOT / rel).is_file()]
        out['characters.json'] = dict(file='metadata/characters.json', characters=sorted(info),
                                      pchar={n: c.get('pchar') for n, c in info.items()}, errors=bad, warnings=[])
    if (EXP / 'vr_duke_ik.md3').is_file() or (EXP / 'vr_duke.md3').is_file():
        import validate_duke                      # the skinned voxel Duke against v7's IK contract
        out.update(validate_duke.check_all(ROOT))
    # hand poses
    flat = json.loads((ROOT / 'metadata/hand_poses_flat.json').read_text())
    v6f = json.loads((V6 / 'metadata/hand_poses_flat.json').read_text())
    hp = dict(same_keys=sorted(flat) == sorted(v6f), same_joint_order=flat['joint_order'] == v6f['joint_order'],
              same_segments=flat['segments'] == v6f['segments'],
              same_pose_names={s: sorted(flat['poses'][s]) == sorted(v6f['poses'][s]) for s in ('left', 'right')},
              joints_ok=all(len(p['joints']) == 26 and all(len(j) == 7 for j in p['joints'])
                            for s in ('left', 'right') for p in flat['poses'][s].values()),
              replaced=[n for n in flat['poses']['right'] if flat['poses']['right'][n] != v6f['poses']['right'].get(n)])
    out['hand_poses_flat'] = hp
    print('hand_poses_flat', hp)
    (ROOT / 'metadata/validation.json').write_text(json.dumps(out, indent=1))


if __name__ == '__main__':
    main()
