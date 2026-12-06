"""Effect shells of the recipe-built weapons, beyond the plain muzzle flash build_weapons adds: shown in the
frames where the v6 model shows the matching effect, hidden (collapsed to a point) otherwise.

  flamethrower  the flame: Voxel Duke's two fire effect voxels (effects/2270, 2274) alternating, scaled per frame
                to v6's flame, and a small blue pilot light at rest
  detonator     the LED (mark 'led') lit in v6's LED frames
  any recipe    a mark named 'led' blinks with v6's first effect when the weapon has no muzzle flash frames
"""
import numpy as np
import build_weapons as BW
from md3parts import parts as md3_parts


def fire_part(vox_root, rel):
    """A Voxel Duke fire effect voxel, downsampled 2x, closed then opened (no lone voxels), pointing forward,
    its largest solid piece."""
    from scipy import ndimage
    from kitbash import Piece
    from kvx import fill_solid
    p = Piece(vox_root, rel).orient((2, 1, 0)).downsample(2, occ_frac=0.3)
    occ = fill_solid(ndimage.binary_closing(p.occ, iterations=1) | p.occ)
    occ = ndimage.binary_opening(occ, structure=ndimage.generate_binary_structure(3, 1))
    lab, n = ndimage.label(occ)
    if n > 1:
        sizes = ndimage.sum(occ, lab, range(1, n + 1))
        occ = lab == (1 + int(np.argmax(sizes)))
    _, ind = ndimage.distance_transform_edt(~p.occ, return_indices=True)
    return occ, p.rgb[tuple(ind)], p.log


def fire_part_original(variant):
    """The pack's own flame: a blocky teardrop of fire, tip toward index 0 (the far end), base at the muzzle;
    two variants that differ in their licks so the flame flickers. Colours: pale core, orange body, red rim."""
    n = (26, 13, 13)
    X, Y, Z = np.indices(n).astype(float)
    t = (n[0] - 1 - X) / (n[0] - 1)                    # 0 at the muzzle, 1 at the tip
    r0 = 5.6 * np.sin(np.pi * np.clip(t * 0.9 + 0.1, 0, 1)) ** 0.7 * (1 - 0.35 * t)
    ang = np.arctan2(Z - 6, Y - 6)
    lick = 1 + 0.22 * np.sin(3 * ang + 5 * t + variant * 2.1) + 0.12 * np.sin(5 * ang - 9 * t + variant)
    d = np.hypot(Y - 6, Z - 6 + 1.2 * t * (1 if variant else -1))
    occ = d <= r0 * lick
    rgb = np.zeros(n + (3,), np.uint8)
    rgb[:] = (214, 60, 20)
    rgb[d <= r0 * lick * 0.72] = (246, 150, 40)
    rgb[d <= r0 * lick * 0.38] = (255, 236, 150)
    return occ, rgb, dict(kind='original flame', variant=variant)


