"""AMC Squad: Zaxtor's radioactive charge (slot 8, his default: ZAXTOR.CON WEAPON_TILE[8] 5450, the "DANGER
RADIOACTIVE" briefcase, is only the pickup picture; displaytripbomb in CODE/WEAP_DISP/WEP_THROW.CON draws, for CHAR 1,
a different object in the hands: 5449, a flat charge, so the model is the charge, traced from that HUD art (the
coordinator's decision of 2026-12-08: the held object wins over a different pickup picture; the briefcase stays a
pickup only).
5449 (150 x 50) is the charge seen from above, as it lies across both hands: red cells on the left, a raised
square boss with a red gem over a radiation panel in the middle, two red canisters under a tan strap on the right,
four mounting lugs on its far edge. The tile is drawn at 70000 between the two hand tiles 165 px apart at 40960:
the hands hold its ends, so it is 0.40 m across (2.7 mm a pixel), 133 mm deep, a 35 mm slab (13 voxels) with
its relief on top from the picture's own shading: the boss a frustum 9 voxels high (its flat top round the gem,
x 66-83, rows 7-17), the panel 2, the canisters half-round 8 (axes along the rows), the strap 1 over them, the
red cells 1; the underside flat. Traced as a heightmap (one box part per height) and turned so that the picture's
columns run across (its left end to the holder's left), its rows fore and aft (the far edge in front) and its
face up: seen from above it IS the picture.
HUD (displaytripbomb, weaponcount): 0 the charge 5449 between the hands 5489 (CTRIPBOMB, holding): rest; 1-3 the
open hands after placing (5491 / 5490 = CKEYCARDTILE2 / 3, both hands, the left mirrored): fire_10, hidden. The
same 5490 / 5491 are Zaxtor's keycard-use hands (DISPLAY.CON CUSTOMKEYCARDPOS): using a key with the charge out
hides it, as the HUD does.
Held in both hands at its front corners, palms down on the top, fingers over the far edge (as the hand tiles show
them): the trigger hand a fist on a nominal 40 mm bar at the right end (`handlebar`: palm down, so the forearm's
roll is 90 by design), the off hand on the same bar at the left end. Nothing to aim: no sights, no casings."""
RELEASE = True      # meets the bar offline (viewer, top check, hidden once placed); in-game proof by the coordinator
CONTRACT = 'pipebomb'
import numpy as np
import voxmodel
from importlib.util import spec_from_file_location, module_from_spec
from pathlib import Path
_s = spec_from_file_location('amc_gun', Path(__file__).with_name('_gun.py')); G = module_from_spec(_s); _s.loader.exec_module(G)

TILE = 5449
W2 = 75                                   # picture column 75 on y = 0
S = 6                                     # the slab's half thickness (voxels): 13 voxels, 35 mm
CANS = ((93, 111), (116, 134))            # the canisters' columns (rows 9-45)


def heightmap(m, img):
    """The relief's half thickness per pixel (the trace is symmetric; everything under -S is cut off)."""
    rgb = m.palette[np.clip(img, 0, 254).astype(int)].astype(int)
    red = (img != 255) & (rgb[..., 0] > 20) & (rgb[..., 0] > 1.8 * rgb[..., 1])
    h = np.where(img != 255, S, 0)
    for c0, c1 in ((11, 17), (33, 39), (105, 111), (121, 127)):       # the far edge's lugs: thin, mid-height
        h[0:5, c0:c1 + 1] = 3
    cells = np.zeros_like(red)
    cells[8:43, 15:53] = True
    h[red & cells] = S + 1                                             # the red cells
    for r in range(0, 24):                                             # the boss: a frustum round the gem
        for c in range(57, 93):
            d = max(66 - c, c - 83, 7 - r, r - 17, 0)
            h[r, c] = S + max(0, 9 - d)
    h[24:47, 59:91] = S + 2                                            # the radiation panel
    for c0, c1 in CANS:                                                # the canisters: half round, axes along the rows
        cc, R = (c0 + c1) / 2, (c1 - c0 + 1) / 2
        for c in range(c0, c1 + 1):
            top = 8 * np.sqrt(max(0.0, 1 - ((c - cc) / R) ** 2))
            for r in range(9, 46):
                end = max(0, 2 - min(r - 9, 45 - r))
                strap = 1 if 24 <= r <= 30 else 0
                h[r, c] = S + max(0, int(round(top)) - end) + strap
    h[img == 255] = 0
    return h


def turn(m):
    """Picture column c -> y = W2 - c (its left end to the holder's left), row r -> x = r (the far edge in front),
    the trace's thickness y -> z = -y (its +y face up): a proper rotation; seen from above it is the picture."""
    O = voxmodel._ORG
    idx = np.argwhere(m.occ)
    vals = [arr[tuple(idx.T)].copy() for arr in (m.mat, m.fix, m.rgb, m.glowm, m.grp)]
    m.occ[:] = False
    p = idx - O
    q = np.stack([p[:, 2], W2 - p[:, 0], -p[:, 1]], 1) + O
    t = tuple(q.T)
    m.occ[t] = True
    for arr, v in zip((m.mat, m.fix, m.rgb, m.glowm, m.grp), vals):
        arr[t] = v


def build(m):
    img = m.sprite(TILE)
    if img is None:
        raise RuntimeError("AMC Squad's art is not available (EDUKE32_GAME_AMC)")
    hm = heightmap(m, img)
    levels = sorted(set(int(v) for v in hm[img != 255]))
    parts = [dict(section='box', half=v, chamfer=2 if v == S else 0, under='mirror',
                  mask=(lambda v_: (lambda x, z: hm[z, x] == v_))(v)) for v in levels]
    m.trace(TILE, parts)
    O = voxmodel._ORG
    m.occ[:, :O[1] - S, :] = False                                     # the underside flat (the trace is symmetric)
    H, W = img.shape
    for z in range(H):                                                 # the flat underside in the picture's colours
        for x in range(W):
            if img[z, x] != 255 and m.occ[x + O[0], O[1] - S, z + O[2]]:
                m.mat[x + O[0], O[1] - S, z + O[2]] = -1
                m.rgb[x + O[0], O[1] - S, z + O[2]] = m.palette[img[z, x]]
    turn(m)
    m.mark('grip', x=(5, 17), y=(-73, -61), z=(-S, S))                 # the right end's front corner (palm down)
    m.mark('support', x=(5, 17), y=(61, 73), z=(-S, S))                # the left end's, for the off hand
    m.mark('muzzle', x=(0, 4), y=(-17, 17), z=(-16, S))                # the boss's front: where it is placed from
    m.option(length_m=0.40, scale_axis=1, handlebar=True, hold=dict(fist=dict(r=0.02, half=0.02)),
             support_hold=dict(kind='bar'),
             hud_tiles=G.hud_ranges([(5449, 5449, 'rest'), (5489, 5489, 'rest'), (5490, 5491, 'fire_10')]),
             hold_note='a flat charge carried in both hands by its front corners, palms down (handlebar): '
                       'the forearm roll of 90 is the palm-down grip, not a twist')
    m.assign('bomb', (-5, 60), (-79, 79), (-20, 20))                   # the whole charge, hidden once placed
    G.poses(m, {10: {'bomb': dict(hide=True)}})
