#!/usr/bin/env python3
"""Voxel hands: the generic Duke shells and one pair per Alien Armageddon character.

python3 -I build_hands.py [chars=duke|all|duke,bombshell,...|shelly] [wrist=1]

chars=shelly: Ion Fury's Shelly, the hands of the Ion Fury overlay (exports/eduke32/games/fury/hands, record
metadata/assets/fury_hands.json).

The Alien Armageddon characters are experimental and paused (build_voxel_pack.py --aa-experimental).

Source: v7-original/exports/eduke32/hands/vr_hand_right_shell{,_wrist}.md3/.skin, the single-shell hand
vr.cpp's skinHandShell poses (one surface, frame `bind`, every vertex on <= 2 joints with its position in each
joint's local frame, model units; up to 16384 vertices). Per character:

 1. reshape the smooth v7 shell in its joint frames (same skeleton, so skinning and the holds still work):
    finger width and depth, the back of the hand (the palm side is kept, so a hold's finger contact is
    unchanged), palm width (fingers move in with it), wrist and a smoothly tapered forearm / sleeve, rounded
    fingertips; then offsets along the normals for plates, cuffs and bangles. Duke stays chunky, with the
    forearm taper of Voxel Duke's own forearm gibs; Bombshell is slender (narrower palm and wrist, slimmer
    normal-length fingers); Mando has a bulky glove with a knuckle plate and a blue armour sleeve with soft
    folds; Wes has big gloves and a heavy coat sleeve with a folded cuff and straps; Dea Nova has opera
    gloves, an olive forearm and two bangles.
 2. voxelise that shape in the bind pose (2.5-4.5 mm: the finest that fits the vertex cap; the forearm is
    decided per 2x2x2 block), one closed shell, a rounded knuckle block at each strongly bending joint,
    touching fingers pulled one voxel apart.
 3. rigid per-bone skin: each voxel belongs to one joint (the nearest bind-pose bone segment among the
    joints whose plane it lies past); a vertex's two joints and weight come from the voxels within two voxels
    of it (100 % inside a bone, 75/25 then 50/50 across a joint), and cells in a joint's blend zone mesh as
    single voxels so the bend shows as a short smooth stretch.
 4. colour every voxel by region (glove / skin / nail / knuckle plate / seam / cuff / sleeve / fold / strap /
    bangle) in five clean light bands from the surface normal, glossy highlight streaks on glove leather.
    Duke's skin is the ramp of Voxel Duke's own skin voxels (forearm gibs and the standing Duke, read from
    the mod at build time); the AA characters' colours are constants chosen by looking at their AA HUD hand
    sprites (no sprite pixels are read).
The left hand is the exact mirror of the right (as in v7).

Writes exports/eduke32/hands/vr_hand_<side>_shell.* (Duke; _wrist with wrist=1) and metadata/assets/duke_hands.json;
with AA characters also exports/eduke32/characters/<name>/hands/vr_hand_<side>_shell.* and metadata/characters.json.
"""
import json, os, sys
from pathlib import Path
import numpy as np

HERE = Path(__file__).resolve().parent
ROOT = Path(os.environ.get('EDUKE32_VOXEL_PACK', HERE.parent))
ASSETS = Path(os.environ.get('EDUKE32_VR_ASSETS', ROOT.parent))
sys.path.insert(0, str(HERE))
from md3np import read  # noqa: E402
from md3io import write_md3  # noqa: E402
from voxmesh import signed_volume, weld_check, save_png  # noqa: E402
from voxelise import umeyama  # noqa: E402
from kitbash import nearest_index  # noqa: E402
from kvx import read_kvx  # noqa: E402

SRC = ASSETS / 'v7-original' / 'exports' / 'eduke32' / 'hands'
EXP = ROOT / 'exports' / 'eduke32'
FINGER = {7: 'index', 8: 'index', 9: 'index', 12: 'middle', 13: 'middle', 14: 'middle',
          17: 'ring', 18: 'ring', 19: 'ring', 22: 'little', 23: 'little', 24: 'little',
          2: 'thumb', 3: 'thumb', 4: 'thumb'}
DISTAL = {4, 9, 14, 19, 24}
PROXIMAL = {7, 12, 17, 22, 3}
KNUCKLE_X = {'index': -0.026 * 1.12, 'middle': -0.007 * 1.12, 'ring': 0.012 * 1.12, 'little': 0.029 * 1.12, 'thumb': 0.0}
U = 64.0                             # model units per metre

