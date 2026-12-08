"""A.W.O.L. RPG-7 (cur_w 6; loadout icon 5605, 189 x 34 = 6.9 mm a pixel for 1.30 m with the rocket; HUD 5500-5538).
Traced from the icon: the tube, the warhead, the wooden heat shields and the venturi round (each column a circle),
the grips 5 wide. The RPG-7's trigger grip is the FORWARD one (HUD 5500: the right hand on it, the trigger guard in
front of the hand) and the rear grip is the off hand's, so this hold is the documented exception to the rear-grip rule.
No optic: the icon and every HUD tile show the iron sights only (the PGO-7 of dbed73e is gone; it covered icon pixels
on the visible side). Sights as HUD 5500 draws them: the front sight frame (x 55-64) with its ears either side
(y +-2) and a one-voxel post on the centre line, top row 2; the rear sight a loop on its block (x 96-105): the loop's
top is the icon's row-0 pixel (x 100), its hole one voxel wide and two rows tall (rows 1-2) through the block's top,
the line through the hole's centre and the post's top (row 1/2 boundary); zeroed at 100 m. (A.W.O.L. allows no aiming
down the sights with the RPG-7, cur_w 6, but the sights line up.)
Moving parts per HUD tile (display_rpg7: idle 5500; the shot is drawn on 5500 (w_count_corr 0), 5501-5503 for
corr 2-7, 5504 empty; reload 5510 + reloadcount / 2):
  fire_08 (5501-5504, 5510-5520): no rocket; fire_09 5521-5523: the new rocket held 30 voxels (21 cm) ahead of the
  tube; fire_10 5524-5526: 15 ahead; fire_11 5527-5529: 5 ahead; from 5530 seated (rest).
No casing."""
# Wrist pitch (coordinator's decision 2026-12-08 for stocked long guns): yaw / roll stay 0, the wrist pitches as on a
# real pistol grip so the forearm clears the stock: the grip's rake measured on the icon (work/t/rake.py: the
# grip's mid line 5 deg from vertical), the knuckle line along it and the forearm down-back by the same angle.
WRIST_PITCH = -5.0
RELEASE = True      # meets the bar offline (viewer, sight picture, frames, sheet; see the ledger); in-game proof by the coordinator
CONTRACT = 'rpg'
from importlib.util import spec_from_file_location, module_from_spec
from pathlib import Path
_s = spec_from_file_location('awol_gun', Path(__file__).with_name('_gun.py')); G = module_from_spec(_s); _s.loader.exec_module(G)


def build(m):
    G.gun(m, 5605, [dict(x=(54, 65), z=(0, 4), section='box', half=2),                         # front sight frame
                    dict(x=(95, 106), z=(0, 4), section='box', half=2.5),                       # rear sight loop and block
                    dict(x=(72, 79), z=(12, 22), section='box', half=1),                        # trigger guard, trigger
                    dict(x=(79, 87), z=(12, 34), section='box', half=2.5, chamfer=1),           # trigger grip (forward)
                    dict(x=(102, 108), z=(12, 27), section='box', half=2.5, chamfer=1),         # rear grip
                    dict(x=(0, 188), section='round', small=1.5)],                              # tube, warhead, shields
          frames=[(5501, 5504, 8), (5510, 5520, 8), (5521, 5523, 9), (5524, 5526, 10), (5527, 5529, 11)],
          length_m=1.30, hud=[(5500, 5538)],
          grip_axis=(0.09, 1.0), hold=dict(fist={}, wrist_pitch_deg=WRIST_PITCH),
          grip=dict(x=(80, 86), y=(-4, 4), z=(21, 33)), trigger=dict(x=(77, 78), z=(15, 19)), muzzle=dict(x=(0, 3)),
          support=dict(x=(103, 107), z=(14, 26)), support_hold=dict(kind='peg'),
          note="an RPG-7's trigger grip is the forward one (HUD 5500); the rear grip is the off hand's")
    # front sight: ears at y +-2, the post the centre line (rows 2-4)
    m.box((54, 65), (-1, -1), (0, 3), None); m.box((54, 65), (1, 1), (0, 3), None)
    # rear sight: the loop (top row 0 at x 100, y -1..1) and its hole through the block's top rows
    m.box((100, 100), (-1, 1), (0, 0), 'black', shade=2)
    m.box((95, 106), (0, 0), (1, 2), None)
    m.box((107, 120), (0, 0), (0, 2), None)                 # nothing on the line between the sight and the eye
    m.mark('sight_front', x=(59, 64), y=(0, 0), z=(2, 2))
    m.mark('sight_rear', x=(96, 104), y=(-1, 1), z=(2, 2))
    m.option(sight_zero_m=100)
    m.assign('rocket', (0, 53), (-12, 12), (0, 20))
    G.poses(m, {8: {'rocket': dict(hide=True)}, 9: {'rocket': dict(move=(-30, 0, 0))}, 10: {'rocket': dict(move=(-15, 0, 0))},
                11: {'rocket': dict(move=(-5, 0, 0))}, 12: {}})
