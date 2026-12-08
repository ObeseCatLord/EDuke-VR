"""AMC Squad: Zaxtor's spike canister ("pike", slot 5, thrown: ZAXTOR.CON WEAPON_TILE[5] 5387; DISP_zax_pike in
CODE/WEAP_DISP/WEP_ZAXTOR.CON; picture 5387, 22 x 57 = 2.6 mm a pixel: 150 mm tall (length_m along the picture's rows, scale_axis 2), 57 mm across, about a fist wide, as the
hand tiles draw it). Traced from the picture, standing as it is held: the nozzle cap, the collar, the bright flange,
the round body and its base ring, all round.
HUD (DISP_zax_pike, weaponcount; Zaxtor's CPIPEBOMB is 2573, the hand tiles carry the canister): 2573 held at rest with
its spikes out (two rings: under the flange and at the base), 2574 (CPIPEBOMB + 1) drawn back to throw, spikes out:
fire_05; 2576 held while it is raised (weapon_pos >= 1), spikes in (rest); 2575 (CPIPEBOMB + 2) the empty hand after
the throw: everything hidden (fire_10). The spikes: 16 black rods (8 per ring, the four axes and the diagonals), housed
inside the body at rest (so the side view stays the picture) and pushed out 7-8 voxels (18-21 mm) past its surface.
Held in a closed fist round its body."""
RELEASE = True      # meets the bar offline (viewer, side check, frames: spikes out, hidden once thrown); in-game proof by the coordinator
CONTRACT = 'pipebomb'
from importlib.util import spec_from_file_location, module_from_spec
from pathlib import Path
_s = spec_from_file_location('amc_gun', Path(__file__).with_name('_gun.py')); G = module_from_spec(_s); _s.loader.exec_module(G)

CX = 11                                  # the body's axis (columns 1-21)
DIRS = [(1, 0), (-1, 0), (0, 1), (0, -1), (1, 1), (1, -1), (-1, 1), (-1, -1)]


def build(m):
    G.gun(m, 5387, [dict(x=(0, 21), z=(0, 56), section='round')],
          frames=[(2573, 2574, 5), (2575, 2575, 10)],
          length_m=0.15, hud=[(2573, 2576)], grip_axis=(0.0, 1.0),
          hold=dict(fist=dict(r=0.022, half=0.028)),
          grip=dict(x=(1, 21), y=(-9, 9), z=(24, 48)), muzzle=dict(x=(10, 11), z=(0, 1)))
    m.option(upright=True, scale_axis=2)              # length_m is the height (the picture's rows)
    m.assign('bomb', (0, 21), (-12, 12), (0, 56))
    spikes = []
    for z in (23, 50):
        for i, (dx, dy) in enumerate(DIRS):
            diag = dx and dy
            n, step = (6, 6) if diag else (8, 9)          # inside the body at rest, then out past the surface
            name = f'spike_{z}_{i}'
            for k in range(1, n + 1):
                m.box((CX + dx * k,) * 2, (dy * k,) * 2, (z, z), 'black', shade=2)
                m.assign(name, (CX + dx * k,) * 2, (dy * k,) * 2, (z, z))
            spikes.append((name, (dx * step, dy * step, 0)))
    G.side_colours(m, 5387, [(0, 21)], rows=[23, 50])     # a spike end that is the outermost voxel takes the picture's colour
    G.poses(m, {5: {s: dict(move=mv) for s, mv in spikes},
                10: dict({'bomb': dict(hide=True)}, **{s: dict(hide=True) for s, _ in spikes})})