# ---- per-character shape (scale factors; lengths in metres) and colour ramps (dark, mid, light).
# Colours: chosen by looking at / measuring AA 5.66's first-person HUD hand sprites (Duke 2564/2565/2571,
# Bombshell 7679/7778/7779, Wes 19456/19459/19461, Mando 20711/20713/20714, Dea Nova 21973/22004), then
# snapped to the Duke Nukem 3D palette. Only these constants are used; the builder never reads AA.
# Duke: a five-step skin ramp, the 8/27/50/73/92 % brightness skin pixels of his own HUD hands (DUKE3D.GRP 2563-2565
# open hand, 2570-2572 fist on the detonator; measured once, constants only), used when the pack has no Voxel Duke
SKIN_DUKE = ((121, 68, 44), (153, 101, 68), (174, 125, 89), (186, 145, 105), (206, 174, 129))
NAIL_DUKE = ((174, 125, 89), (186, 145, 105), (200, 165, 125), (212, 180, 140), (224, 196, 160))
CHARS = {
    'duke': dict(pchar=0, label='Duke Nukem', look='bare, chunky tanned hands and forearms (AA Duke HUD)',
                 shape=dict(), regions=dict(hand=SKIN_DUKE, nail=NAIL_DUKE,
                                            forearm=SKIN_DUKE, cuff=SKIN_DUKE)),
    # Alien Armageddon's characters: proportions measured on their AA HUD hands (armprof: widths across the
    # wrist-knuckle axis in units of that length L; palm / wrist / forearm compared with Duke's shell, palm 0.96 L,
    # wrist 0.80 L, forearm one L up 1.14 L) and five-step ramps: the 8/27/50/73/92 % brightness pixels of each region
    # in those tiles (measured once; constants only, nothing of AA is read).
    'bombshell': dict(pchar=1, label='Bombshell (Shelly)',
                      look='the same slender woman as Ion Fury\'s Shelly in her AA kit (HUD 7679, 7778, 7779): black '
                           'leather gloves to the wrist with a grey seam on the back and a thin rolled cuff, a bare '
                           'tan forearm, slim all the way to the elbow (7778: palm 0.93 L, wrist cuff 0.76 L, bare '
                           'forearm by the wrist 0.49 L)',
                      shape=dict(palm_w=0.76, palm_back=0.76, palm_front=0.88, finger_w=0.74, finger_back=0.78,
                                 finger_front=0.90, thumb_w=0.76, wrist=0.63, forearm=0.54, elbow=0.97,
                                 bands=[(0.000, 0.016, 0.0)]),
                      regions=dict(hand=((8, 8, 8), (16, 14, 14), (24, 22, 20), (36, 32, 28), (56, 52, 48)),
                                   seam=((40, 38, 36), (52, 48, 44), (64, 60, 56), (76, 72, 68), (96, 92, 88)),
                                   cuff=((10, 10, 10), (20, 18, 18), (32, 28, 24), (44, 40, 36), (64, 60, 56)),
                                   forearm=((141, 85, 56), (165, 109, 72), (182, 133, 97), (215, 152, 106), (238, 174, 141)))),
    'wes': dict(pchar=2, label='Wes',
                look='big male hands in rough charcoal gloves; heavy dark coat sleeve with a folded cuff and two straps '
                     '(HUD 19456-19461: the gloves as wide as the coat cuff, the coat wider still)',
                shape=dict(palm_w=1.06, palm_back=1.10, finger_w=1.06, finger_back=1.10, thumb_w=1.06, wrist=1.25,
                           forearm=1.40, bands=[(0.010, 0.040, 0.006), (0.075, 0.087, 0.003), (0.140, 0.152, 0.003)]),
                regions=dict(hand=((10, 10, 6), (16, 16, 16), (32, 28, 24), (48, 44, 40), (72, 64, 56)),
                             cuff=((12, 12, 10), (20, 18, 16), (36, 32, 28), (50, 46, 42), (70, 64, 56)),
                             forearm=((10, 10, 8), (18, 16, 14), (30, 28, 24), (44, 40, 36), (64, 58, 52)),
                             strap=((40, 30, 26), (48, 36, 32), (72, 60, 48), (89, 80, 80), (97, 85, 72)))),
    'mando': dict(pchar=3, label='Mando',
                  look='armoured soldier: bulky black tactical gloves with a raised dark-grey knuckle plate, a blue '
                       'armour sleeve whose cuff is wider than the glove (HUD 20714: palm 0.89 L, the sleeve at the '
                       'wrist 1.38 L), soft darker-blue folds',
                  shape=dict(palm_w=1.08, palm_back=1.18, finger_w=1.08, finger_back=1.14, thumb_w=1.08, wrist=1.30,
                             forearm=1.32, bands=[(0.000, 0.030, 0.004)],
                             folds=[(0.045, 0.007), (0.095, 0.007), (0.150, 0.007)]),
                  regions=dict(hand=((8, 8, 8), (14, 12, 10), (20, 20, 20), (32, 32, 32), (48, 44, 40)),
                               armour=((24, 24, 28), (34, 36, 42), (48, 50, 58), (58, 60, 68), (70, 72, 80)),
                               plate_edge=((84, 86, 94), (90, 92, 100), (96, 98, 106), (104, 106, 114), (116, 118, 126)),
                               cuff=((24, 32, 56), (32, 40, 76), (32, 44, 85), (40, 52, 97), (56, 68, 125)),
                               forearm=((24, 32, 56), (32, 40, 76), (32, 44, 85), (40, 52, 97), (56, 68, 125)),
                               fold=((16, 20, 40), (20, 26, 52), (24, 32, 60), (30, 38, 72), (40, 50, 90)))),
    'deanova': dict(pchar=4, label='Dea Nova',
                    look='slim alien woman: long black opera gloves over the hand and wrist (flared at the wrist), '
                         'lime-olive skin on the forearm, two stacked orange bangles (HUD 21973, 22004: palm 1.15 L, '
                         'glove at the wrist 1.08 L)',
                    shape=dict(palm_w=0.78, palm_back=0.78, palm_front=0.90, finger_w=0.76, finger_back=0.80,
                               finger_front=0.92, thumb_w=0.78, wrist=0.65, forearm=0.56, elbow=0.97,
                               bands=[(0.068, 0.078, 0.005), (0.081, 0.091, 0.005)]),
                    regions=dict(hand=((6, 6, 6), (16, 12, 16), (24, 24, 24), (32, 32, 32), (56, 52, 48)),
                                 cuff=((6, 6, 6), (16, 12, 16), (24, 24, 24), (32, 32, 32), (56, 52, 48)),
                                 forearm=((56, 64, 36), (109, 117, 64), (145, 174, 89), (153, 194, 97), (172, 212, 112)),
                                 bangle=((165, 80, 0), (206, 105, 24), (214, 117, 48), (222, 133, 64), (255, 170, 72)))),
    # Demon Throne's hero (HUD 2563-2565, 2570-2572, 2617-2619 of the mod's WGR2 art): his HUD hands are Duke's own
    # hand drawings in black leather gloves (2564 matches Duke's 2564 outline), with a bare, muscular tan forearm
    # (2617), so Duke's proportions; the gloves to just past the wrist. Ramps sampled there (constants only).
    'dt': dict(pchar=None, label='Demon Throne hero',
               look="Duke's proportions in black leather gloves to the wrist, a bare muscular tan forearm",
               shape=dict(bands=[(0.000, 0.012, 0.0)]),
               regions=dict(hand=((4, 4, 4), (12, 12, 20), (24, 24, 24), (36, 32, 32), (48, 44, 48)),
                            cuff=((4, 4, 4), (12, 12, 20), (24, 24, 24), (36, 32, 32), (48, 44, 48)),
                            forearm=((113, 64, 40), (153, 101, 68), (170, 117, 80), (186, 145, 105), (206, 174, 129)))),
    # Demon Throne's second hero, the knight (character 1; HUD 6746 / 6782 / 6898 / 9141 of the mod's WGR2 art): spiked
    # dark-steel gauntlets with a knuckle plate and a steel vambrace to mid-forearm, the bare tan forearm above it; an
    # armoured hand, bulkier than the gunslinger's. Steel ramp sampled from those tiles (constants only); the skin is
    # the gunslinger's. Built into games/dt/hands/knight (HAND_SUBDIR).
    'dt_knight': dict(pchar=None, label='Demon Throne knight',
                      look='dark-steel spiked gauntlets with a knuckle plate, a steel vambrace to mid-forearm, the bare '
                           'tan forearm above it',
                      shape=dict(palm_w=1.08, palm_back=1.16, finger_w=1.06, finger_back=1.10, thumb_w=1.06, wrist=1.22,
                                 forearm=1.16),
                      regions=dict(hand=((12, 12, 14), (24, 22, 26), (40, 38, 42), (62, 58, 62), (96, 90, 96)),
                                   cuff=((30, 28, 32), (50, 48, 52), (76, 72, 76), (108, 102, 108), (150, 142, 150)),
                                   armour=((18, 18, 20), (34, 32, 36), (56, 52, 56), (84, 80, 84), (124, 116, 122)),
                                   forearm=((113, 64, 40), (153, 101, 68), (170, 117, 80), (186, 145, 105), (206, 174, 129)))),
    # A.W.O.L.'s soldier (HUD 5120 knife hand, 5130, 5160 pistol hands of awol.grp): bare brown hands and forearms; a
    # lean male hand, the forearm narrowing into the wrist without Duke's bulk (5120, side on: wrist 0.71 L of the
    # wrist-knuckle length, the forearm by the wrist 0.47 L). Skin ramp sampled there (constants only).
    'awol': dict(pchar=None, label="A.W.O.L.'s soldier",
                 look='bare brown hands and forearms, a lean male hand and a forearm slimmer than Duke\'s',
                 shape=dict(palm_w=0.95, finger_w=0.95, thumb_w=0.95, wrist=0.92, forearm=0.86, elbow=0.95),
                 regions=dict(hand=((60, 32, 20), (85, 48, 28), (105, 60, 36), (121, 68, 44), (145, 93, 60)),
                              nail=((105, 60, 36), (121, 68, 44), (140, 88, 58), (155, 104, 72), (172, 124, 90)),
                              forearm=((60, 32, 20), (85, 48, 28), (105, 60, 36), (121, 68, 44), (145, 93, 60)),
                              cuff=((60, 32, 20), (85, 48, 28), (105, 60, 36), (121, 68, 44), (145, 93, 60)))),
    # Ion Fury's Shelly (the game's own first-person arms, HUD 6983-6985 bare arm and the hands on every weapon,
    # e.g. 6912, 6006): navy-black fingerless gloves (the fingers and the thumb bare from their middle joint), a
    # brown leather strap round the wrist, a long dark navy sleeve. Colours: dark / median / light (10th / 50th /
    # 90th brightness percentile) of those regions' pixels in tiles 6983-6985 of the player's fury.grp, measured
    # once (2026-12-07); only these constants are used, nothing of Ion Fury is read or shipped. The rig is
    # Ion Fury's own (exports/eduke32/games/fury/hands), not an Alien Armageddon character.
    'shelly': dict(pchar=None, label='Shelly (Ion Fury)',
                   look='a slender woman (her own proportions, not Duke scaled): narrow palm and slim fingers, a slim '
                        'wrist and forearm; navy-black fingerless gloves (bare tan fingers and thumb from the middle '
                        'joint) with stitched seams, a brown leather wrist strap, a long dark navy sleeve with folds',
                   # Proportions: Duke's shell (the v7 source) measures, in units of the wrist-to-knuckle length L
                   # (94 mm): palm 0.96 L wide, wrist 0.80 x 0.47 L, forearm one L up 1.14 x 0.96 L. Her HUD arms
                   # (6943 palm on, 6984 side on; widths across the arm axis in L of the same sprite) give palm /
                   # wrist 1.16-1.3, forearm one L up / wrist 1.3-1.5 (6984 is foreshortened toward the camera), and
                   # her hand reads clearly narrower than Duke's HUD hand (2563-2565: palm about 1.2 L). Targets:
                   # palm 72 mm (0.80 of Duke's), wrist 55 x 34 mm (0.73), forearm 72 x 60 mm (0.67), fingers 0.78
                   # (a woman's 50th percentile hand breadth 76 mm, wrist width 54 mm, forearm about 75 mm). Only
                   # widths change: the skeleton, hence every hold and support pose, is shared.
                   shape=dict(palm_w=0.76, palm_back=0.76, palm_front=0.88, finger_w=0.74, finger_back=0.78,
                              finger_front=0.90, thumb_w=0.76, wrist=0.63, forearm=0.54, elbow=0.97,
                              bands=[(0.004, 0.024, 0.0)],
                              folds=[(0.050, 0.006), (0.085, 0.006), (0.120, 0.007), (0.160, 0.007)]),
                   # five-step ramps (dark .. light): the 8/27/50/73/92 % brightness pixels of each region in her HUD
                   # tiles 6940-6943 and 6983-6985 (measured once; constants only, nothing of Ion Fury is read)
                   regions=dict(hand=((10, 10, 12), (15, 14, 16), (22, 20, 28), (30, 27, 41), (48, 44, 59)),
                                skin=((131, 73, 49), (141, 83, 57), (162, 104, 74), (173, 117, 85), (199, 153, 117)),
                                nail=((162, 104, 74), (173, 117, 85), (188, 135, 101), (199, 153, 117), (214, 175, 150)),
                                cuff=((52, 23, 13), (63, 29, 17), (74, 36, 20), (95, 49, 29), (107, 63, 45)),
                                seam=((22, 21, 28), (28, 26, 35), (36, 34, 44), (44, 41, 54), (56, 52, 68)),
                                forearm=((6, 6, 6), (8, 8, 8), (11, 11, 12), (15, 14, 17), (26, 24, 33)),
                                fold=((4, 4, 4), (5, 5, 5), (7, 7, 7), (9, 9, 10), (14, 13, 16)))),
}
GLOVE_END = dict(duke=None, bombshell=0.016, wes=0.010, mando=0.000, deanova=0.050, shelly=0.024, dt=0.012, awol=None,
                 dt_knight=0.112)   # m past the wrist joint
