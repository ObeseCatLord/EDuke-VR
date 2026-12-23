#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-only
"""Close the hands around the weapons they hold: refit a built model pack's hold poses against the solid models.

    fit_grips.py PACK.zip                       measure every hold (exit 1 when any is broken or loose)
    fit_grips.py PACK.zip --out NEW.zip         refit those holds and write the pack again
        [--poses hand_poses_flat.json]          also write the new poses into the asset tree's pose file
        [--assets metadata/assets]              the built models' records, for their trigger points
        [--sets base,aa,dt,...] [--only hold_x,hold_y] [--jobs 8] [--report report.json]

The rules (the user's, 2026-12-22):
  whole  fingers may sink into a weapon a little, but no piece of it may stick out through the skin. A digit is broken
         where the skin of its back is inside the weapon, thin parts included, or its bone is deeper than SINK, while
         the rest of the digit is in the open (a finger wholly inside a housing or guard is only hidden).
  closed the hand wraps the grip, it does not float beside it or pinch it: the palm is seated, the pads of the fingers
         touch and the thumb rests on the far side. A finger is loose when its nearest pad is more than LOOSE away.

  fire   the pad of the index finger is on the trigger's front face: the asset tree's trigger_author (--assets), or else
         the opening of the trigger guard found in the model. Weapons with neither are held with four fingers.
  human  every joint bends only as a hand's does: hinges in the fingers and the outer thumb joints, and a thumb base that
         swings within THUMB_RANGE and turns (pronates) only as it closes.

Each weapon is filled (signed distance, 1.5 mm grid). The hand moves as a whole by a few millimetres, each finger curls
until its pads meet the surface, and the thumb closes from the web behind the grip onto its far side.
"""
import argparse, io, json, os, re, struct, sys, zipfile
os.environ.setdefault('OMP_NUM_THREADS', '1')          # one process per hold; no threads inside
os.environ.setdefault('OPENBLAS_NUM_THREADS', '1')
from multiprocessing import Pool
from pathlib import Path
import numpy as np
sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parent))
import hands as H    # noqa: E402
import poses as PO   # noqa: E402

GRID = 0.0015
FLIP = np.array([1.0, -1, 1])                       # MD3 / rig positions <-> author space
THUMB = ['thumb_metacarpal', 'thumb_proximal', 'thumb_distal', 'thumb_tip']
CHAINS = {'thumb': [2, 3, 4, 5], 'index': [7, 8, 9, 10], 'middle': [12, 13, 14, 15], 'ring': [17, 18, 19, 20],
          'little': [22, 23, 24, 25]}
FINGERS = ['index', 'middle', 'ring', 'little']
RADIUS = H.HEIGHT['thumb'] * H.K * 500              # mm
# Bars pressed flat on a wall, not guns: held crosswise by the end, panel to the player, as Duke's own hands do it.
PLATES = ('hold_tripbomb', 'hold_vacation_tripbomb', 'hold_amc_shared_trip')
TILE_OFFSET = {'amc': 20400}                         # build_vr_def.py: the AMC build's models sit on moved tiles
# Long guns whose stock came out of the voxeliser far thicker (60-180 mm) than a hand closes round: thinned from the
# trigger back, then fitted. See slim_stock().
SLIM = tuple("""
hold_dt_lasergun hold_dt_bfg hold_dt_gauss hold_amc_james_abyssal hold_amc_mikko_panflute hold_amc_rusty_winchester
hold_amc_rusty_alof hold_amc_zaxtor_z_plasma_rpg hold_amc_rusty_overunder hold_amc_temp_m60 hold_amc_james_auto5
hold_amc_temp_plasma hold_amc_micky_stock hold_amc_highwire_rpkm hold_amc_highwire_ks23 hold_amc_rusty_autoshotgun
hold_amc_mikko_nail hold_amc_rosa_trench hold_amc_micky_kobra hold_amc_micky_mc_gauss_rifle hold_amc_temp_ak114
hold_amc_james_an94 hold_amc_highwire_akm hold_amc_maarten_crossbow hold_amc_sang_ppsh hold_amc_temp_mp40
hold_amc_temp_garand hold_amc_highwire_golden_triple hold_amc_wheaton_mp44
""".split())
STOCK = .044                                        # m: how thick a thinned stock is at the hand
PLATE_TAG = -.004                                   # m: where along the bar's thickness the controller sits
# Held in a fist: a gap in their shape is no trigger guard.
MELEE = re.compile(r'(axe|sword|blades?|saber|sabre|knife|dagger|katana|cutlass|guandao|_hammer|morningstar|staff|mop|talisman|tome|word|claw)$')
BALL = re.compile(r'(charge|pipebomb|bomb|grenade|detonator|mine|ball|turret|trap|manacle|claymore)s?$')     # held in the open hand
FLAT = 100                                          # degrees a finger bends in all; under this it lies along a gun's side
OFF_TRIGGER = 8.0                                   # mm: the index finger's pad this far from the trigger is not on it
BURIED = -12.0                                      # mm: a marked trigger deeper in the weapon than this is a wrong mark
SLIDE = .06                                         # m: the furthest a hand is slid to its trigger
REACH = 60.0                                        # mm: knuckle to trigger of an index finger that still bends
LOOSE = 5.0                                         # mm: a pad further than this from the weapon does not hold it
# On the forearm or a finger, not in the hand.
WORN = ('hold_mando_wrist', 'hold_vacation_shrinker', 'hold_vacation_expander')
THUMB_RANGE = {     # degrees from the open hand's thumb
    'flex': (-10, 55), 'spread': (-25, 35), 'turn': (-10, 50), 'middle': (-5, 60), 'tip': (-10, 75)}
SINK = -4.0                                         # mm: a digit's bone may be this deep in the weapon