def flame(v6_path, vox_root, logs):
    info = md3_parts(v6_path)
    frames = info['frames']
    v6_muzzle = info['tags'][0]['tag_muzzle']
    eff = [sh for i, sh in enumerate(info['shells']) if i != info['body']]
    big = max(eff, key=lambda sh: sh['shown'].sum())
    pilot = min(eff, key=lambda sh: sh['shown'].sum())
    X = info['X']

    def make(ctx):
        s, muzzle = ctx['s'], ctx['muzzle']
        out = []
        shown = [f for f in range(len(frames)) if big['shown'][f]]
        for variant, rel in enumerate(('effects/2270_FIRE', 'effects/2274_FIRE')):
            occ, rgb, log = fire_part(vox_root, rel) if vox_root is not None else fire_part_original(variant)
            logs.append(log)
            n = np.array(occ.shape, float)
            A = np.zeros((3, 4))
            A[0, 0] = -s * 64; A[0, 3] = (muzzle[0] + n[0] * s) * 64
            A[1, 1] = s * 64;  A[1, 3] = (muzzle[1] - n[1] * s / 2) * 64
            A[2, 2] = -s * 64; A[2, 3] = (muzzle[2] + n[2] * s / 2) * 64
            lo = np.array([muzzle[0], muzzle[1] - n[1] * s / 2, muzzle[2] - n[2] * s / 2])
            hi = np.array([muzzle[0] + n[0] * s, muzzle[1] + n[1] * s / 2, muzzle[2] + n[2] * s / 2])
            show, aff = [], {}
            for f in shown[variant::2]:
                P = X[f, big['verts']]
                tlo, thi = P.min(0) - v6_muzzle + muzzle, P.max(0) - v6_muzzle + muzzle
                sc = (thi - tlo) / (hi - lo)
                aff[frames[f]] = (np.diag(sc), tlo - lo * sc)
                show.append(frames[f])
            out.append(dict(part=dict(solid=occ, rgb=rgb, glow=occ.copy(), A=A), show=show, affine=aff,
                            hide=muzzle - np.array([0.012, 0, 0])))
        pc = (X[pilot['ref'], pilot['verts']].min(0) + X[pilot['ref'], pilot['verts']].max(0)) / 2 - v6_muzzle
        pf = BW.flash_part(muzzle + np.array([-0.004, 0, pc[2]]), 0.012, ((200, 230, 255), (60, 110, 255)), s)
        out.append(dict(part=pf, show=[frames[f] for f in range(len(frames)) if pilot['shown'][f]],
                        hide=muzzle - np.array([0.012, 0, 0])))
        return out
    return make


def led(v6_path, centre_grid, colour=((255, 200, 160), (255, 40, 30))):
    """A small fullbright cube over the LED voxels, shown in the frames of v6's effect shells."""
    info = md3_parts(v6_path)
    frames = info['frames']
    eff = [sh for i, sh in enumerate(info['shells']) if i != info['body']]
    show = [frames[f] for f in range(len(frames)) if any(sh['shown'][f] and not sh['shown'][0] for sh in eff)]

    def make(ctx):
        s = ctx['s']
        c = np.asarray(centre_grid, float) @ ctx['M'].T + ctx['t']
        n = 3
        g = np.ones((n, n, n), bool)
        rgb = np.zeros((n, n, n, 3), np.uint8)
        rgb[:] = colour[1]
        rgb[1, 1, 1] = colour[0]
        cell = s * 0.8
        A = np.zeros((3, 4))
        A[0, 0] = A[1, 1] = A[2, 2] = cell * 64
        A[:, 3] = (c - n * cell / 2) * 64
        return [dict(part=dict(solid=g, rgb=rgb, glow=g.copy(), A=A), show=show, hide=c)]
    return make


def for_weapon(set_, name, m, k, marks, con):
    """The `extra` callback for build_weapons.build, or None."""
    makers = []
    if (set_, name) == ('base', 'flamethrower'):
        logs = []
        makers.append(flame(con['v6_path'], m.vd_root, logs))
        if m.vd_root is None:
            m.record.append(dict(kind='effect', note='the flame: the pack\'s own two fire shapes alternating, scaled per frame to v6\'s flame'))
        else:
          m.record.append(dict(kind='voxel_duke_effect', files=['voxels/effects/2270_FIRE.kvx', 'voxels/effects/2274_FIRE.kvx'],
                             note='the flame: both fire voxels alternating, downsampled 2x, scaled per frame to v6\'s flame',
                             credit='Voxel Duke Nukem 3D by Cheello (the player\'s copy; never redistributed)'))
    if 'led' in marks and not con['flashes']:
        b = marks['led']
        centre = [(b[a][0] + b[a][1] + 1) / 2 for a in 'xyz']
        makers.append(led(con['v6_path'], centre, m.options.get('led_colours', ((255, 200, 160), (255, 40, 30)))))
    if not makers:
        return None
    return lambda ctx: [e for mk in makers for e in mk(ctx)]