GAME_RIGS = dict(shelly='fury', dt='dt', awol='awol', dt_knight='dt')   # characters that are another game's own hands: exports/eduke32/games/<game>/hands
HAND_SUBDIR = dict(dt_knight='knight')      # a game character's own hands: games/<game>/hands/<character> (the game's shared ones stay)
# The forearm (2 cm past the wrist on) is voxelised in 2x2x2 blocks to save vertices; a character listed here keeps
# single voxels there and smooths the shell's occupancy along the forearm first (sigma in voxels), so its bare
# forearm's outline tapers without the 2-voxel terraces and the source rings' bumps (the Demon Throne hero:
# the user's review of 2026-12-08, "the forearm outline shows slight steps").
FOREARM_SMOOTH = dict(dt=1.6, dt_knight=1.6)


# ------------------------------------------------------------------ source
def read_skin(path):
    rows = Path(path).read_text().split('\n')
    n = int(rows[0].split()[2])
    v = np.array([[float(x) for x in r.split()] for r in rows[1:1 + n]])
    return dict(j0=v[:, 0].astype(int), w=v[:, 1], l0=v[:, 2:5], j1=v[:, 5].astype(int), l1=v[:, 6:9])


def bind_skeleton(P, skin):
    """Rigid bind transform (R, t) of every joint the skin uses, recovered from its vertices (P = R l + t)."""
    B = {}
    for j in sorted(set(skin['j0']) | set(skin['j1'])):
        L = np.concatenate([skin['l0'][skin['j0'] == j], skin['l1'][skin['j1'] == j]])
        Q = np.concatenate([P[skin['j0'] == j], P[skin['j1'] == j]])
        c, R, t = umeyama(L[None], Q[None])
        B[j] = (R[0], t[0])
    return B


def source(variant):
    m = read(SRC / f'vr_hand_right_shell{variant}.md3')
    s = m['surfaces'][0]
    P = s['xyz'][0].astype(float)                 # model units
    skin = read_skin(SRC / f'vr_hand_right_shell{variant}.skin')
    return dict(P=P, tris=s['tris'].astype(np.int64), skin=skin, B=bind_skeleton(P, skin))


# ------------------------------------------------------------------ reshape
def reshape_local(j, l, sh):
    l = l.copy()
    x, y, z = l[:, 0], l[:, 1], l[:, 2]
    if j in FINGER:
        f = FINGER[j]
        w = sh.get('thumb_w' if f == 'thumb' else 'finger_w', 1.0)
        back = sh.get('finger_back', 1.0)
        front = sh.get('finger_front', 1.0)
        x2 = x * w + (sh.get('palm_w', 1.0) - 1.0) * KNUCKLE_X[f] * U
        y2 = np.where(y > 0, y * back, y * front)
        z2 = z
        if j in DISTAL:
            z2 = np.where(z < 0, z * sh.get('tip', 1.0), z)
        return np.stack([x2, y2, z2], 1)
    if j == 1:                                     # wrist joint: palm (z < 0) and forearm (z > 0)
        t = np.clip((z + 0.012 * U) / (0.024 * U), 0, 1)       # 0 in the palm, 1 past the wrist
        pw, fa = sh.get('palm_w', 1.0), sh.get('forearm', 1.0)
        wr = sh.get('wrist', fa)
        u = np.clip(z / (0.12 * U), 0, 1)           # wrist -> forearm: a smooth taper over 12 cm
        girth = wr + (fa - wr) * u * u * (3 - 2 * u)
        if 'elbow' in sh:                          # a further taper toward the elbow (4 -> 20 cm past the wrist): a
            girth = girth * (1 + (sh['elbow'] - 1) * np.clip((z / U - 0.04) / 0.16, 0, 1))   # slim forearm all the way
        sx = pw * (1 - t) + girth * t
        flat = 1 + (sh.get('flat', 1.0) - 1) * t      # the forearm's depth against its width (an oval, flatter than wide)
        back = sh.get('palm_back', 1.0) * (1 - t) + girth * flat * t
        front = sh.get('palm_front', 1.0) * (1 - t) + girth * flat * t
        x2 = x * sx
        y2 = np.where(y > 0, y * back, y * front)
        return np.stack([x2, y2, z], 1)
    return l