# ---- pack files -------------------------------------------------------------------------------------------------
def pack_sets(z, prefix=''):
    """(name, rig file, def file) of every hand rig in the pack; add-on overlays are zips inside it."""
    names = z.namelist()
    if 'vrpack/hand-rig.txt' in names and 'vrpack.def' in names:
        yield prefix or 'base', 'vrpack/hand-rig.txt', 'vrpack.def', z
    if 'vrpack/hand-rig-aa.txt' in names and 'vrpack_aa.def' in names:
        yield 'aa', 'vrpack/hand-rig-aa.txt', 'vrpack_aa.def', z
    for n in names:
        if n.startswith('vrpack/addons/') and n.endswith('.zip'):
            yield from pack_sets(zipfile.ZipFile(io.BytesIO(z.read(n))), Path(n).stem)


def read_rig(text):
    poses, holds, cur = {}, {}, None
    for line in text.splitlines():
        w = line.split()
        if not w:
            continue
        if w[0] == 'pose':
            cur = poses.setdefault((int(w[1]), w[2]), [])
        elif cur is not None and len(cur) < 26 and len(w) == 7:
            cur.append([float(x) for x in w])
        elif w[0] == 'hold':
            holds.setdefault(w[2], int(w[1]))
    return poses, holds


def model_files(text):
    out = {}
    for m in re.finditer(r'model\s+"([^"]+)"(.*?)(?=\nmodel|\Z)', text, re.S):
        for t in re.findall(r'tile\s+(\d+)', m[2]):
            out.setdefault(int(t), m[1])
    return out


def md3_triangles(b):
    """First frame's triangles, author space, metres."""
    head = struct.unpack_from('<4si64s9i', b, 0)
    at, out = head[10], []
    for _ in range(head[6]):
        s = struct.unpack_from('<4s64s10i', b, at)
        nv, nt, ot, ov, end = s[5], s[6], s[7], s[10], s[11]
        v = np.frombuffer(b, '<i2', nv * 4, at + ov).reshape(-1, 4)[:, :3] / 64.0
        out.append(v[np.frombuffer(b, '<i4', nt * 3, at + ot).reshape(-1, 3)])
        at += end
    return np.concatenate(out) / 64.0 * FLIP


def turn_plate(b):
    """A bar modelled end-on, turned a quarter so it lies across the view; each palm tag goes to its own end."""
    b = bytearray(b)
    head = struct.unpack_from('<4si64s9i', b, 0)
    frames, tags, at_frames, at_tags, at = head[4], head[5], head[8], head[9], head[10]
    surfaces = []
    for _ in range(head[6]):
        s = struct.unpack_from('<4s64s10i', b, at)
        surfaces.append(np.frombuffer(b, '<i2', frames * s[5] * 4, at + s[10]).reshape(frames, s[5], 4))
        at += s[11]
    rest = np.concatenate([v[0, :, :3] for v in surfaces]) / 64.0          # MD3 units, y to the right
    lo, hi = rest.min(0), rest.max(0)
    if hi[1] - lo[1] > hi[0] - lo[0]:
        return bytes(b)                                                     # turned already
    centre, end, thick = (lo + hi) / 2, (hi[0] - lo[0]) / 2, (hi[1] - lo[1]) / 2
    for v in surfaces:
        x, y = v[..., 0].copy(), v[..., 1].copy()
        v[..., 0], v[..., 1] = y - round(centre[1] * 64), round(centre[0] * 64) - x
        n = v[..., 3].view('<u2')
        n[:] = (n & 0xff) | ((((n >> 8) - 64) & 0xff) << 8)                 # the normals' heading turns with it
    places = {'tag_muzzle': (thick, 0), 'tag_support': (0, 0), 'tag_grip': (PLATE_TAG * 64, end),
              'tag_palm_right': (PLATE_TAG * 64, end), 'tag_palm_left': (PLATE_TAG * 64, -end)}
    for i in range(frames * tags):
        o = at_tags + i * 112
        name = bytes(b[o:o + 64]).split(b'\0')[0].decode()
        x, y, z = struct.unpack_from('<3f', b, o + 64)
        x, y = places.get(name, (y - centre[1], centre[0] - x))
        struct.pack_into('<3f', b, o + 64, x, y, centre[2] if name in places else z)
    for f in range(frames):
        every = np.concatenate([v[f, :, :3] for v in surfaces]) / 64.0
        struct.pack_into('<10f', b, at_frames + f * 56, *every.min(0), *every.max(0), 0, 0, 0, float(np.linalg.norm(every, axis=1).max()))
    return bytes(b)


def plate_joints(joints, side, md3):
    """The hand to start from: the palm on the end of the bar, the knuckles just past its far face."""
    q = md3_triangles(md3).reshape(-1, 3)
    j = np.array(joints)
    want = np.array([PLATE_TAG - .021, (q[:, 1].max() + .010) * (1 if side else -1), (q[:, 2].min() + q[:, 2].max()) / 2])
    j[:, :3] += want - j[H.JI['palm'], :3]
    return j.tolist()


