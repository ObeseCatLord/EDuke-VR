"""A.W.O.L. Beretta 92 (cur_w 1; loadout icon 5600, 58 x 37 = 3.74 mm a pixel for a 217 mm pistol; HUD 5150-5195).
Traced from the icon. Widths after the real pistol and the HUD's rear views (5150, 5160): slide 8 voxels (30 mm),
the dust cover under it 6, the grip with its panels 10 (37 mm, wider than the slide as the HUD draws it), trigger
guard 3, hammer 3.
Sights (HUD 5160: a front blade seen in a rear notch, three dots): the icon's only row-0 pixels are the front blade
(x 4) and the rear sight (x 45); the front blade is one voxel on the centre line, the rear sight two posts round a
one-voxel notch one row deep, so the post's top fills the notch level with the posts' tops on the sight line;
zeroed at 15 m.
Moving parts per HUD tile (display_beretta: idle 5150 / ADS 5160; shot = base + 1 with the flash; recoil base + 2..7
by sideflag; empty 5158 / 5168; reload 5170 + reloadcount / 2):
  fire_01 shot (5151, 5161): the slide fully back (7 voxels = 26 mm), muzzle flash;
  fire_03 recoil, w_count_corr 1 / 3 (5153 5155 5157, 5163 5165 5167): the slide half back;
  fire_04 recoil, w_count_corr 2 (5152 5154 5156, 5162 5164 5166): the slide a quarter back;
  fire_05 empty (5158, 5168): the slide locked back;
  fire_06 5174: the magazine falls out (10 down); fire_07 5175-5181: no magazine; fire_08 5182: the new magazine
  half in (6 down); fire_09 5183: nearly seated (2 down); 5184-5185 rest;
  fire_10 5186-5189: the slide pulled back by the off hand; fire_11 5190: running forward; 5191-5195 rest.
Casings leave the ejection port on the slide's right (CASING_PISTL, state shelleject).
"""
RELEASE = True      # meets the bar offline (viewer, sight picture, frames, sheet; see the ledger); in-game proof by the coordinator
CONTRACT = 'pistol'
from importlib.util import spec_from_file_location, module_from_spec
from pathlib import Path
_s = spec_from_file_location('awol_gun', Path(__file__).with_name('_gun.py')); G = module_from_spec(_s); _s.loader.exec_module(G)


def build(m):
    G.gun(m, 5600, [dict(x=(53, 57), z=(3, 10), section='box', half=1.5),                 # hammer
                    dict(x=(22, 37), z=(12, 21), section='box', half=1.5),                # trigger guard and trigger
                    dict(x=(38, 57), z=(11, 36), section='box', half=5, chamfer=1),       # grip with its panels
                    dict(x=(0, 37), z=(11, 13), section='box', half=3, chamfer=1),        # dust cover under the slide
                    dict(x=(0, 57), z=(0, 10), section='box', half=4, chamfer=1)],        # slide, barrel, sights
          frames=[(5151, 5151, 1), (5161, 5161, 1),
                  (5153, 5153, 3), (5155, 5155, 3), (5157, 5157, 3), (5163, 5163, 3), (5165, 5165, 3), (5167, 5167, 3),
                  (5152, 5152, 4), (5154, 5154, 4), (5156, 5156, 4), (5162, 5162, 4), (5164, 5164, 4), (5166, 5166, 4),
                  (5158, 5158, 5), (5168, 5168, 5),
                  (5174, 5174, 6), (5175, 5181, 7), (5182, 5182, 8), (5183, 5183, 9), (5186, 5189, 10), (5190, 5190, 11)],
          length_m=0.217, hud=[(5150, 5195)],
          grip=dict(x=(42, 56), y=(-5, 5), z=(21, 35)), trigger=dict(x=(31, 33), z=(13, 17)), muzzle=dict(x=(0, 2), z=(3, 9)),
          casing=dict(x=(20, 28), y=(-4, -3), z=(2, 6)),
          irons=dict(front=dict(x=(4, 4), top=0), rear=dict(x=(45, 45), top=0), depth=1, zero_m=15))
    # the rear sight blade is 5 voxels wide (19 mm: posts 2 wide round the 1-voxel notch), narrower than the slide
    m.box((45, 45), (-9, -3), (0, 0), None); m.box((45, 45), (3, 9), (0, 0), None)
    # moving parts: the slide (the upper band, above the frame) and the magazine (the core of the grip, between the panels)
    m.assign('slide', (0, 52), (-9, 9), (-2, 9))
    m.assign('mag', (43, 54), (-3, 3), (15, 36))
    G.poses(m, {1: {'slide': dict(move=(7, 0, 0))}, 3: {'slide': dict(move=(4, 0, 0))}, 4: {'slide': dict(move=(2, 0, 0))},
                5: {'slide': dict(move=(7, 0, 0))},
                6: {'mag': dict(move=(1, 0, 10))}, 7: {'mag': dict(hide=True)}, 8: {'mag': dict(move=(1, 0, 6))},
                9: {'mag': dict(move=(0, 0, 2))}, 10: {'slide': dict(move=(7, 0, 0))}, 11: {'slide': dict(move=(3, 0, 0))}, 12: {}})