def reshape(src, sh):
    sk, B = src['skin'], src['B']
    out = np.zeros_like(src['P'])
    l0n = np.zeros_like(sk['l0'])
    l1n = np.zeros_like(sk['l1'])
    for j in B:
        a = sk['j0'] == j
        l0n[a] = reshape_local(j, sk['l0'][a], sh)
        b = sk['j1'] == j
        l1n[b] = reshape_local(j, sk['l1'][b], sh)
    # rounded fingertips: the source's tip apex is a cone point 8 mm past its last ring; pull it back to a
    # low dome over the ring (0.4 of the ring radius)
    for j in DISTAL:
        own = (sk['j0'] == j) & (sk['w'] > 0.99)
        L = l0n[own]
        r = np.hypot(L[:, 0], L[:, 1])
        apex = (r < 0.05) & (L[:, 2] < 0)
        ring = ~apex & (L[:, 2] < 0)
        if apex.any() and ring.any():
            zr = L[ring, 2].min()
            rr = np.median(r[ring & (L[:, 2] < zr + 0.05)])
            idx = np.nonzero(own)[0][apex]
            l0n[idx, 2] = zr - 0.4 * rr
            l1n[idx] = l0n[idx] if (sk['j1'][idx] == j).all() else l1n[idx]
    for i in range(len(out)):
        R0, t0 = B[sk['j0'][i]]
        R1, t1 = B[sk['j1'][i]]
        out[i] = sk['w'][i] * (R0 @ l0n[i] + t0) + (1 - sk['w'][i]) * (R1 @ l1n[i] + t1)
    return out


# ------------------------------------------------------------------ regions and colours
def cell_region(src, joints, jw, pts, name):
    """Region label per voxel centre (pts, model units) from the joint that dominates the nearest source
    surface point and the position in that joint's / the wrist's frame."""
    B = src['B']
    reg = CHARS[name]['regions']
    glove_end = GLOVE_END[name]
    bands = CHARS[name]['shape'].get('bands', [])
    paint = CHARS[name].get('paint', [])            # [dict(region, z=(m, m), dorsal, x=(m, m), fingers)]: first hit wins
    bare = CHARS[name].get('bare_from', 'middle')   # fingerless gloves: skin from the middle joint, or 'knuckle': whole fingers
    R1, t1 = B[1]
    lw = (pts - t1) @ R1 / U                       # wrist frame, metres: z < 0 hand, z > 0 forearm
    jd = np.array(joints)[np.argmax(jw, 1)]
    out = np.empty(len(pts), dtype=object)
    for i in range(len(pts)):
        j = jd[i]
        x, y, z = lw[i]
        hit = next((p['region'] for p in paint if p['z'][0] <= z <= p['z'][1] and (not p.get('dorsal') or y > 0.004)
                    and (p.get('x') is None or p['x'][0] <= x <= p['x'][1]) and (j not in FINGER or p.get('fingers'))), None)
        if hit:                                    # data-driven regions (recipes/<game>/_hands.py `paint`)
            out[i] = hit
            continue
        if j in FINGER:
            R, t = B[j]
            l = R.T @ (pts[i] - t) / U
            if j in DISTAL and l[1] > 0.002 and l[2] < -0.012 and 'nail' in reg:
                out[i] = 'nail'
            elif 'skin' in reg and (bare == 'knuckle' or (j not in PROXIMAL and j != 2)):
                out[i] = 'skin'                    # fingerless gloves: bare from the middle joint
            else:
                out[i] = 'hand'
            continue
        if z < 0:
            if name == 'dt_knight' and y > 0.004 and -0.10 < z < -0.07:
                out[i] = 'cuff' if z < -0.096 else 'armour'        # the knuckle plate, a light front edge
            elif name == 'mando' and y > 0.004 and -0.10 < z < -0.07:
                out[i] = 'plate_edge' if z < -0.096 else 'armour'      # knuckle plate, light front edge
            elif name == 'bombshell' and y > 0.004 and abs(x + 0.002) < 0.0035 and -0.085 < z < -0.012:
                out[i] = 'seam'
            elif name == 'shelly' and y > 0.004 and ((abs(x + 0.004) < 0.0025 and -0.07 < z < -0.01) or
                                                     abs(z + 0.072) < 0.0022 or abs(z + 0.03) < 0.0018):
                out[i] = 'seam'                    # the glove's stitching: down the back, across the knuckles and wrist
            else:
                out[i] = 'hand'
            continue
        band = next((k for k, (z0, z1, h) in enumerate(bands) if z0 <= z <= z1), None)
        if name == 'shelly' and band is not None:
            out[i] = 'cuff'                        # the brown wrist strap
        elif name == 'shelly' and any(abs(z - (zf + 0.005 * np.sin(2 * np.arctan2(x, y) + 1.7 * k))) < w / 2
                                      for k, (zf, w) in enumerate(CHARS[name]['shape'].get('folds', []))):
            out[i] = 'fold'                        # the sleeve's soft folds (HUD 6984 / 6941)
        elif name == 'deanova' and band is not None:
            out[i] = 'bangle'
        elif name == 'wes' and band is not None and band > 0:
            out[i] = 'strap'
        elif name == 'mando' and any(abs(z - (zf + 0.006 * np.sin(2 * np.arctan2(x, y) + k))) < w / 2
                                     for k, (zf, w) in enumerate(CHARS[name]['shape'].get('folds', []))):
            out[i] = 'fold'                        # soft wavy folds in the sleeve
        elif glove_end is not None and z <= glove_end:
            out[i] = 'cuff' if (z > glove_end - 0.012 or name == 'bombshell') else 'hand'
            if name == 'shelly':
                out[i] = 'hand' if z < 0.004 else 'forearm'
        else:
            out[i] = 'forearm'
    return out.astype(str)


# bind frame: light from the thumb side (-x: up when the hand holds a gun, the forearm's crest), over the back of
# the hand (+y) and a little toward the tips: lit crests on top, dark undersides, as the voxel weapons are lit
LIGHT = np.array([-0.75, 0.6, -0.25]) / np.linalg.norm([-0.75, 0.6, -0.25])


GLOSS = dict(bombshell=(104, 100, 100), deanova=(80, 80, 76), wes=(76, 72, 66), shelly=(64, 60, 80))   # leather highlights


def colours(regions, cell_idx, normals, name, palette, cavity=None):
    """Smooth form shading, no mottle: the baked light (surface normal against a light from the thumb side, i.e. from
    above when the hand holds a gun, and over the back of the hand) minus a broad occlusion term (creases, between the
    fingers, under the knuckles) gives a continuous position on each region's five-step ramp (dark .. light), and the
    colour is interpolated between the ramp's steps before it is snapped to the palette. Painted details come only from
    the regions (stitching, straps, cuffs, folds, nails); glossy glove leather gets a highlight where the light hits it
    squarely."""
    reg = CHARS[name]['regions']
    lam = normals @ LIGHT
    if cavity is not None:
        lam = lam - 1.4 * (np.asarray(cavity) - 0.5)
    pos = np.clip((lam + 0.75) / 1.5, 0.0, 1.0) * 4.0          # 0 = darkest step .. 4 = lightest
    rgb = np.zeros((len(regions), 3), np.uint8)
    for r in set(regions):
        ramp = reg.get(r, reg['hand'])
        if len(ramp) == 5:
            steps = np.array(ramp, float)
        else:
            d, m_, l_ = (np.array(c, float) for c in ramp)
            steps = np.array([d, (d + m_) / 2, m_, (m_ + l_) / 2, l_])
        sel = regions == r
        q = pos[sel]
        i0 = np.minimum(np.floor(q).astype(int), 3)
        f = (q - i0)[:, None]
        rgb[sel] = np.round(steps[i0] * (1 - f) + steps[i0 + 1] * f).astype(np.uint8)
        if r == 'hand' and name in GLOSS:
            g = sel & (lam > 0.97)
            rgb[g] = GLOSS[name]
    return palette[nearest_index(rgb, palette)]