def slim_stock(b, joints, trigger=None):
    """The model with everything behind the trigger squeezed sideways to STOCK, blending into the receiver over 25 mm.

    The squeeze depends on x alone and every triangle is cut where its slope changes, so no seam opens; the frames
    share the first frame's squeeze. Returns the model, the factor (1 = thin enough already) and half its thickness (m)."""
    palm = matrices(joints, 1)['palm'][:3, 3]
    tris = md3_triangles(b)
    lo = np.array([palm[0] - .03, -.16, palm[2] - .05])
    field = solid_distance(tris, lo, np.array([palm[0] + .07, .16, palm[2] + .05]))
    widths = (field < 0).sum(1) * GRID
    width = float(np.percentile(widths[widths > .01], 75)) if (widths > .01).any() else 0
    if width < STOCK * 1.1:
        return b, 1.0, width / 2
    factor = max(STOCK / width, 1 / 3)                      # a very wide body stays recognisable
    front = palm[0] + .075
    if trigger is not None and abs(trigger[0] - front) < .07:
        front = max(front, trigger[0] + .01)
    knots = np.array([front, front + .025])
    head = list(struct.unpack_from('<4si64s9i', b, 0))
    frames, at, surfaces = head[4], head[10], []
    squeeze = lambda x: np.interp(x / 64 / 64, knots, (factor, 1.0))         # x in MD3 fixed point
    for _ in range(head[6]):
        s = struct.unpack_from('<4s64s10i', b, at)
        nv, nt = s[5], s[6]
        uv = np.frombuffer(b, '<f4', nv * 2, at + s[9]).reshape(-1, 2).astype(float)
        v = np.frombuffer(b, '<i2', frames * nv * 4, at + s[10]).reshape(frames, nv, 4)
        xyz, normals = v[..., :3].astype(float), v[..., 3]
        idx = np.frombuffer(b, '<i4', nt * 3, at + s[7]).reshape(-1, 3)
        pos, tex, nor = list(xyz.transpose(1, 0, 2)), list(uv), list(normals.T)
        middle = {}

        def cut(i, j, x):
            key = (min(i, j), max(i, j), x)
            if key not in middle:
                i, j = key[:2]
                t = (x - pos[i][0, 0]) / (pos[j][0, 0] - pos[i][0, 0])
                middle[key] = len(pos)
                pos.append(pos[i] + (pos[j] - pos[i]) * t)
                tex.append(tex[i] + (tex[j] - tex[i]) * t)
                nor.append(nor[i])
            return middle[key]
        faces = [tuple(f) for f in idx]
        for x in knots * 64 * 64:
            out = []
            for f in faces:
                side = [pos[i][0, 0] - x for i in f]
                if min(side) > -1 or max(side) < 1:
                    out.append(f)
                    continue
                parts = [[], []]
                for k in range(3):
                    i, j, a, c = f[k], f[(k + 1) % 3], side[k], side[(k + 1) % 3]
                    if a <= 0:
                        parts[0].append(i)
                    if a >= 0:
                        parts[1].append(i)
                    if a * c < 0:
                        m = cut(i, j, x)
                        parts[0].append(m)
                        parts[1].append(m)
                out += [(q[0], q[k], q[k + 1]) for q in parts for k in range(1, len(q) - 1)]
            faces = out
        xyz = np.array(pos).transpose(1, 0, 2)
        xyz[..., 1] *= squeeze(xyz[0, :, 0])
        shaders = b[at + s[8]:at + s[8] + s[4] * 68]
        body = struct.pack(f'<{len(faces) * 3}i', *np.array(faces).ravel()) + shaders + np.array(tex, '<f4').tobytes()
        o_uv = 108 + len(faces) * 12 + len(shaders)
        o_xyz = o_uv + len(tex) * 8
        packed = np.concatenate([np.rint(xyz).astype('<i2'), np.array(nor).T[..., None].astype('<i2')], 2).tobytes()
        surfaces.append(struct.pack('<4s64s10i', *s[:5], len(tex), len(faces), 108, 108 + len(faces) * 12, o_uv, o_xyz,
                                    o_xyz + len(packed)) + body + packed)
        at += s[11]
    front_part = bytearray(b[:head[10]])
    for i in range(frames * head[5]):
        o = head[9] + i * 112
        x, y = struct.unpack_from('<2f', front_part, o + 64)
        struct.pack_into('<f', front_part, o + 68, y * float(squeeze(x * 64)))
    whole = bytes(front_part) + b''.join(surfaces)
    return whole[:104] + struct.pack('<i', len(whole)) + whole[108:], factor, width * factor / 2


def slim_joints(joints, side, factor, half):
    """The hand moved in with the side of the stock, and out of it when it was buried: the palm on its own side."""
    j, out = np.array(joints), 1 if side else -1                           # MD3 y points right
    j[:, 1] += out * max(j[H.JI['palm'], 1] * out * factor, half + .010) - j[H.JI['palm'], 1]
    return j.tolist()


def solid_distance(tris, lo, hi):
    """Signed distance (mm, negative inside) on a grid: winding numbers along Y, then a distance transform."""
    from scipy.ndimage import distance_transform_edt
    n = np.ceil((hi - lo) / GRID).astype(int)
    xs = lo[0] + (np.arange(n[0]) + .5) * GRID + 1.1e-5
    zs = lo[2] + (np.arange(n[2]) + .5) * GRID + 1.3e-5
    cross = np.zeros((n[0], n[1] + 1, n[2]), np.int32)
    for a, b, c in tris:
        i0, i1 = np.searchsorted(xs, [min(a[0], b[0], c[0]), max(a[0], b[0], c[0])])
        k0, k1 = np.searchsorted(zs, [min(a[2], b[2], c[2]), max(a[2], b[2], c[2])])
        d = (b[0] - a[0]) * (c[2] - a[2]) - (c[0] - a[0]) * (b[2] - a[2])
        if i0 == i1 or k0 == k1 or abs(d) < 1e-14:
            continue
        gx, gz = np.meshgrid(xs[i0:i1], zs[k0:k1], indexing='ij')
        u = ((gx - a[0]) * (c[2] - a[2]) - (c[0] - a[0]) * (gz - a[2])) / d
        v = ((b[0] - a[0]) * (gz - a[2]) - (gx - a[0]) * (b[2] - a[2])) / d
        y = a[1] + u * (b[1] - a[1]) + v * (c[1] - a[1])
        j = np.clip(((y - lo[1]) / GRID + .5).astype(int), 0, n[1])
        i, k = np.nonzero((u >= 0) & (v >= 0) & (u + v <= 1))
        np.add.at(cross, (i0 + i, j[i, k], k0 + k), 1 if d > 0 else -1)
    solid = np.cumsum(cross, 1)[:, :-1] != 0
    if not solid.any():
        return np.full(solid.shape, 200.0)
    return (distance_transform_edt(~solid) - distance_transform_edt(solid)) * GRID * 1000


def sample(field, lo, points):
    i = np.clip(((points - lo) / GRID).astype(np.int32), 0, np.array(field.shape) - 1)
    return field[i[:, 0], i[:, 1], i[:, 2]]


def bones(joints, chain, n=9):
    p, t = np.asarray(joints)[chain, :3], np.linspace(0, 1, n)[:, None]
    return np.concatenate([p[i] + (p[i + 1] - p[i]) * t for i in range(len(chain) - 1)])


