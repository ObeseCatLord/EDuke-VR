"""Add-on looks of the skinned voxel Duke (build_duke_skinned.py style=NAME): the assembled voxel body
(duke_body.assemble: solid / pal / bone on one fine grid, build pose, z up from the soles) is restyled in place
before it is meshed, so the skeleton, the skin weights and the hands stay those of the normal voxel Duke.

  vacation   Life's a Beach (vacation.grp APLAYER 1405-1519): the same Duke (red tank top, sunglasses, jetpack) in
             cut-off denim shorts, bare legs, and leather sandals on bare feet.

A style only recolours cells and removes surface cells of the legs (never adds any), so the body stays one closed
piece; colours are Duke Nukem 3D palette indices (the skin ramp is the one the voxel hands and arms use).
"""
import numpy as np
from scipy import ndimage

SKIN = (38, 40, 43, 46, 48, 51, 53)        # dark -> light
LEATHER = (34, 36, 38)                     # sandal sole, straps, strap highlight
DENIM_CUFF = (70, 73)                      # the rolled hem of the shorts


def _centres(G, shape):
    idx = np.indices(shape)
    return [G.origin[i] + (idx[i] + 0.5) * G.h for i in range(3)]


def vacation(a, sk, G, palette, log=print):
    solid, pal, bone = a['solid'], a['pal'], a['bone']
    X, Y, Z = _centres(G, solid.shape)
    lum = palette[np.clip(pal, 0, 255)].astype(float) @ np.array([0.30, 0.59, 0.11])
    # surface light for the new skin: the smoothed shape's normal against a light from the front and above
    f = ndimage.gaussian_filter(solid.astype(float), 1.6)
    gx, gy, gz = np.gradient(f)
    n = -np.stack([gx, gy, gz], -1)
    n /= np.maximum(np.linalg.norm(n, axis=-1, keepdims=True), 1e-6)
    light = 0.5 + 0.30 * n[..., 2] + 0.22 * n[..., 0] + 0.10 * np.abs(n[..., 1])
    stats = {}
    # the shorts are washed denim: Voxel Duke's dark jeans blues (palette 80-95) three steps lighter
    denim = solid & (pal >= 80) & (pal <= 95) & (Z < sk.pos('spine', sk.build)[2])
    pal[denim] = np.minimum(pal[denim] + 3, 95)
    for side in ('l', 'r'):
        thigh, calf, foot = (sk.bi[f'{b}_{side}'] for b in ('thigh', 'calf', 'foot'))
        hip, knee, ankle = (sk.pos(f'{b}_{side}', sk.build) for b in ('thigh', 'calf', 'foot'))
        hem = knee[2] + 0.30 * (hip[2] - knee[2])           # the shorts end a third of the way up the thigh
        leg = solid & np.isin(bone, (thigh, calf)) & (Z < hem)
        ft = solid & (bone == foot)
        # slimmer bare leg: jeans are baggier than a calf, so the outermost cell layer of the leg comes off
        # between the hem and the ankle (never at the joints' own rows next to the foot)
        # (whole body voxels: the trunk and legs are fh^3 blocks of cells and must stay so for the mesher)
        fh = G.fh
        cx, cy, cz = (v // fh for v in solid.shape)
        coarse = solid.reshape(cx, fh, cy, fh, cz, fh).all((1, 3, 5))
        inner = G.up(ndimage.binary_erosion(coarse, structure=np.ones((3, 3, 1), bool)))
        shell = leg & ~inner & (Z > ankle[2] + 3 * G.s) & (Z < hem - G.s)
        keep = solid & ~shell
        lab, k = ndimage.label(keep)
        if k == 1:                                          # only if the body stays one piece
            solid &= ~shell
            leg &= ~shell
        # skin: ramp step from the light, with the muscle shading the jeans' own folds had
        l0 = lum[leg]
        rel = (l0 - l0.mean()) / max(l0.std(), 1e-6) if leg.any() else l0
        step = np.clip(np.round((light[leg] + 0.06 * rel) * (len(SKIN) - 1) + 0.2), 0, len(SKIN) - 1).astype(int)
        pal[leg] = np.array(SKIN)[step]
        knee_band = leg & (np.abs(Z - knee[2]) < 0.7 * G.s) & (X > knee[0])
        pal[knee_band] = np.maximum(pal[knee_band] - 2, SKIN[0])        # the kneecap's shadow line
        # cuff of the shorts: one voxel row of lighter denim at the hem
        cuff = solid & np.isin(bone, (thigh,)) & (Z >= hem) & (Z < hem + G.s)
        pal[cuff] = np.where(light[cuff] > 0.5, DENIM_CUFF[1], DENIM_CUFF[0])
        # bare foot in a sandal: skin, a leather sole, a strap over the instep, one behind the toes, an ankle strap
        step = np.clip(np.round(light[ft] * (len(SKIN) - 1) + 0.2), 0, len(SKIN) - 1).astype(int)
        pal[ft] = np.array(SKIN)[step]
        zmin = Z[ft].min() if ft.any() else 0.0
        xs = X[ft]
        x0, x1 = (xs.min(), xs.max()) if ft.any() else (0.0, 1.0)
        u = (X - x0) / max(x1 - x0, 1e-6)                    # 0 heel .. 1 toes
        surf = ft & ~ndimage.binary_erosion(solid, iterations=G.fh)
        sole = ft & (Z < zmin + G.s)
        pal[sole] = LEATHER[0]
        strap = surf & ~sole & (((u > 0.50) & (u < 0.62)) | ((u > 0.76) & (u < 0.86)))
        pal[strap] = np.where(light[strap] > 0.55, LEATHER[2], LEATHER[1])
        ank = solid & np.isin(bone, (calf, foot)) & (np.abs(Z - (ankle[2] + 0.5 * G.s)) < 0.6 * G.s) & \
            ~ndimage.binary_erosion(solid, iterations=G.fh)
        pal[ank] = LEATHER[1]
        heel = surf & ~sole & (u < 0.12) & (Z < ankle[2])
        pal[heel] = LEATHER[1]
        toes = surf & ~sole & (u > 0.90)                     # toe gaps: darker lines between the toes
        tg = toes & (((Y - Y[ft].min()) / G.s).astype(int) % 2 == 1) if ft.any() else toes
        pal[tg] = SKIN[1]
        stats[side] = dict(skin=int(leg.sum()), foot=int(ft.sum()), slimmed=int(shell.sum()) if k == 1 else 0)
    a['pal'] = np.where(solid, pal, -1)
    a['bone'] = np.where(solid, bone, -1)
    a['fine'] = a['fine'] & solid
    log('style vacation:', stats)
    return a


STYLES = {'vacation': vacation}