# ------------------------------------------------------------------ normal offsets (plates, cuffs, bangles)
OFFSETS = {   # (region in the wrist frame: z range m, dorsal only, offset m along the normal)
    'bombshell': [((0.000, 0.016), False, 0.0015)],
    'wes': [((0.008, 0.040), False, 0.004)],
    'mando': [((-0.100, -0.068), True, 0.004), ((0.000, 0.030), False, 0.003)],
    'deanova': [((0.066, 0.093), False, 0.004)],
    'shelly': [((0.004, 0.024), False, 0.0015), ((0.024, 0.30), False, 0.0015)],   # wrist strap, sleeve
}


# ---- sculpted relief (voxels added proud of the surface, after voxelising: the source shell's sparse rings leave no
# vertices for a normal offset to move inside a narrow band). Per character, following the HUD art: z = band in the
# wrist frame (m past the wrist joint; < 0 on the hand), h = height proud of the surface (mm), dorsal = back of the
# hand only, x = (centre, half width) across the back (m). Shading comes from the shape (lit top edge, shadow below).
RELIEF = {
    'shelly': [dict(z=(0.004, 0.024), h=2.5),                                    # the brown wrist strap
               dict(z=(0.0235, 0.0275), h=1.5),                                  # the sleeve's hem over the glove
               dict(z=(0.047, 0.053), h=2.0), dict(z=(0.082, 0.088), h=2.0),     # sleeve folds (HUD 6984 / 6941)
               dict(z=(0.1165, 0.1235), h=2.0), dict(z=(0.1565, 0.1635), h=2.0),
               dict(z=(-0.07, -0.01), x=(-0.004, 0.0025), dorsal=True, h=1.5),   # glove stitching down the back
               dict(z=(-0.0742, -0.0698), dorsal=True, h=1.5)],                  # and across the knuckles
    'bombshell': [dict(z=(0.000, 0.016), h=2.0),                                 # the glove's rolled cuff
                  dict(z=(-0.085, -0.012), x=(-0.002, 0.0035), dorsal=True, h=1.5)],   # the grey seam on the back
    'wes': [dict(z=(0.010, 0.040), h=5.0),                                       # the coat's folded cuff
            dict(z=(0.075, 0.087), h=3.0), dict(z=(0.140, 0.152), h=3.0)],       # its two straps
    'mando': [dict(z=(0.000, 0.030), h=5.0),                                     # the blue armour cuff
              dict(z=(-0.10, -0.07), dorsal=True, h=3.0),                        # the knuckle plate
              dict(z=(0.0415, 0.0485), h=2.0), dict(z=(0.0915, 0.0985), h=2.0), dict(z=(0.1465, 0.1535), h=2.0)],
    'deanova': [dict(z=(0.068, 0.078), h=5.0), dict(z=(0.081, 0.091), h=5.0),    # the two orange bangles
                dict(z=(0.045, 0.050), h=1.5)],                                  # the opera glove's top hem
    'dt': [dict(z=(0.000, 0.012), h=2.0)],                                       # the glove cuff
    'dt_knight': [dict(z=(0.100, 0.112), h=3.0),                                 # the vambrace's rolled top rim
                  dict(z=(0.000, 0.010), h=2.0),                                 # the gauntlet's wrist ridge
                  dict(z=(-0.10, -0.07), dorsal=True, h=3.0)],                   # the knuckle plate
}


def add_relief(name, solid, label, lo, s_u, s_mm, src):
    from scipy import ndimage
    specs = RELIEF.get(name, [])
    if not specs:
        return solid, label
    R1, t1 = src['B'][1]
    G = lo + (np.indices(solid.shape).transpose(1, 2, 3, 0) + 0.5) * s_u
    lw = (G - t1) @ R1 / U
    xf, yf, zf = lw[..., 0], lw[..., 1], lw[..., 2]
    add = np.zeros(solid.shape, bool)
    cache = {}
    for sp in specs:
        h = max(1, int(round(sp['h'] / s_mm)))
        if h not in cache:
            cache[h] = ndimage.binary_dilation(solid, iterations=h) & ~solid
        m = (zf >= sp['z'][0]) & (zf <= sp['z'][1])
        if sp.get('dorsal'):
            m &= yf > 0.004
        if 'x' in sp:
            m &= np.abs(xf - sp['x'][0]) < sp['x'][1]
        add |= cache[h] & m
    if add.any():
        _, idx = ndimage.distance_transform_edt(~solid, return_indices=True)
        label = np.where(add, label[tuple(idx)], label)
        solid = solid | add
    return solid, label

# Other games' characters kept with their recipes (data only): recipes/<game>/_hands.py CHARACTERS = {name: dict(the
# CHARS entry's keys, glove_end=..., rig='<game>/hands/<character>')}; rig is the folder under exports/eduke32/games
# (AMC Squad: games/amc/hands/<character>, the engine's per-character slot).
for _f in sorted((HERE / 'recipes').glob('*/_hands.py')):
    _ns = {}
    exec(compile(_f.read_text(), str(_f), 'exec'), _ns)
    for _n, _c in _ns.get('CHARACTERS', {}).items():
        _c = dict(_c)
        GLOVE_END[_n] = _c.pop('glove_end', None)
        GAME_RIGS[_n] = _c.pop('rig')
        OFFSETS[_n] = _c.pop('offsets', [])
        if 'gloss' in _c:
            GLOSS[_n] = _c.pop('gloss')
        CHARS[_n] = _c


def vertex_normals(P, tris):
    n = np.zeros_like(P)
    fn = np.cross(P[tris[:, 1]] - P[tris[:, 0]], P[tris[:, 2]] - P[tris[:, 0]])
    for k in range(3):
        np.add.at(n, tris[:, k], fn)
    return n / (np.linalg.norm(n, axis=1, keepdims=True) + 1e-12)


def offset(src, P, tris, name):
    R1, t1 = src['B'][1]
    lw = (P - t1) @ R1 / U
    N = vertex_normals(P, tris)
    out = P.copy()
    for z01, dorsal, h, *xr in OFFSETS.get(name, []):
        z0, z1 = z01
        m = (lw[:, 2] >= z0) & (lw[:, 2] <= z1)
        if dorsal:
            m &= lw[:, 1] > 0.004
        if xr:                                     # optional 4th item: an x range (m, wrist frame) for a small plate or stud
            m &= (lw[:, 0] >= xr[0][0]) & (lw[:, 0] <= xr[0][1])
        out[m] += N[m] * h * U
    return out


# ------------------------------------------------------------------ voxels
MAX_VERTS = 16384                    # vr.cpp: "skin 1 <n>", n <= 16384
CHILD = {2: 3, 3: 4, 7: 8, 8: 9, 12: 13, 13: 14, 17: 18, 18: 19, 22: 23, 23: 24}
CHAIN = {**{j: 'thumb' for j in (2, 3, 4)}, **{j: f for f, js in (('index', (7, 8, 9)), ('middle', (12, 13, 14)),
                                                                   ('ring', (17, 18, 19)), ('little', (22, 23, 24))) for j in js}}


def bone_segments(src, P):
    """Bind-pose bone of every joint as a segment (model units): joint origin -> child origin; the last bone
    of a finger runs to the fingertip; the wrist's runs from the end of the forearm through the wrist to the
    middle of the knuckles."""
    B, sk = src['B'], src['skin']
    seg = {}
    for j, (R, t) in B.items():
        if j in CHILD:
            seg[j] = [(t, B[CHILD[j]][1])]
        elif j in DISTAL:
            own = (sk['j0'] == j) & (sk['w'] > 0.5)
            L = max(float(-((P[own] - t) @ R[:, 2]).min()), 0.01 * U) if own.any() else 0.02 * U
            seg[j] = [(t, t - R[:, 2] * L)]
    R1, t1 = B[1]
    lw = (P - t1) @ R1
    far = t1 + R1[:, 2] * lw[:, 2].max()
    knuckles = np.mean([B[j][1] for j in (7, 12, 17, 22)], 0)
    seg[1] = [(far, t1), (t1, knuckles)]
    return seg