# ---- hands ------------------------------------------------------------------------------------------------------
def matrices(joints, side):
    """Rig joints (MD3 positions, controller-frame orientations) -> right-hand transforms in author space."""
    out = {}
    for name, i in H.JI.items():
        m = np.eye(4)
        m[:3, :3], m[:3, 3] = PO.A_W @ H.quat_to_R(joints[i][3:]), np.asarray(joints[i][:3]) * FLIP
        if side == 0:
            m[:3, :3], m[:3, 3] = PO.S_Y @ m[:3, :3] @ H.S_X, PO.S_Y @ m[:3, 3]
        out[name] = m
    return out


def records(mats, side):
    out = []
    for name in H.SHORT:
        r, p = mats[name][:3, :3], mats[name][:3, 3]
        if side == 0:
            r, p = PO.S_Y @ r @ H.S_X, PO.S_Y @ p
        out.append([round(float(x), 6) for x in list(p * FLIP) + list(H.quat(PO.A_W.T @ r))])
    return out


ANGLES = np.radians([-60, -30, 0, 30, 60])


def digit_points(chain, digit, n=9):
    """(3n, 6, 3): along a digit's bones, the bone itself and five points of the skin on its back (+Y of its joints)."""
    radius, t, out = H.HEIGHT[digit] * H.K / 2, np.linspace(0, 1, n), []
    for a, b in zip(chain, chain[1:]):
        line = a[:3, 3] + (b[:3, 3] - a[:3, 3]) * t[:, None]
        ring = radius * (np.sin(ANGLES)[:, None] * a[:3, 0] + np.cos(ANGLES)[:, None] * a[:3, 1])
        out.append(np.concatenate([line[:, None], line[:, None] + ring], 1))
    return np.concatenate(out)


def through(s):
    """Per sample along the digit, how far (mm) the weapon is through it: S = distances shaped (..., 6)."""
    return np.maximum(np.maximum(0, SINK - s[..., 0]), np.maximum(0, -s[..., 1:].min(-1)))


def hidden(field, lo, mats):
    """Digits wholly inside the weapon (a housing or a closed guard)."""
    return {c for c, ch in CHAINS.items() if (sample(field, lo, bones([mats[n][:3, 3] for n in H.SHORT], ch)) < 2).all()}


def broken(field, lo, mats, housed=None):
    """Samples of each digit where the weapon comes through while other parts of the digit show; 0 = whole."""
    out = {}
    for c, ch in CHAINS.items():
        s = sample(field, lo, digit_points([mats[H.SHORT[i]] for i in ch], c).reshape(-1, 3)).reshape(27, 6)
        out[c] = 0 if (s[:, 0] < 2).all() and (housed is None or c in housed) else int((through(s) > .75).sum())
    return out


def off_trigger(pad, trigger):
    """mm from the pad to the blade; up to 6 mm higher on it counts as on it (small guards push the finger up)."""
    d = (pad - trigger) * 1000
    d[..., 2] -= np.clip(d[..., 2], 0, 6)
    return np.linalg.norm(d, axis=-1)


def index_pad(distal, tip):
    """Where the index finger presses: on the palm side of its last bone (arrays of 4x4)."""
    return distal[..., :3, 3] * .4 + tip[..., :3, 3] * .6 - H.HEIGHT['index'] * H.K * .46 * distal[..., :3, 1]


def guard_opening(field, lo, mats):
    """A trigger point (metres) in the closed opening ahead of the grip, as seen from the side; None without one."""
    from scipy.ndimage import label
    palm = mats['palm']
    if -palm[0, 2] < .5:                                # fingers not toward the muzzle: a handle, not a pistol grip
        return None
    side = (field < 0).any(1)
    parts, n = label(~side)
    best = None
    edge = set(np.unique(np.concatenate([parts[0], parts[-1], parts[:, 0], parts[:, -1]])))
    for k in range(1, n + 1):
        i, j = np.nonzero(parts == k)
        area = len(i) * GRID * GRID * 1e4               # cm2
        if k in edge or not .8 < area < 25:
            continue
        x, z = lo[0] + (i + .5) * GRID, lo[2] + (j + .5) * GRID
        dx, dz = x.mean() - palm[0, 3], z.mean() - palm[2, 3]
        if .02 < dx < .12 and -.02 < dz < .07 and (best is None or dx < best[0]):
            row = np.abs(z - z.mean()) < .003
            x0 = x[row].min() if row.any() else x.min()
            solid = np.nonzero((field[min(int((x0 - lo[0]) / GRID) - 1, field.shape[0] - 1)] < 0).any(1))[0]
            y = lo[1] + (solid.mean() + .5) * GRID if len(solid) else 0.0
            best = dx, np.array([x0 + .004, y, z.mean()])
    return None if best is None else best[1]


def pads(s, digit):
    """Gap (mm) between the palm side of each bone of a digit and the weapon: S = distances at the bones (..., 27)."""
    g = s - H.HEIGHT[digit] * H.K * 500
    last = g[..., 21:26].mean(-1) if digit == 'thumb' else g[..., 19:27].min(-1)       # the thumb's pad, not its knuckle
    return np.stack([g[..., 2:9].min(-1), g[..., 10:18].min(-1), last], -1)


def palm_points(mats):
    out = []
    for f in FINGERS:
        a, b = mats[f + '_metacarpal'], mats[f + '_proximal']
        out += [a[:3, 3] + (b[:3, 3] - a[:3, 3]) * t - .013 * a[:3, 1] for t in (.35, .6, .85)]
    return np.array(out)


def loose(field, lo, mats, trigger=None):
    """Gap (mm) of each digit's nearest gripping pad and of the palm, where it is more than LOOSE; 0 = holds."""
    out = {}
    for c, ch in CHAINS.items():
        s = sample(field, lo, digit_points([mats[H.SHORT[i]] for i in ch], c)[:, 0])
        g = float(np.sort(pads(s, c)[1:])[0 if c == 'index' else 1])                       # both outer joints
        out[c] = round(g, 1) if g > LOOSE else 0
    g = float(np.median(sample(field, lo, palm_points(mats))))
    out['palm'] = round(g, 1) if g > 2 * LOOSE else 0
    out['joints'] = unnatural(mats)
    n = int(thumb_in_front(field, lo, digit_points([mats[H.SHORT[i]] for i in CHAINS['thumb']], 'thumb')[6::3, 0], -mats['palm'][:3, 2]))
    out['front'] = 5 * n if n > 3 else 0
    if trigger is not None:
        d = float(off_trigger(index_pad(mats['index_distal'], mats['index_tip']), trigger))
        out['trigger'], out['index'] = round(d, 1) if d > OFF_TRIGGER else 0, 0
    return out


SWAYS = (-24, -16, -8, 0, 8, 16)                     # sideways, index finger on a trigger
CURLS = np.array([(p, q, d) for p in range(0, 96, 8) for q in range(4, 109, 8) for d in (.3, .5, .7)], float)


def curls(mats, finger, sway=0):
    """Every curl of a finger (degrees at the knuckle and middle joint, share of the last), from its metacarpal."""
    names = [f'{finger}_{k}' for k in ('metacarpal', 'proximal', 'intermediate', 'distal', 'tip')]
    local = [np.linalg.inv(mats[a]) @ mats[b] for a, b in zip(names, names[1:])]
    bend = [np.degrees(np.arctan2(-l[2, 1], l[2, 2])) for l in local[:3]]           # how it is curled now
    chains, points = [], []
    for p, q, d in CURLS:
        m, chain = np.eye(4), []
        for l, now, a in zip(local, (*bend, 0), (p, q, q * d, 0)):
            m = m @ l @ H.T((H.rot('y', -sway) if not chain else np.eye(3)) @ H.rot('x', -(a - now)))
            chain.append(m)
        chains.append(chain)
        points.append(digit_points(chain, finger))
    return names[1:], np.array(chains), np.array(points), np.array([bend[0], bend[1]])


def thumb_angles(mats):
    """(flex, spread, turn, middle joint, last joint) in degrees and how far the two hinges leave their plane."""
    rel = [np.linalg.inv(H.LOCAL[b]) @ np.linalg.inv(mats[a]) @ mats[b] for a, b in zip(['palm'] + THUMB[:2], THUMB[:3])]
    m = rel[0]                                       # = Ry(-spread) Rx(-flex) Rz(turn), as hands.fk builds it
    flex = np.degrees(np.arcsin(np.clip(m[1, 2], -1, 1)))
    spread = np.degrees(np.arctan2(-m[0, 2], m[2, 2]))
    turn = np.degrees(np.arctan2(m[1, 0], m[1, 1]))
    hinge = [np.degrees(np.arctan2(-q[2, 1], q[2, 2])) for q in rel[1:]]
    skew = max(np.degrees(np.arccos(np.clip(q[0, 0], -1, 1))) for q in rel[1:])
    return np.array([flex, spread, turn, *hinge]), float(skew)


def bend(mats, finger):
    """Degrees between a finger's first and last bone."""
    a, b, c, d = (mats[f'{finger}_{k}'][:3, 3] for k in ('proximal', 'intermediate', 'distal', 'tip'))
    return float(np.degrees(np.arccos(np.clip((b - a) @ (d - c) / np.linalg.norm(b - a) / np.linalg.norm(d - c), -1, 1))))


def unnatural(mats):
    """Degrees by which the thumb leaves the human range (0 = a hand could do it)."""
    a, skew = thumb_angles(mats)
    over = [max(lo - x, x - hi, 0) for x, (lo, hi) in zip(a, THUMB_RANGE.values())]
    worst = max(*over, skew - 5)
    return round(float(worst)) if worst > 3 else 0


SHAPES = np.array([(f, s, w, m, d) for f in range(-10, 56, 13) for s in range(-25, 36, 12) for w in (-10, 5, 20, 35, 50)
                   for m in (-5, 12, 28, 44, 60) for d in (-10, 10, 30, 50, 72) if abs(w - .8 * f) <= 25], float)


def thumb_shape(x, root=None):
    w = H.fk({THUMB[0]: tuple(x[:3]), THUMB[1]: (x[3], 0.), THUMB[2]: (x[4], 0.)}, root)
    return np.array([w[k] for k in THUMB])


_THUMBS = None


def thumb_in_front(field, lo, points, way):
    """How many of a thumb's seven outer points have the weapon behind them: it went round the front with the fingers."""
    behind = [sample(field, lo, (points - way * d).reshape(-1, 3)).reshape(points.shape[:-1]) for d in (.015, .03, .045)]
    return (np.stack(behind, -1) < 0).any(-1).sum(-1)


def thumb_table():
    """Every thumb a hand can make, in the palm's frame: joints and sample points."""
    global _THUMBS
    if _THUMBS is None:
        joints = np.array([thumb_shape(x) for x in SHAPES])
        _THUMBS = joints, np.array([digit_points(j, 'thumb') for j in joints])
    return _THUMBS


def thumb_cost(field, lo, root, shapes, joints, points, across, up, fore, far, housed, plate=False, fingers=None):
    pts = points @ root[:3, :3].T + root[:3, 3]
    s = sample(field, lo, pts.reshape(-1, 3)).reshape(len(points), 27, 6)
    c = 5 * (np.minimum(through(s), 10) ** 2).sum(1)
    if 'thumb' not in housed:
        c += 60 * np.maximum(0, 9 - (s[:, 9:, 3] > 0).sum(1)) + 600 * (s[:, 9:, 3] < 0).all(1)     # its back shows
    want = np.concatenate([np.linspace(.1, .55, 9), np.full(18, .6)]) * RADIUS
    c += .5 * (np.maximum(0, want - np.maximum(s[..., 0], -10)) ** 2).sum(1)
    g = np.minimum(np.maximum(0, pads(s[..., 0], 'thumb') - 1), 25)
    c += g ** 2 @ ((0, 1., 40.) if plate else (0, 1., 5.))                                                           # it presses on the weapon
    p = (pts[:, [9, 18, 26], 0] - root[:3, 3]) * 1000
    c += 1.5 * (np.clip(far - p[:, 2] @ across, 0, 40) ** 2) + .5 * (np.clip(far - 6 - p[:, 1] @ across, 0, 40) ** 2)                              # on the far side
    rise = p @ up
    low, high = (-5, 22) if plate else (24, 60)                                          # on the bar's face, or above the fingers
    c += .8 * (np.maximum(0, rise[:, plate:] - high) ** 2).sum(1) + .8 * (np.maximum(0, low - rise[:, 1:]) ** 2).sum(1)
    last = root[:3, :3] @ joints[:, 2, :3, :3]
    c += 130 * (1 + last[:, :, 2] @ fore) + 60 * np.maximum(0, .3 - last[:, :, 1] @ (root[:3, 2] if plate else across))     # tip forward, pad to the palm
    way = -root[:3, 2]                                                                   # opposed to the fingers: never the weapon behind it
    c += 90 * (in_front := thumb_in_front(field, lo, pts[:, 6::3, 0], way)) + 600 * (in_front > 3)
    f, w = shapes[:, 0], shapes[:, 2]
    c += .01 * (f - 25) ** 2 + .01 * (shapes[:, 1] - 5) ** 2 + .03 * (w - .8 * f) ** 2 + .015 * (shapes[:, 3] - 20) ** 2 + .015 * (shapes[:, 4] - 20) ** 2
    if fingers is not None:
        d = np.linalg.norm(pts[:, 9::2, 0][:, :, None] - fingers[None, None], axis=3) * 1000
        c += (np.maximum(0, 19 - d) ** 2).sum((1, 2))
    return c