def seg_dist(pts, a, b):
    d = b - a
    t = np.clip(((pts - a) @ d) / max(d @ d, 1e-12), 0, 1)
    return np.linalg.norm(pts - (a + t[:, None] * d), axis=1)


def assign_bones(src, segs, pts, s_u):
    """Each voxel centre -> one joint: the nearest bone segment among the joints whose plane it lies past
    (joint frame z <= half a voxel; the wrist always qualifies)."""
    B = src['B']
    joints = sorted(segs)
    D = np.full((len(pts), len(joints)), np.inf)
    for k, j in enumerate(joints):
        d = np.min([seg_dist(pts, a, b) for a, b in segs[j]], axis=0)
        if j != 1:
            R, t = B[j]
            past = ((pts - t) @ R[:, 2]) <= 0.5 * s_u
            d = np.where(past, d, np.inf)
        D[:, k] = d
    return np.array(joints)[np.argmin(D, 1)]


def separate_fingers(solid, label):
    """Voxels of two different fingers (or thumb) that touch are pulled apart (the later finger gives way),
    so every finger is its own closed segment chain and no face goes missing when they move apart."""
    order = {'thumb': 0, 'index': 1, 'middle': 2, 'ring': 3, 'little': 4}
    chain = np.vectorize(lambda j: order.get(CHAIN.get(int(j)), -1))(label)
    for _ in range(4):
        drop = np.zeros_like(solid)
        for ax in range(3):
            for sh_ in (1, -1):
                nb = np.roll(chain, sh_, axis=ax)
                ns = np.roll(solid, sh_, axis=ax)
                drop |= solid & ns & (chain >= 0) & (nb >= 0) & (nb != chain) & (chain > nb)
        if not drop.any():
            break
        solid &= ~drop
    return solid


def corner_weights(solid, label, corners):
    """Joint weights of each mesh corner (grid index) from the voxels within two voxels of it (a 4x4x4 block):
    the two most common joints share in proportion, so a joint border blends over two voxel rows each side
    (50/50 on the border, then 75/25, then 100 %) instead of one seam row."""
    X, Y, Z = solid.shape
    out = []
    for c in corners:
        i0, j0, k0 = c[0] - 2, c[1] - 2, c[2] - 2
        sl = (slice(max(i0, 0), max(c[0] + 2, 0)), slice(max(j0, 0), max(c[1] + 2, 0)), slice(max(k0, 0), max(c[2] + 2, 0)))
        js = label[sl][solid[sl]]
        u, n = np.unique(js, return_counts=True)
        o = np.argsort(-n)
        if len(u) == 1:
            out.append((int(u[0]), 1.0, int(u[0])))
            continue
        a, b = o[0], o[1]
        w = n[a] / (n[a] + n[b])
        w = 0.5 if w < 0.625 else 0.75 if w < 0.875 else 1.0
        out.append((int(u[a]), w, int(u[b])))
    return out


def knuckle_balls(src, P, solid, label, lo, s_u):
    """A rounded block of voxels at each strongly bending joint (finger MCP, thumb CMC and MCP), as thick as
    the finger there, split by the joint plane like the rest: the bend then shows a knuckle, not a sheet."""
    B, sk = src['B'], src['skin']
    idx = np.indices(solid.shape).transpose(1, 2, 3, 0)
    for j in (7, 12, 17, 22, 2, 3):
        R, t = B[j]
        own = (sk['j0'] == j) & (sk['w'] > 0.5)
        if not own.any():
            continue
        L = (P[own] - t) @ R
        r = float(np.median(np.hypot(L[:, 0], L[:, 1]))) * 0.95
        c = (t - lo) / s_u - 0.5
        ball = ((idx - c) ** 2).sum(-1) <= (r / s_u) ** 2
        new = ball & ~solid
        if new.any():
            pts = lo + (np.argwhere(new) + 0.5) * s_u
            past = ((pts - t) @ R[:, 2]) <= 0.5 * s_u
            parent = {2: 1, 3: 2}.get(j, 1)
            label[tuple(np.argwhere(new).T)] = np.where(past, j, parent)
            solid |= new
    return solid, label