def close_finger(field, lo, base, table, digit, beside, housed, trigger=None, fist=175, flat=0):
    """The curl that wraps a finger round the weapon without breaking it: (index, cost)."""
    _, chains, points, now = table
    at = points @ base[:3, :3].T + base[:3, 3]
    s = sample(field, lo, at.reshape(-1, 3)).reshape(len(CURLS), 27, 6)
    out = np.minimum(through(s), 8) ** 2
    if trigger is not None:                                                               # the blade itself may dent the pad
        out = out * (np.linalg.norm(at[:, :, 0] - trigger, axis=2) > .014)
        d = off_trigger(index_pad(base @ chains[:, 2], base @ chains[:, 3]), trigger)
        c = 2.5 * out.sum(1) + 1.6 * np.minimum(d, 60) ** 2 + .004 * (CURLS[:, 1] - 45) ** 2
        c += 60 * np.maximum(0, .2 + (base @ chains[:, 2])[:, 0, 1] * -1)                 # its pad faces back at the blade
        i = int(c.argmin())
        return i, float(c[i])
    out = out.sum(1)
    c = 4 * out
    if digit in housed:
        c = np.where((s[..., 0] < 2).all(1), np.minimum(c, 150), c)                       # stays in its housing: poor, not broken
    if digit == 'index':
        c += .03 * np.maximum(0, 115 - CURLS[:, 0] - CURLS[:, 1] * (1 + CURLS[:, 2])) ** 2     # on the trigger, not pointing
    else:
        c += .03 * np.maximum(0, fist - CURLS[:, 0] - CURLS[:, 1] * (1 + CURLS[:, 2])) ** 2     # a closed hand, not a pinch
    if flat:                                            # round a solid grip (or into a solid guard) it may sink in, but comes out beyond
        c = np.minimum(c, 900) + 4 * np.maximum(0, flat + 8 - CURLS[:, 0] - CURLS[:, 1] * (1 + CURLS[:, 2])) ** 2
    g = np.minimum(np.maximum(0, pads(s[..., 0], digit) - 1), 25)
    c = c + g ** 2 @ ((.3, .5, 1.) if digit == 'index' else (.6, 1.5, 1.5))
    c += .01 * ((CURLS[:, :2] - now) ** 2).sum(1) + .006 * (CURLS[:, 1] - CURLS[:, 0] - 10) ** 2
    if beside is not None:
        c += .03 * ((CURLS[:, :2] - CURLS[beside, :2]) ** 2).sum(1)                       # neighbours lie together
    i = int(c.argmin())
    return i, float(c[i])


def slides(mats):
    """The two ways a hand slides along what it holds: the fingers' way and up the grip."""
    return np.stack([-mats['palm'][:3, 2], -mats['palm'][:3, 0]])


def to_trigger(mats, trigger):
    """How far (m) to slide the hand, that way and up, for the index finger to lie level with the trigger and bend on it."""
    if trigger is None:
        return np.zeros(2)
    way = slides(mats) @ (trigger - mats['index_proximal'][:3, 3]) - np.array([.050, -.004])
    return way if np.abs(way).max() <= SLIDE else np.zeros(2)


def setup(job):
    name, hold, side, md3, joints, trigger = job
    tris, mats = md3_triangles(md3), matrices(joints, side)
    if side == 0:
        tris = tris * FLIP
    pos = np.array([mats[n][:3, 3] for n in H.SHORT])
    if trigger is not None:
        trigger = np.array(trigger, float) * ((1, 1, 1) if side else FLIP)
    reach = np.abs(to_trigger(mats, trigger) @ slides(mats))
    lo, hi = pos.min(0) - .07 - reach, pos.max(0) + .07 + reach
    field = solid_distance(tris, lo, hi)
    if hold in PLATES or trigger is None and MELEE.search(hold):
        trigger = None
    elif trigger is None or float(sample(field, lo, trigger[None])[0]) < BURIED:
        trigger = guard_opening(field, lo, mats)
    return mats, pos, lo, field, trigger


def measure(job):
    mats, pos, lo, field, trigger = setup(job)
    return job[0], job[1], job[2], broken(field, lo, mats), loose(field, lo, mats, trigger)


def axis_turn(axis, degrees):
    x, y, z = axis / np.linalg.norm(axis)
    k, a = np.array([[0, -z, y], [z, 0, -x], [-y, x, 0]]), np.radians(degrees)
    return np.eye(3) + np.sin(a) * k + (1 - np.cos(a)) * k @ k


def refit(job):
    mats, pos, lo, field, trigger = setup(job)
    before = broken(field, lo, mats)
    slack, housed = loose(field, lo, mats, trigger), hidden(field, lo, mats)
    plate = job[1] in PLATES
    if job[1] in WORN or not plate and job[1] not in SLIM and not (any(before.values()) or any(slack.values())):
        return job[0], job[1], job[2], (before, slack), None, None
    palm = mats['palm']
    across, up, ahead = -palm[:3, 1], -palm[:3, 0], -palm[:3, 2]      # out of the palm, toward the index, the fingers' way
    fore = np.array([1.0, 0, 0]) if ahead[0] > -.3 else ahead         # the muzzle's way, for any hand not turned back
    flat = 0 if plate or MELEE.search(job[1]) or BALL.search(job[1]) else FLAT
    tables = {f: curls(mats, f) for f in FINGERS}
    pulls = [curls(mats, 'index', a) for a in SWAYS] if trigger is not None else []
    # The far face of what is held, just above the index finger and along it.
    probe = palm[:3, 3] + np.linspace(0, .09, 46)[:, None] * across
    faces = []
    for v in (.02, .03, .04):
        for w in (-.01, .005, .02):
            s = sample(field, lo, probe + up * v + ahead * w)
            if (s < 0).any():
                faces.append(np.nonzero(s < 0)[0].max() * 2.0)
    far = min(48.0, float(np.median(faces)) + 9 if faces else 40.0)
    if plate:
        far = 40.0
    along = across if plate else fore                                    # where the thumb points: over the panel, or to the muzzle
    joints, points = thumb_table()
    seat = min(30.0, max(0.0, float(np.median(sample(field, lo, palm_points(mats)))) - 2))        # how far the palm floats
    near, high = (float(round(v * 1000)) for v in to_trigger(mats, trigger))
    near, high = (near if abs(near) > 12 else 0.0), (high if abs(high) > 8 else 0.0)
    places = []
    pivot = palm[:3, 3] + across * (far / 2000 + .008)            # inside the handle: the hand turns round it
    for yaw in (-36, -24, -12, 0, 12, 24, 36):
        turn = np.eye(4)
        turn[:3, :3] = axis_turn(up, yaw)
        for ahead_by in (-18, -12, -6, 0, 6, 12) + ((near,) if near else ()):
            for out in sorted({-5, 0, 5, 10, round(seat), round(seat / 2)}):
                for rise in (-8, 0, 8) + ((high / 2, high) if high else ()):
                    move = np.eye(4)
                    move[:3, :3] = turn[:3, :3]
                    move[:3, 3] = pivot - turn[:3, :3] @ pivot + (ahead * ahead_by + across * out + up * rise) / 1000
                    p = sample(field, lo, palm_points({n: move @ m for n, m in mats.items()}))
                    e = .12 * (min(ahead_by ** 2, (ahead_by - near) ** 2) + (out - seat) ** 2 * .5 + min(rise ** 2, (rise - high) ** 2)) + .02 * yaw ** 2
                    if trigger is not None:                                               # the trigger within the bent finger's reach
                        knuckle = (move @ mats['index_proximal'])[:3, 3]
                        e += max(0.0, float(np.linalg.norm(knuckle - trigger)) * 1000 - REACH) ** 2
                    points_to = turn[:3, :3] @ ahead
                    e += 500 * (1 - float(points_to @ fore))                              # the forearm behind the barrel
                    if fore[0] == 1:
                        e += 4000 * max(0.0, -.05 - float(points_to[1])) ** 2             # not across to the other side
                    e += 2 * max(0.0, float(np.median(p)) - 2) ** 2 + 3 * float((np.maximum(0, -4 - p) ** 2).mean())
                    places.append((e, len(places), move))
    places.sort(key=lambda o: o[:2])
    options = []
    for effort, n_, move in places[:260]:
        w0 = {n: move @ m for n, m in mats.items()}
        beside = None
        for f in ('middle', 'ring', 'little', 'index'):
            base = w0[f + '_metacarpal']
            table = tables[f]
            if f == 'index' and pulls:
                (i, c), table = min(((close_finger(field, lo, base, q, f, None, housed, trigger), q) for q in pulls), key=lambda o: o[0][1])
            else:
                i, c = close_finger(field, lo, base, table, f, None if f == 'index' else beside, housed, fist=110 if plate else 175, flat=flat)
            effort += c
            beside = i
            for n, m in zip(table[0], table[1][i]):
                w0[n] = base @ m
        c = thumb_cost(field, lo, w0['palm'], SHAPES, joints, points, across, up, along, far, housed, plate)
        options.append((effort + float(c.min()), n_, effort, w0))
    options.sort(key=lambda o: o[:2])
    best = None
    for _, _, effort, w0 in options[:12]:
        root = w0['palm']
        fingers = np.concatenate([bones(np.array([w0[n][:3, 3] for n in H.SHORT]), CHAINS[f], 5) for f in FINGERS])
        rest = (across, up, along, far, housed, plate, fingers)
        shapes, js, ps = SHAPES, joints, points
        step = np.array([5., 5.5, 7.5, 8, 10])
        for _ in range(3):                              # the grid's best, then finer round it
            c = thumb_cost(field, lo, root, shapes, js, ps, *rest)
            x, cost = shapes[c.argmin()], float(c.min())
            if best is None or effort + cost < best[0]:
                best = (effort + cost, {**w0, **dict(zip(THUMB, root @ js[c.argmin()]))})
            around = np.array(np.meshgrid(*[(-1, 0, 1)] * 5)).reshape(5, -1).T * step
            shapes = np.clip(x + around, *np.array(list(THUMB_RANGE.values()), float).T)
            js = np.array([thumb_shape(y) for y in shapes])
            ps = np.array([digit_points(j, 'thumb') for j in js])
            step /= 2
    new = best[1]
    after, tight = broken(field, lo, new, housed), loose(field, lo, new, trigger)
    if flat:
        for s, m in ((slack, mats), (tight, new)):
            s['flat'] = round(max(0.0, flat - np.mean([bend(m, f) for f in FINGERS[1:]])), 1)
    score = lambda b, s: sum(b.values()) + .5 * sum(min(v, 25) for v in s.values())
    good = plate or job[1] in SLIM or score(after, tight) < .8 * score(before, slack)
    return job[0], job[1], job[2], (before, slack), (after, tight), records(new, job[2]) if good else None