def voxel_hand(src, P, tris, name, palette, s_mm):
    from voxelise import _winding_grid
    from voxmesh import mesh_parts
    from scipy import ndimage
    from scipy.spatial import cKDTree
    s_u = s_mm / 1000 * U
    lo = P.min(0) - 2 * s_u
    n = np.ceil((P.max(0) + 2 * s_u - lo) / s_u).astype(int)
    sub = 3
    inside = _winding_grid(P, tris, lo, s_u / sub, tuple(n * sub))
    n0 = n.copy()
    frac = inside.reshape(n[0], sub, n[1], sub, n[2], sub).mean((1, 3, 5))
    smooth = FOREARM_SMOOTH.get(name)
    if smooth:
        R1_, t1_ = src['B'][1]
        cz_ = ((lo + (np.indices(tuple(n)).transpose(1, 2, 3, 0) + 0.5) * s_u - t1_) @ R1_)[..., 2] / U
        fs = ndimage.gaussian_filter(frac, smooth)
        w = np.clip((cz_ - 0.015) / 0.015, 0, 1)                # blended in from 1.5 to 3 cm past the wrist
        frac = frac * (1 - w) + fs * w
    solid = frac >= 0.5
    # the forearm (2 cm past the wrist and on) is decided per 2x2x2 block: half the steps, so the vertex
    # budget goes to the fingers; still one grid and one closed shell
    pads = [(0, (-v) % 2) for v in n]
    fr = np.pad(frac, pads)
    X, Y, Z = (v // 2 for v in fr.shape)
    cf = fr.reshape(X, 2, Y, 2, Z, 2).mean((1, 3, 5)) >= 0.5
    up = np.repeat(np.repeat(np.repeat(cf, 2, 0), 2, 1), 2, 2)[:n0[0], :n0[1], :n0[2]]
    R1, t1 = src['B'][1]
    cz = ((lo + (np.indices(tuple(n0)).transpose(1, 2, 3, 0) + 0.5) * s_u - t1) @ R1)[..., 2] / U
    zb = np.pad(cz, pads, mode='edge').reshape(X, 2, Y, 2, Z, 2).min((1, 3, 5))
    far = np.repeat(np.repeat(np.repeat(zb > 0.02, 2, 0), 2, 1), 2, 2)[:n0[0], :n0[1], :n0[2]]
    if not smooth:
        solid = np.where(far, up, solid)
    else:                                          # the forearm (along the grid's z, the wrist frame's axis) in runs of
        k = 4                                      # 4 slices: single voxels across it (no 2-voxel terraces in the
        pz = (-n0[2]) % k                          # outline), fewer vertices along it
        fz = np.pad(frac, [(0, 0), (0, 0), (0, pz)], mode='edge')
        run = np.repeat(fz.reshape(n0[0], n0[1], -1, k).mean(3), k, 2)[:, :, :n0[2]] >= 0.5
        solid = np.where(far, run, solid)
    cells = np.argwhere(solid)
    centres = lo + (cells + 0.5) * s_u
    segs = bone_segments(src, P)
    label = np.zeros(solid.shape, np.int32)
    label[tuple(cells.T)] = assign_bones(src, segs, centres, s_u)
    solid, label = knuckle_balls(src, P, solid, label, lo, s_u)
    solid = separate_fingers(solid, label)
    lab, k = ndimage.label(solid)
    if k > 1:
        sizes = ndimage.sum(solid, lab, range(1, k + 1))
        solid = lab == 1 + int(np.argmax(sizes))
    from kvx import fill_solid
    solid = fill_solid(solid)
    solid, label = add_relief(name, solid, label, lo, s_u, s_mm, src)
    cells = np.argwhere(solid)
    centres = lo + (cells + 0.5) * s_u
    # colour: region and light band of the nearest point of the smooth reshaped shell
    sk = src['skin']
    joints = sorted(src['B'])
    jidx = {j: i for i, j in enumerate(joints)}
    W = np.zeros((len(P), len(joints)))
    for i in range(len(P)):
        W[i, jidx[sk['j0'][i]]] += sk['w'][i]
        W[i, jidx[sk['j1'][i]]] += 1 - sk['w'][i]
    N = vertex_normals(P, tris)
    kk = 4
    bw = np.array([(i / kk, j / kk, 1 - i / kk - j / kk) for i in range(kk + 1) for j in range(kk + 1 - i)])
    sp = np.einsum('sb,tbc->tsc', bw, P[tris]).reshape(-1, 3)
    sn = np.einsum('sb,tbc->tsc', bw, N[tris]).reshape(-1, 3)
    sn /= np.linalg.norm(sn, axis=1, keepdims=True) + 1e-12
    sw = np.einsum('sb,tbj->tsj', bw, W[tris]).reshape(-1, len(joints))
    _, nc = cKDTree(sp).query(centres)
    regions = cell_region(src, joints, sw[nc], centres, name)
    rgb = np.zeros(solid.shape + (3,), np.uint8)
    from scipy import ndimage as _nd
    occ = _nd.gaussian_filter(solid.astype(np.float32), 3.5)[tuple(cells.T)]   # local fill: > 0.5 in a crease (broad,
    #                                                       so the voxel steps of a tapering forearm do not band it)
    # shading normals from the smoothed voxel shape (the source mesh's sparse rings band a forearm in stripes)
    f = _nd.gaussian_filter(solid.astype(np.float32), 3.0)
    gn = -np.stack([g[tuple(cells.T)] for g in np.gradient(f)], 1)
    gn /= np.linalg.norm(gn, axis=1, keepdims=True) + 1e-9
    rgb[tuple(cells.T)] = colours(regions, cells, gn, name, palette, cavity=occ)
    A3 = np.zeros((3, 4))
    A3[0, 0] = A3[1, 1] = A3[2, 2] = s_u
    A3[:, 3] = lo
    # cells in a joint's blend zone (another bone within two voxels) get a label of their own: 1-voxel
    # rectangles there, so the soft weights bend the surface smoothly instead of shearing long rectangles
    from scipy import ndimage
    mesh_label = np.where(solid, label, -1)
    zone = np.zeros(solid.shape, bool)
    for j in np.unique(label[solid]):
        own = solid & (label == j)
        zone |= own & ndimage.binary_dilation(solid & (label != j), iterations=2)
    zc = np.argwhere(zone)
    mesh_label[tuple(zc.T)] = 1000 + np.arange(len(zc))
    m = mesh_parts([dict(solid=solid, rgb=rgb, A=A3, label=mesh_label)])
    if len(m['pos']) > MAX_VERTS:
        return None, len(m['pos'])
    corners = np.round((m['pos'] - lo) / s_u).astype(int)
    cw = corner_weights(solid, label, corners)
    B = src['B']
    rows = []
    for i, (ja, wa, jb) in enumerate(cw):
        Ra, ta = B[ja]
        Rb, tb = B[jb]
        rows.append((ja, wa, Ra.T @ (m['pos'][i] - ta), jb, Rb.T @ (m['pos'][i] - tb)))
    info = dict(voxel_mm=s_mm, voxels=int(solid.sum()), regions=sorted(set(regions.tolist())),
                bones={int(j): int((label[solid] == j).sum()) for j in np.unique(label[solid])})
    return dict(P=m['pos'], tris=m['tris'], st=m['st'], rows=rows, tex=m['tex'], tinfo=info), len(m['pos'])


# ------------------------------------------------------------------ build
def weld_groups(P):
    """Index of the first vertex at each vertex's position (UV seams duplicate vertices)."""
    key = np.round(P * 64).astype(np.int64)
    _, first, inv = np.unique(key, axis=0, return_index=True, return_inverse=True)
    return first[inv.reshape(-1)]


def build_side(src, name, palette, st=None):
    sh = CHARS[name]['shape']
    g = weld_groups(src['P'])
    P = reshape(src, sh)[g]                        # seam duplicates move together (stays closed)
    tw = g[src['tris']]                            # welded triangles
    P = offset(src, P, tw, name)[g]
    for s_mm in (2.5, 2.75, 3.0, 3.25, 3.5, 3.75, 4.0, 4.5):
        res, nv = voxel_hand(src, P, tw, name, palette, s_mm)
        if res:
            return res
    raise SystemExit(f'build_hands: {name} does not fit {MAX_VERTS} vertices')


def write_side(res, side, stem):
    pos, tris = res['P'].copy(), res['tris'].copy()
    mir = np.array([1.0, 1.0, 1.0])
    if side == 'left':                             # exact mirror of the right hand (as in v7)
        mir = np.array([-1.0, 1.0, 1.0])
        pos, tris = pos * mir, tris[:, ::-1]
    nrm = vertex_normals(pos, tris)
    stem.parent.mkdir(parents=True, exist_ok=True)
    name = stem.name
    surf = dict(name=name, shader=f'{name}.png', tris=tris, st=res['st'], pos=[pos], nrm=[nrm])
    size = write_md3(stem.with_suffix('.md3'), name, ['bind'], [surf], [])
    save_png(res['tex'], stem.with_suffix('.png'))
    lines = [f'skin 1 {len(res["rows"])}']
    for ja, wa, la, jb, lb in res['rows']:
        la, lb = la * mir, lb * mir
        lines.append(f'{ja} {wa:.6f} {la[0]:.6f} {la[1]:.6f} {la[2]:.6f} {jb} {lb[0]:.6f} {lb[1]:.6f} {lb[2]:.6f}')
    stem.with_suffix('.skin').write_text('\n'.join(lines) + '\n')
    return dict(verts=int(len(pos)), tris=int(len(tris)), md3_bytes=size,
                signed_volume_units3=round(signed_volume(pos, tris), 2), weld=weld_check(pos, tris))


VOXEL_SKIN = ['player/1528_ARM', 'player/1530_ARM', 'player/1532_ARM', 'player/1534_ARM', 'player/1405_DUKE']


def duke_voxel_look(palette):
    """Duke's skin and forearm as Cheello voxelled them: the skin voxels of the forearm gibs (player/1528-1534
    ARM, Duke's severed forearm gripping his rifle) and of the standing Duke voxel (1405): their palette
    indices (the Duke palette's skin ramp; blood, stump, rifle and cloth excluded by colour), weighted by use,
    give the five band colours (10/30/50/70/90 % of the voxels by brightness); the gibs' forearm gives the
    taper (wrist / elbow thickness) and slenderness (elbow thickness / forearm length)."""
    from kvx import read_kvx
    vox = ROOT / 'source' / 'voxels'
    counts = {}
    shape = []
    used = []
    for rel in VOXEL_SKIN:
        f = vox / f'{rel}.kvx'
        if not f.is_file():
            continue
        k = read_kvx(f)
        g = k['grid']
        c = k['palette'][np.clip(g, 0, 255)].astype(int)
        skin = (g >= 0) & (c[..., 0] > c[..., 2] + 35) & (c[..., 1] > 0.45 * c[..., 0]) & (c[..., 0] > 60) & \
            (c[..., 1] > c[..., 2] + 10) & (c[..., 2] > 0.25 * c[..., 0]) & (c[..., 1] < 0.8 * c[..., 0])   # no hair/olive
        blood = (g >= 0) & (c[..., 0] > 120) & (c[..., 1] < 0.35 * c[..., 0])
        used.append(f'voxels/{rel}.kvx')
        for i, n in zip(*np.unique(g[skin], return_counts=True)):
            counts[int(i)] = counts.get(int(i), 0) + int(n)
        if 'ARM' in rel:                           # forearm: stump (bottom) -> wrist (thinnest) along the arm
            P = np.argwhere(skin).astype(float)
            m = P.mean(0)
            ax = np.linalg.svd(P - m)[2][0]
            t = (P - m) @ ax
            tb = (np.argwhere(blood).astype(float) - m) @ ax
            if len(tb) and tb.mean() > 0:
                t = -t                             # t grows from the bloody stump (elbow) to the hand
            r = np.linalg.norm((P - m) - np.outer(t, ax), axis=1)
            bins = np.linspace(t.min(), t.max(), 9)
            prof = [2 * np.percentile(r[(t >= a) & (t < b)], 90) if ((t >= a) & (t < b)).sum() > 3 else np.nan
                    for a, b in zip(bins[:-1], bins[1:])]
            elbow = np.nanmean(prof[:2])
            wrist = np.nanmin(prof[2:5])
            shape.append((elbow, wrist, 0.5 * (t.max() - t.min())))      # forearm: the arm's lower half
    if not counts:
        return None
    idx = np.array(sorted(counts, key=lambda i: palette[i].astype(int).sum()))
    w = np.array([counts[i] for i in idx], float)
    cum = np.cumsum(w) / w.sum()
    bands = [int(idx[np.searchsorted(cum, q)]) for q in (0.1, 0.3, 0.5, 0.7, 0.9)]
    out = dict(sources=used, skin_indices={int(i): counts[int(i)] for i in idx}, band_indices=bands,
               bands=[tuple(int(v) for v in palette[i]) for i in bands])
    if shape:
        e, wr, L = (float(np.mean([s_[i] for s_ in shape])) for i in range(3))
        out.update(taper=round(wr / e, 3), slenderness=round(e / L, 3))
    return out


def duke_forearm_factors(src, look):
    """Scale factors (wrist, forearm) that give the v7 forearm the gibs' taper and slenderness."""
    R1, t1 = src['B'][1]
    L = (src['P'] - t1) @ R1 / U
    fz = L[:, 2]
    length = fz.max()
    def thick(z0, z1):
        sel = (fz >= z0) & (fz <= z1)
        return 2 * np.percentile(np.hypot(L[sel, 0], L[sel, 1]), 90)
    t_far, t_wrist = thick(length * 0.75, length), thick(0.0, 0.03)
    forearm = np.clip(look['slenderness'] * length / t_far, 0.8, 1.3)
    wrist = np.clip(forearm * look['taper'] * t_far / t_wrist, 0.8, 1.3)
    return round(float(wrist), 3), round(float(forearm), 3)


def build_char(name, palette, wrist=False):
    variants = ['', '_wrist'] if name == 'duke' and wrist else ['']
    look = duke_voxel_look(palette) if name == 'duke' else None
    if look:
        CHARS['duke']['regions'] = dict(hand=look['bands'], forearm=look['bands'], cuff=look['bands'],
                                        nail=look['bands'][1:] + [look['bands'][-1]])
        if 'taper' in look:
            wr, fa = duke_forearm_factors(source(''), look)
            CHARS['duke']['shape'] = dict(wrist=wr, forearm=fa)
            look.update(wrist=wr, forearm=fa)
    rec = dict(pchar=CHARS[name]['pchar'], label=CHARS[name]['label'], look=CHARS[name]['look'],
               shape=CHARS[name]['shape'], offsets=OFFSETS.get(name, []),
               colours={k: [list(c) for c in v] for k, v in CHARS[name]['regions'].items()},
               source='v7-original/exports/eduke32/hands/vr_hand_right_shell (shape, skin joints)')
    if look:
        rec['voxel_duke'] = look                 # which Voxel Duke voxels and palette indices were used
    out_dir = EXP / 'hands' if name == 'duke' else \
        (EXP / 'games' / GAME_RIGS[name] if '/' in GAME_RIGS[name] else EXP / 'games' / GAME_RIGS[name] / 'hands') \
        if name in GAME_RIGS else EXP / 'characters' / name / 'hands'
    if name in HAND_SUBDIR:
        out_dir = out_dir / HAND_SUBDIR[name]
    rel = out_dir.relative_to(ROOT).as_posix()
    rec['hands'] = f'{rel}/vr_hand_{{side}}_shell'
    rec['files'] = {}
    for variant in variants:
        src = source(variant)
        res = build_side(src, name, palette)
        # `left_from`: a look that differs on one hand only (AMC James's bionic right hand): the left hand is that
        # other character's own (mirrored as usual)
        res_left = build_side(src, CHARS[name]['left_from'], palette) if CHARS[name].get('left_from') else res
        for side in ('left', 'right'):
            stem = out_dir / f'vr_hand_{side}_shell{variant}'
            info = write_side(res_left if side == 'left' else res, side, stem)
            key = side + variant
            rec['files'][key] = {ext: f'{rel}/{stem.name}.{ext}' for ext in ('md3', 'png', 'skin')}
            rec.setdefault('meshes', {})[key] = dict(info, voxels=res['tinfo'])
        print(name, variant or '(full)', rec['meshes']['right' + variant], flush=True)
    return rec


def main():
    """chars=duke (default): Duke's floating voxel hands only, record in metadata/assets/duke_hands.json.
    chars=all|names: also the Alien Armageddon characters (experimental, paused), written with Duke to
    metadata/characters.json. wrist=1: also Duke's wrist-cut variant (not needed when the pack's full body has
    its own hands)."""
    args = dict(a.split('=', 1) for a in sys.argv[1:])
    names = ['duke'] if args.get('chars', 'duke') == 'duke' else \
        (list(CHARS) if args['chars'] == 'all' else args['chars'].split(','))
    kvx = ROOT / 'source/voxels/weapons/21_PISTOL.kvx'
    if kvx.is_file():
        palette = read_kvx(kvx)['palette']
    else:                                          # the redistributable pack: no Voxel Duke data, the kit's colours
        import kitpalette
        palette = kitpalette.palette()
    data = {n: build_char(n, palette, wrist=args.get('wrist') == '1') for n in names}
    # a game's other looks (recipes/<game>/looks.txt: FOLDER CHARACTER GAMEVAR MODE VALUE) go beside its hands folders
    for lk in sorted((HERE / 'recipes').glob('*/looks.txt')):
        dst = EXP / 'games' / lk.parent.name / 'hands' / 'looks.txt'
        if dst.parent.is_dir():
            dst.write_text(lk.read_text())
    (ROOT / 'metadata' / 'assets').mkdir(parents=True, exist_ok=True)
    for n in [n for n in names if n in GAME_RIGS]:          # another game's own hands: their own record
        stem = f'{GAME_RIGS[n]}_{HAND_SUBDIR[n]}_hands' if n in HAND_SUBDIR else \
            f'{GAME_RIGS[n].replace("/hands/", "_").replace("/", "_")}_hands'
        (ROOT / 'metadata' / 'assets' / f'{stem}.json').write_text(json.dumps(dict(data.pop(n), rig=n), indent=1))
    if 'duke' in data:
        (ROOT / 'metadata' / 'assets' / 'duke_hands.json').write_text(json.dumps(data['duke'], indent=1))
    if any(n != 'duke' for n in data):
        path = ROOT / 'metadata' / 'characters.json'
        path.write_text(json.dumps({k: data[k] for k in CHARS if k in data}, indent=1))


if __name__ == '__main__':
    main()