def faults(result):
    b, s = result
    return ' '.join([f'{k}:through{v}' for k, v in b.items() if v] + [f'{k}:loose{v:.0f}' if k not in ('joints', 'trigger', 'front', 'flat') else f'index:{v:.0f}mm-off-trigger' if k == 'trigger' else 'thumb:round-the-front' if k == 'front' else f'fingers:flat{v:.0f}' if k == 'flat' else f'thumb:bent{v}' for k, v in s.items() if v]) or 'good'


# ---- writing ----------------------------------------------------------------------------------------------------
def rewrite(z, new, models, prefix=''):
    """The pack's bytes with the poses of NEW {(set, side, hold): 26 joints} in its rigs."""
    out = io.BytesIO()
    with zipfile.ZipFile(out, 'w') as o:
        for item in z.infolist():
            data = z.read(item)
            name = {'vrpack/hand-rig.txt': prefix or 'base', 'vrpack/hand-rig-aa.txt': 'aa'}.get(item.filename)
            if item.filename.startswith('vrpack/addons/') and item.filename.endswith('.zip'):
                data = rewrite(zipfile.ZipFile(io.BytesIO(data)), new, models, Path(item.filename).stem)
            elif any((s, item.filename) in models for s in ([prefix] if prefix else ['base', 'aa'])):
                data = next(models[(s, item.filename)] for s in ([prefix] if prefix else ['base', 'aa']) if (s, item.filename) in models)
            elif name:
                lines, result, i = data.decode().split('\n'), [], 0
                while i < len(lines):
                    w = lines[i].split()
                    result.append(lines[i])
                    joints = new.get((name, int(w[1]), w[2])) if len(w) == 4 and w[0] == 'pose' else None
                    if joints:
                        result += [' '.join(f'{x:.6f}' for x in q) for q in joints]
                        i += 26
                    i += 1
                data = '\n'.join(result).encode()
            o.writestr(item, data, compress_type=item.compress_type)
    return out.getvalue()


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('pack', type=Path)
    p.add_argument('--out', type=Path)
    p.add_argument('--poses', type=Path)
    p.add_argument('--assets', type=Path)
    p.add_argument('--sets')
    p.add_argument('--only')
    p.add_argument('--jobs', type=int, default=8)
    p.add_argument('--report', type=Path)
    a = p.parse_args()
    jobs, own, triggers, models = [], {}, {}, {}
    for f in a.assets.glob('*.json') if a.assets else []:
        record = json.loads(f.read_text())
        if isinstance(record, dict) and record.get('trigger_author'):
            triggers[f.stem] = record['trigger_author']
    with zipfile.ZipFile(a.pack) as z:
        for name, rig, definition, src in pack_sets(z):
            if a.sets and name not in a.sets.split(','):
                continue
            poses, holds = read_rig(src.read(rig).decode())
            files = model_files(src.read(definition).decode())
            for hold, tile in holds.items():
                if a.only and hold not in a.only.split(','):
                    continue
                if tile < 50000:
                    tile += TILE_OFFSET.get(name, 0)
                where = next((s for s in (src, z) if files.get(tile) in s.namelist()), None)      # or the base set's model
                if where is None:
                    print(f'{name} {hold}: no model on tile {tile}')
                    continue
                model = where.read(files[tile])
                turned = turn_plate(model) if hold in PLATES and a.out else model
                trigger = triggers.get(hold[5:]) or triggers.get(f'{name}_{hold[5:]}')
                factor, half = 1, 0
                if hold in SLIM and a.out and len(poses.get((1, hold), [])) == 26:
                    turned, factor, half = slim_stock(model, poses[(1, hold)], trigger)
                if turned != model:
                    models[(name, files[tile])] = turned
                for side in (1, 0):
                    if len(poses.get((side, hold), [])) == 26:
                        joints = poses[(side, hold)]
                        if turned != model:
                            joints = plate_joints(joints, side, turned) if hold in PLATES else slim_joints(joints, side, factor, half)
                        jobs.append((name, hold, side, turned, joints, trigger))
        same = {}        # sets share weapons: fit each once
        for j in jobs:
            same.setdefault(hash((j[2], j[3], str(j[4:]))), []).append(j)
        jobs = [g[0] for g in same.values()]
        twins = {g[0][:3]: [j[:3] for j in g] for g in same.values()}
        with Pool(min(a.jobs, max(1, len(jobs)))) as pool:
            if not a.out:
                rows = pool.map(measure, jobs, chunksize=2)
                bad = [r for r in rows if r[1] not in WORN and (any(r[3].values()) or any(r[4].values()))]
                for r in bad:
                    print(f"{r[0]:10s} {'LR'[r[2]]} {r[1]:32s} {faults(r[3:5])}")
                print(f'{len(rows)} different poses: {sum(any(r[3].values()) for r in bad)} broken, {sum(any(v for k, v in r[4].items() if k != "joints") for r in bad)} loose, '
                      f'{sum(r[4]["joints"] > 0 for r in bad)} with an unnatural thumb')
                return 1 if bad else 0
            new, rows = {}, []
            for name, hold, side, before, after, joints in pool.imap_unordered(refit, jobs):
                rows.append([name, hold, side, before, after, joints is not None])
                if joints:
                    for n, h, s in twins[(name, hold, side)]:
                        new[(n, s, h)] = joints
                    own.setdefault((side, hold), joints)
                if after:
                    print(f"{name:10s} {'LR'[side]} {hold:32s} {faults(before)}  =>  {faults(after)}{'' if joints else '  KEPT AS IT WAS'}", flush=True)
        a.out.write_bytes(rewrite(z, new, models))
    if a.report:
        a.report.write_text(json.dumps(sorted(rows), indent=1))
    if a.poses:
        flat = json.loads(a.poses.read_text())
        for (side, hold), joints in own.items():
            record = flat['poses'][('left', 'right')[side]].get(hold)
            if record:
                record['joints'] = joints
        a.poses.write_text(json.dumps(flat, indent=1))
    print(f'{len(new)} poses refitted -> {a.out}')
    return 0


if __name__ == '__main__':
    sys.exit(main())
